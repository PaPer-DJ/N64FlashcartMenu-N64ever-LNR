/* One on-card backup of three menu files. The archive has no path fields.
 * Import is staged, verified and requested now, activated before settings_load
 * on restart. A pending marker survives a power cut during the rename phase. */
#include <stdio.h>
#include <stdint.h>
#include <sys/stat.h>
#include "snapshots.h"
#include "lnr_store.h"
#include "sound.h"
#ifdef __mips__
#pragma GCC optimize ("Os")
#endif
enum { COUNT_FILES=3, PATH_CAP=112, SNAP_MAX=4*1024*1024 };
typedef struct { uint32_t magic,len[COUNT_FILES],sum[COUNT_FILES]; } manifest_t;
static const char *names[]={"config-lnr.ini","n64ever/favorites.ini","n64ever/libraries.ini"};
static const char *base="n64ever/collection.lnr";
static bool locate(char *dest,const char *prefix,const char *name,const char *suffix) {
    int n=snprintf(dest,PATH_CAP,"%smenu/%s%s",prefix,name,suffix);
    return n>0 && n<PATH_CAP;
}
static bool remove_if_present(char *name) {
    file_presence_t p=store_check(name);
    return p==FILE_PRESENCE_ABSENT || (p==FILE_PRESENCE_PRESENT && store_drop(name));
}
static bool transfer(FILE *in,FILE *out,uint32_t len,uint32_t *hash,bool pump) {
    uint8_t bytes[2048];
    uint32_t h=2166136261u;
    if(len>SNAP_MAX) return false;
    while(len) {
        size_t n=len>sizeof(bytes)?sizeof(bytes):len;
        if(!in || fread(bytes,1,n,in)!=n || (out && fwrite(bytes,1,n,out)!=n)) return false;
        for(size_t i=0;i<n;i++) h=(h^bytes[i])*16777619u;
        if(pump) sound_checkpoint();
        len-=n;
    }
    *hash=h;
    return true;
}
static bool stage_valid(char *name,uint32_t len,uint32_t hash,bool pump) {
    FILE *f=fopen(name,"rb");
    if(!f) return false;
    uint32_t actual;
    bool ok=transfer(f,NULL,len,&actual,pump) && hash==actual && fgetc(f)==EOF && !ferror(f);
    return fclose(f)==0 && ok;
}
static bool inspect_archive(const char *prefix,char *archive,bool stage,manifest_t *m) {
    FILE *f=fopen(archive,"rb");
    if(!f) return false;
    bool ok=fread(m,sizeof(*m),1,f)==1 && m->magic==0x4c4e5231 && m->len[0] && m->len[0]<65536;
    for(int i=0;i<COUNT_FILES && ok;i++) {
        char file[PATH_CAP];
        FILE *out=NULL;
        if(stage && (!locate(file,prefix,names[i],".restore") || !(out=fopen(file,"wb")))) { ok=false; break; }
        uint32_t hash;
        ok=transfer(f,out,m->len[i],&hash,true) && hash==m->sum[i];
        if(out) ok=fclose(out)==0 && ok && stage_valid(file,m->len[i],hash,true);
    }
    ok=ok && fgetc(f)==EOF && !ferror(f);
    return fclose(f)==0 && ok;
}
bool snapshot_export(const char *prefix) {
    char archive[PATH_CAP],tmp[PATH_CAP],prev[PATH_CAP],name[PATH_CAP];
    if(!locate(archive,prefix,base,"") || !locate(tmp,prefix,base,".tmp") ||
       !locate(prev,prefix,base,".previous") || !locate(name,prefix,base,".ready") ||
       store_check(name)!=FILE_PRESENCE_ABSENT) return false;
    manifest_t m={.magic=0x4c4e5231};
    FILE *out=fopen(tmp,"wb");
    if(!out) return false;
    bool ok=fwrite(&m,sizeof(m),1,out)==1;
    for(int i=0;i<COUNT_FILES && ok;i++) {
        if(!locate(name,prefix,names[i],"")) { ok=false; break; }
        file_presence_t state=store_check(name);
        if(state==FILE_PRESENCE_UNKNOWN || (!i && state!=FILE_PRESENCE_PRESENT)) { ok=false; break; }
        FILE *in=NULL;
        if(state==FILE_PRESENCE_PRESENT) {
            struct stat st;
            if(stat(name,&st) || st.st_size<0 || st.st_size>SNAP_MAX || !(in=fopen(name,"rb"))) { ok=false; break; }
            m.len[i]=st.st_size;
        }
        ok=transfer(in,out,m.len[i],&m.sum[i],true);
        if(in) ok=fclose(in)==0 && ok;
    }
    ok=ok && !fseek(out,0,SEEK_SET) && fwrite(&m,sizeof(m),1,out)==1;
    ok=fclose(out)==0 && ok;
    if(!ok || !inspect_archive(prefix,tmp,false,&m)) return false;
    file_presence_t state=store_check(archive);
    if(state==FILE_PRESENCE_UNKNOWN) return false;
    if(state==FILE_PRESENCE_PRESENT && (!remove_if_present(prev) || !store_move(archive,prev))) return false;
    if(store_move(tmp,archive)) return true;
    if(state==FILE_PRESENCE_PRESENT) store_move(prev,archive);
    return false;
}
bool snapshot_request(const char *prefix) {
    char archive[PATH_CAP],tmp[PATH_CAP],ready[PATH_CAP];
    manifest_t m;
    if(!locate(archive,prefix,base,"") || !locate(tmp,prefix,base,".pending") ||
       !locate(ready,prefix,base,".ready") || store_check(ready)!=FILE_PRESENCE_ABSENT ||
       !inspect_archive(prefix,archive,true,&m)) return false;
    FILE *f=fopen(tmp,"wb");
    if(!f) return false;
    bool ok=fwrite(&m,sizeof(m),1,f)==1;
    return fclose(f)==0 && ok && store_move(tmp,ready);
}
bool snapshot_apply(const char *prefix) {
    char ready[PATH_CAP],live[COUNT_FILES][PATH_CAP],stage[COUNT_FILES][PATH_CAP],old[COUNT_FILES][PATH_CAP];
    if(!locate(ready,prefix,base,".ready")) return false;
    if(store_check(ready)==FILE_PRESENCE_ABSENT) return true;
    FILE *f=fopen(ready,"rb");
    if(!f) return false;
    manifest_t m;
    bool ok=fread(&m,sizeof(m),1,f)==1 && m.magic==0x4c4e5231 && m.len[0] && m.len[0]<65536;
    fclose(f);
    if(!ok) return false;
    bool pending[COUNT_FILES]={0},saved[COUNT_FILES]={0},done[COUNT_FILES]={0};
    for(int i=0;i<COUNT_FILES;i++) {
        if(!locate(live[i],prefix,names[i],"") || !locate(stage[i],prefix,names[i],".restore") ||
           !locate(old[i],prefix,names[i],".prior")) return false;
        pending[i]=store_check(stage[i])==FILE_PRESENCE_PRESENT;
        if(!stage_valid(pending[i]?stage[i]:live[i],m.len[i],m.sum[i],false)) return false;
    }
    for(int i=0;i<COUNT_FILES;i++) if(pending[i]) {
        file_presence_t current=store_check(live[i]);
        if(current==FILE_PRESENCE_UNKNOWN) goto rollback;
        if(current==FILE_PRESENCE_PRESENT) {
            if(!remove_if_present(old[i]) || !store_move(live[i],old[i])) goto rollback;
            saved[i]=true;
        }
        if(!store_move(stage[i],live[i])) goto rollback;
        done[i]=true;
    }
    if(store_drop(ready)) return true;
rollback:
    for(int i=COUNT_FILES-1;i>=0;i--) {
        if(done[i]) store_move(live[i],stage[i]);
        if(saved[i]) store_move(old[i],live[i]);
    }
    return false;
}
