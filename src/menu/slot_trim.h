#ifndef LNR_SLOT_TRIM_H
#define LNR_SLOT_TRIM_H
#include "lnr_paths.h"
#include "resume.h"
#include <strings.h>
#include <sys/stat.h>

/* The hook writes only a marker to a mapped sector. Never change the FAT
 * until the game has stopped. Treat anything except an exact empty marker
 * as a hard boundary, including an I/O error or an unknown future format. */
static int trim_probe(const char *base,uint64_t id,unsigned n,bool release) {
    char name[112];
    snprintf(name,sizeof(name),"%s%u",base,n);
    FILE *f=fopen(name,"rb");
    if(!f)return -1;
    setbuf(f,NULL);
    struct stat st;
    uint32_t h[128] __attribute__((aligned(16)));
    bool ok=!fstat(fileno(f),&st) && st.st_size==RESUME_BYTES &&
            fread(h,1,sizeof(h),f)==sizeof(h);
    if(fclose(f) || !ok)return -1;
    if(!resume_empty(h,id>>32,(uint32_t)id,n))
        return resume_shape(h,n+1,id>>32,(uint32_t)id)?0:-1;
    if(release && (n<2 || remove(name)))return -1;
    return 1;
}

static unsigned trim_reserves(const char *title,uint64_t id) {
    if(!id)return 0;
    char folder[LNR_DIR_CAP],base[104],prefix[24];
    lnr_path(folder,LNR_STATES,title,id);
    DIR d;
    if(f_opendir(&d,folder)!=FR_OK)return 0;
    snprintf(prefix,sizeof(prefix),"%08lX%08lX.st",(unsigned long)(id>>32),(unsigned long)(uint32_t)id);
    snprintf(base,sizeof(base),"sd:%s/%s",folder,prefix);
    unsigned count=0,last=0;
    uint32_t seen[RESUME_LIMIT/32]={0};
    FILINFO ent;
    int err;
    while((err=f_readdir(&d,&ent))==FR_OK && ent.fname[0]) {
        if(strncasecmp(ent.fname,prefix,19))continue;
        const char *q=ent.fname+19;
        if(*q<'0' || *q>'9')continue;  /* e.g. .stx, .stash */
        if(*q=='0' && q[1])break;
        unsigned n=0;
        while(*q>='0' && *q<='9' && n<RESUME_LIMIT)n=n*10+(*q++-'0');
        if(*q || n>=RESUME_LIMIT || (ent.fattrib&AM_DIR) || ent.fsize!=RESUME_BYTES)break;
        uint32_t bit=1u<<(n&31);
        if(seen[n/32]&bit)break;
        seen[n/32]|=bit;
        ++count;
        if(last<=n)last=n+1;
    }
    if(f_closedir(&d)!=FR_OK || err!=FR_OK || ent.fname[0] || count!=last || count<=2)return 0;

    /* Only the empty tail can shrink. Keep the second half of a pair or
     * an existing spare pair after a full row. An empty set keeps slots 1-2.
     * Never renumber a save or create a missing file here. */
    unsigned used_end=count;
    while(used_end>1) {
        int free_slot=trim_probe(base,id,used_end-1,false);
        if(free_slot<0)return 0;
        if(!free_slot)break;
        --used_end;
    }
    unsigned keep=used_end+(used_end&1?1:2);
    if(used_end==2) {
        int first=trim_probe(base,id,0,false);
        if(first<0)return 0;
        if(first)keep=2;
    }
    unsigned freed=0;
    while(count>keep && trim_probe(base,id,count-1,true)==1) {
        --count;
        ++freed;
    }
    return freed;
}
#endif
