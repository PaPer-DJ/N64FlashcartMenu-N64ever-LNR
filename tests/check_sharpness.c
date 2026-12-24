/* Validate the real catalog, ROM matcher, generated Datel pairs and guards
 * without any copyrighted software. RAM below is a synthetic VI record. */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "matches.inc"
#include "sharpness.c"
static bool expansion;
#define is_memory_expanded() expansion
#include "status.inc"
/* Compile the loader's actual decision and allocation path. */
#include <stdlib.h>
typedef struct { uint32_t *cheat_list; } boot_params_t;
typedef struct {
    boot_params_t *boot_params;
    struct { rom_info_t rom_info; } load;
    struct { int game_sharpness; } settings;
} menu_t;
static int sharp_launch;
static bool deny_alloc;
static void *test_alloc(size_t bytes){return deny_alloc?NULL:malloc(bytes);}
static const uint32_t manual_list[]={0x80000000,1,0,0};
static const uint32_t *get_cheat_codes(void){return manual_list;}
static size_t generate_enabled_cheats_array(const uint32_t *src,uint32_t *out){
    memcpy(out,src,sizeof(manual_list));return 4;
}
#define malloc test_alloc
#include "prepare.inc"
#undef malloc
static void check_launch(rom_info_t info,int profile){
    boot_params_t params={0};
    menu_t m={.boot_params=&params,.load.rom_info=info};
    rom_info_t *r=&m.load.rom_info;
    for(int local=-1;local<=2;local++)for(int global=0;global<=2;global++){
        m.settings.game_sharpness=global;
        r->settings.sharpness=local;
        for(int variant=0;variant<=7;variant++){
            expansion=variant!=1;
            r->settings.cheats_enabled=variant==2;
            r->settings.patches_enabled=variant==3;
            r->check_code=info.check_code^(variant==4);
            r->boot_override.cic=variant==5;
            r->boot_override.tv=variant==6;
            deny_alloc=variant==7;
            sharp_launch=SHARP_MAXIMUM;
            prepare_boot_codes(&m);
            int want=variant?SHARP_ORIGINAL:(local<0?global:local);
            assert(sharp_launch==want);
            if(variant==2)assert(params.cheat_list && !memcmp(params.cheat_list,manual_list,sizeof(manual_list)));
            else if(want){
                uint32_t ref[SHARP_WORDS];
                size_t words=sharp_build(ref,SHARP_WORDS,profile,local,global,true,false);
                assert(words>2 && params.cheat_list && !memcmp(params.cheat_list,ref,4*words));
            }else assert(!params.cheat_list);
            free(params.cheat_list);
        }
    }
    expansion=true;deny_alloc=false;
}
static void run(uint32_t *seq,size_t n,uint32_t base,uint8_t *ram) {
    assert(n==10 || n==18);
    for(unsigned i=0;i<n-2;i+=4) {
        assert((seq[i]>>24)==0xd0 && (seq[i+2]>>24)==0x80);
        unsigned a=(seq[i]&0x7fffff)-base,b=(seq[i+2]&0x7fffff)-base;
        assert((a==2 || a==50) && (b==a || b==a-1));
        if(ram[a]==seq[i+1]) ram[b]=seq[i+3];
    }
    assert(!seq[n-1] && !seq[n-2]);
}
#include <errno.h>
#include <sys/stat.h>
#include "ini_parser.h"
static void directory_create(const char *p) {
    assert(!mkdir(p,0700) || errno==EEXIST);
}
#include "session.h"
#include "store.inc"
static void check_store(void) {
    directory_create("sd:");directory_create("sd:/menu");
    path_t *p=path_init("sd:","/roms/Example.z64");
    int us=sharp_profile("NSME",0,UINT64_C(0x635A2BFF8B022326));
    int jp=sharp_profile("NSMJ",0,UINT64_C(0x4EAA3D0E74757C24));
    assert(us>=0 && jp>=0);
    expansion=false;
    assert(rom_sharp_save(p,us,1)==ROM_ERR_SAVE_IO);
    rom_info_t ram={0};
    assert(rom_session_save(p,&ram,SX_STATES)==ROM_ERR_SAVE_IO && !ram.settings.session);
    assert(rom_config_setting_set_clear_rdram(p,&ram,true)==ROM_OK);
    ram.settings.clear_rdram_enabled=false;
    load_rom_config_from_file(p,&ram);
    assert(ram.settings.clear_rdram_enabled);
    assert(rom_config_setting_set_clear_rdram(p,&ram,false)==ROM_OK);
    ram.settings.clear_rdram_enabled=true;
    load_rom_config_from_file(p,&ram);
    assert(!ram.settings.clear_rdram_enabled);
    expansion=true;
    for(unsigned x=0;x<2048;x++) {
        unsigned normalized=sx_normalize(x);
        assert(normalized==((x<1024 && ((x>>1)&7)<5)?x:0));
        assert(sx_port(normalized)<=4 && sx_spare(normalized)<=48);
    }
    unsigned opt=SX_STATES | SX_SHOT | 6u | SX_KEYS;
    assert(rom_session_save(p,&ram,opt)==ROM_OK);
    ram.settings.session=0;
    load_rom_config_from_file(p,&ram);
    assert(ram.settings.session==opt && sx_active(opt) && sx_port(opt)==3);
    assert(rom_sharp_save(p,us,SHARP_MAXIMUM)==ROM_OK);
    ram.settings.session=0;
    load_rom_config_from_file(p,&ram);
    assert(ram.settings.session==opt);
    assert(rom_session_save(p,&ram,0)==ROM_OK);
    ram.settings.session=opt;
    load_rom_config_from_file(p,&ram);
    assert(!ram.settings.session);
    puts("Session: flag validation, port selection, persistence alongside sharpness and removal OK.");
    assert(rom_sharp_save(p,jp,SHARP_ORIGINAL)==ROM_OK);
    assert(save_rom_config_setting_to_file(p,"presentation","test",9,0)==ROM_OK);
    for(int pass=0;pass<2;pass++) {
        for(int i=0;i<2;i++) {
            const vi_profile_t *row=&catalog[i?jp:us];
            rom_info_t info={0};
            info.settings.sharpness=SHARP_INHERIT;
            memcpy(info.game_code,row->id,4);
            info.check_code=(int64_t)(((uint64_t)row->first<<32)|row->second);
            load_rom_config_from_file(p,&info);
            assert(info.settings.sharpness==(i?SHARP_ORIGINAL:pass?SHARP_INHERIT:SHARP_MAXIMUM));
            info.check_code^=1;
            load_rom_config_from_file(p,&info);
            assert(rom_sharp_status(&info)==SHARP_MISSING);
        }
        assert(rom_sharp_save(p,us,SHARP_INHERIT)==ROM_OK);
    }
    assert(rom_sharp_save(p,jp,SHARP_INHERIT)==ROM_OK);
    path_t *file=custom_ini_path(p);
    ini_t *ini=ini_load(path_get(file));
    assert(ini && scoped_int(p,ini,"presentation","test",0)==9);
    assert(!ini_section_pair_count(ini,"lnr_video"));
    ini_set_int(ini,"","lnr_session",SX_STATES);
    assert(ini_save(ini,path_get(file)));
    ini_free(ini);
    path_t *alt=path_init("sd:","/hacks/Example.z64");
    path_t *dot1=path_init("sd:","/roms/Example.v1.z64");
    path_t *dot2=path_init("sd:","/roms/Example.v2.z64");
    load_rom_config_from_file(alt,&ram); assert(ram.settings.session==SX_STATES);
    assert(rom_session_save(alt,&ram,0)==ROM_OK);
    assert(rom_session_save(dot1,&ram,SX_KEYS|SX_STATES)==ROM_OK);
    assert(rom_session_save(dot2,&ram,SX_SHOT)==ROM_OK);
    load_rom_config_from_file(p,&ram); assert(ram.settings.session==SX_STATES);
    load_rom_config_from_file(alt,&ram); assert(!ram.settings.session);
    load_rom_config_from_file(dot1,&ram); assert(ram.settings.session==(SX_KEYS|SX_STATES));
    load_rom_config_from_file(dot2,&ram); assert(ram.settings.session==SX_SHOT);
    path_free(alt); path_free(dot1); path_free(dot2); path_free(file);path_free(p);
    puts("ROM settings: 4 MB no write, shared basename, 2 editions, reset and preservation OK.");
}
int main(void) {
    check_store();
    uint32_t out[SHARP_WORDS];
    unsigned count=0;
    for(unsigned i=0;i<PROFILES;i++) {
        const vi_profile_t *p=&catalog[i];
        uint64_t crc=((uint64_t)p->first<<32)|p->second;
        uint8_t rev=p->rev_base>>24;
        uint32_t base=p->rev_base&0xffffff;
        rom_info_t info=header_info(p->id,rev,crc);
        memcpy(info.game_code,p->id,4);
        info.version=rev;info.check_code=(int64_t)crc;
        expansion=false;
        assert(rom_sharp_profile(&info)==(int)i);
        info.check_code^=1;
        assert(rom_sharp_profile(&info)==SHARP_MISSING && rom_sharp_status(&info)==SHARP_MISSING);
        info.check_code^=1;
        info.features.disk_conversion=true;
        assert(rom_sharp_profile(&info)==SHARP_MISSING);
        info.features.disk_conversion=false;
        assert(rom_sharp_status(&info)==SHARP_4M);
        expansion=true;
        if(rom_sharp_status(&info)!=(int)i) {
            fprintf(stderr,"ineligible %.4s %d\n",p->id,rev);continue;
        }
        count++;check_launch(info,i);
        info.settings.cheats_enabled=true;
        assert(rom_sharp_status(&info)==SHARP_MANUAL);
        info.settings.cheats_enabled=false;
        info.boot_override.tv=true;
        assert(rom_sharp_status(&info)<0);
        info.boot_override.tv=false;
        info.boot_override.cic=true;
        assert(rom_sharp_status(&info)<0);
        char key[SHARP_KEY_SIZE];
        assert(sharp_key(i,key) && strlen(key)<SHARP_KEY_SIZE);
        assert(sharp_profile(p->id,rev+32,crc)==SHARP_MISSING);
        assert(sharp_profile("ZZZZ",rev,crc)==SHARP_MISSING);
        assert(sharp_profile(p->id,rev,crc^1)==SHARP_MISSING);
        assert(sharp_profile(p->id,rev,crc^((uint64_t)1<<32))==SHARP_MISSING);
        for(int user=-1;user<3;user++) for(int global=0;global<=2;global++) {
            int m=user<0?global:user;
            assert(!sharp_build(out,18,i,user,global,false,false));
            assert(!sharp_build(out,18,i,user,global,true,true));
            assert(!sharp_build(out,9,i,user,global,true,false));
            size_t n=sharp_build(out,18,i,user,global,true,false);
            assert(n==(m==0?0:m==1?10:18));
            if(!m) continue;
            uint8_t bytes[64],expected[64];
            for(int tail=0;tail<256;tail++) {
                memset(bytes,0xaa,64);bytes[0]=0;bytes[1]=1;bytes[2]=0x30;bytes[3]=tail;
                memcpy(bytes+48,bytes,4);memcpy(expected,bytes,64);
                expected[2]=expected[50]=0x32;
                if(m==2) expected[1]=expected[49]=0;
                run(out,n,base,bytes);
                assert(!memcmp(bytes,expected,64));
                run(out,n,base,bytes);
                assert(!memcmp(bytes,expected,64));
            }
            memset(bytes,0x33,64);memcpy(expected,bytes,64);
            run(out,n,base,bytes);
            assert(!memcmp(bytes,expected,64));
        }
    }
    printf("%u / %lu eligible, all guards, inheritance, 256 low bytes and both VI records per game checked.\n",count,(unsigned long)PROFILES);
    assert(sharp_profile("NSME",0,UINT64_C(0x635A2BFF8B022326))>=0);
    assert(!sharp_build(out,18,-1,1,1,true,false));
    assert(!sharp_build(out,18,0,9,2,true,false));
    assert(!sharp_build(out,18,0,2,2,false,false));
    assert(!sharp_build(out,17,0,2,2,true,false));
    assert(!sharp_build(out,18,0,-1,9,true,false));
    assert(sharp_cycle(-1,1,true)==0 && sharp_cycle(0,-1,false)==2 && sharp_cycle(-1,-1,true)==2);
    printf("%u loader combinations, active label, manual lists, blocked and failed launches OK.\n",count*12*8);
    return count!=PROFILES;
}
