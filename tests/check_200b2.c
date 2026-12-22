#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include "boot/cic.h"
#include "flashcart/sc64/diagnostics.h"
/* The hardware and ROM layers intentionally use separate enums. */
#define SAVE_TYPE_NONE SC64_SAVE_TYPE_NONE
#define SAVE_TYPE_EEPROM_4KBIT SC64_SAVE_TYPE_EEPROM_4KBIT
#define SAVE_TYPE_EEPROM_16KBIT SC64_SAVE_TYPE_EEPROM_16KBIT
#define SAVE_TYPE_SRAM_256KBIT SC64_SAVE_TYPE_SRAM_256KBIT
#define SAVE_TYPE_SRAM_BANKED SC64_SAVE_TYPE_SRAM_BANKED
#define SAVE_TYPE_SRAM_1MBIT SC64_SAVE_TYPE_SRAM_1MBIT
#define SAVE_TYPE_FLASHRAM_1MBIT SC64_SAVE_TYPE_FLASHRAM_1MBIT
#include "flashcart/sc64/sc64_ll.h"
#undef SAVE_TYPE_NONE
#undef SAVE_TYPE_EEPROM_4KBIT
#undef SAVE_TYPE_EEPROM_16KBIT
#undef SAVE_TYPE_SRAM_256KBIT
#undef SAVE_TYPE_SRAM_BANKED
#undef SAVE_TYPE_SRAM_1MBIT
#undef SAVE_TYPE_FLASHRAM_1MBIT
#include "rom_info.h"
#include "inspect_card.h"
#include "emu_overrides.h"
#include "disk_swap.h"
#include "audio_tags.h"
#include "flac_stream.h"
#include "utils/fs.h"
#include "utils/utils.h"
#define debugf(...) (void)0
bool ui_spanish;
static uint32_t samples[2],button;
static int calls;
static bool failure;
sc64_error_t sc64_ll_get_diagnostic(sc64_diagnostic_id_t id,uint32_t *r) {
    assert(!id && calls<2); *r=samples[calls++]; return failure?SC64_ERROR_BAD_ARGUMENT:SC64_OK;
}
sc64_error_t sc64_ll_get_config(sc64_cfg_id_t id,uint32_t *r) {
    assert(id==CFG_ID_BUTTON_STATE); *r=button; return failure?SC64_ERROR_BAD_ARGUMENT:SC64_OK;
}
static uint64_t cic_calculate_ipl3_checksum(uint8_t *ipl,uint8_t seed) {
    (void)ipl;
    return seed==0xac?0x93E983A8F152ULL:0;
}
static flashcart_err_t set_type(flashcart_save_type_t type) { (void)type; return FLASHCART_OK; }
static flashcart_err_t load_save(char *p) { return file_get_size(p)>0?FLASHCART_OK:FLASHCART_ERR_LOAD; }
static flashcart_t cart={.set_save_type=set_type,.load_save=load_save};
static flashcart_t *flashcart=&cart;
#include "beta2.inc"

static void firmware(void) {
    flashcart_firmware_version_t v={2,17,0};
    uint16_t mv;
    int16_t tc;
    assert(!sc64_sensors(v,&mv,&tc) && !sc64_low_supply(v) && !calls);
    button=0;assert(sc64_button_state()==0);button=1;assert(sc64_button_state()==1);
    v.minor=18;
    assert(!sc64_low_supply(v) && !calls);
    v.revision=1; samples[0]=3301u<<16|(uint16_t)-45;
    assert(sc64_sensors(v,&mv,&tc) && mv==3301 && tc==-45);
    calls=0; samples[0]=2999u<<16; samples[1]=3000u<<16;
    assert(!sc64_low_supply(v) && calls==2);
    calls=0; v.minor=20; samples[1]=2800u<<16;
    assert(sc64_low_supply(v) && calls==2);
    calls=0; samples[0]=0; assert(!sc64_low_supply(v) && calls==1);
    calls=0; samples[0]=0xffffffff; assert(!sc64_low_supply(v) && calls==1);
    calls=0; failure=true;assert(!sc64_low_supply(v) && sc64_button_state()==-1);failure=false;
    v.major=3;calls=0;assert(!sc64_low_supply(v)&&!calls);
    puts("SC64 mock: 2.17.0, 2.18.0, 2.18.1, 2.20.1, unknown versions, button, ADC, bad values, read errors OK.");
}
static void regions(void) {
    game_meta_t m={.release_jp="jp",.release_us="us",.release_eu="eu"};
    for(int i=0;i<2;i++) {
        ui_spanish=i;
        assert(!strcmp(inspect_region('E',&m).market,"USA") && inspect_region('E',&m).date==m.release_us);
        assert(!strcmp(inspect_region('J',&m).market,"JAP") && inspect_region('J',&m).date==m.release_jp);
        assert(!strcmp(inspect_region('P',&m).market,"EUR") && inspect_region('P',&m).date==m.release_eu);
        for(const char *s="DFIHSWPXY";*s;s++) assert(!strcmp(market_code(*s),"EUR"));
        assert(!strcmp(market_code('U'),"AUS") && !strcmp(market_code('B'),"BRA"));
        assert(!strcmp(market_code('K'),"KOR") && !strcmp(market_code('N'),"CAN") && !*market_code('?'));
        assert(determine_tv_type('N')==ROM_TV_TYPE_NTSC && determine_tv_type('K')==ROM_TV_TYPE_NTSC);
        assert(determine_tv_type('P')==ROM_TV_TYPE_PAL && determine_tv_type('B')==ROM_TV_TYPE_MPAL);
    }
    assert(!IS_DOUBLE_ENTRY(0xde) && IS_DOUBLE_ENTRY(0x50));
    for(int i=0xd0;i<0xe0;i++) assert(IS_DOUBLE_ENTRY(i)==(i<=0xd3));
    assert(cic_detect(NULL)==CIC_5101);
    puts("Region/date, NTSC/PAL/MPAL, Datel single/pair, CIC 5101 dispatch (stubbed checksum) OK.");
}
static float previous;
static int ticks;
static void progress(float t) {assert(t>=previous && t<=1.0f);previous=t;ticks++;}
static void write_data(char *name,const void *s,size_t n) {
    FILE *f=fopen(name,"wb"); assert(f && fwrite(s,1,n,f)==n && !fclose(f));
}
static void files(void) {
    const char *name="N???_Test/\\.:<>|*\"%2F";
    char raw[200],escaped[200],path[300],value[200];
    cpakfs_sanitize_fat_filename(escaped,name,sizeof(escaped));
    assert(!strpbrk(escaped,"/\\:*?\"<>|_"));
    snprintf(path,sizeof(path),"x:/folder_a/%s_20261221.paknote",escaped);
    assert(!extract_title_from_absolute_path(path,raw,sizeof(raw)));
    cpakfs_decode_fat_filename(value,raw,sizeof(value));assert(!strcmp(value,name));
    cpakfs_decode_fat_filename(value,"%00%zX%2",sizeof(value));assert(!strcmp(value,"%00%zX%2"));
    cpakfs_sanitize_fat_filename(escaped,"???",6);assert(!strcmp(escaped,"%3F"));
    char *file="T.sav",*backup="T.sav.bak";
    write_data(file,"ORIGINAL",8);
    assert(flashcart_load_save(file,FLASHCART_SAVE_TYPE_SRAM_1MBIT,progress)==FLASHCART_OK);
    assert(previous==1 && ticks>2 && file_get_size(file)==131072 && file_get_size(backup)==8);
    FILE *f=fopen(file,"rb"); assert(f);
    for(int i=0;i<131072;i++) assert(fgetc(f)==255);
    assert(!fclose(f));
    ticks=0;
    assert(flashcart_load_save(file,FLASHCART_SAVE_TYPE_SRAM_1MBIT,progress)==FLASHCART_OK && !ticks);
    assert(flashcart_load_save(file,FLASHCART_SAVE_TYPE_EEPROM_4KBIT,progress)==FLASHCART_ERR_LOAD && !ticks);
    assert(file_get_size(file)==131072 && file_get_size(backup)==8);
    f=fopen(backup,"rb");assert(f && fread(raw,1,8,f)==8 && !memcmp(raw,"ORIGINAL",8) && !fclose(f));
    assert(!mkdir("ambiguous.sav",0700));
    assert(flashcart_load_save("ambiguous.sav",FLASHCART_SAVE_TYPE_EEPROM_4KBIT,progress)==FLASHCART_ERR_LOAD);
    puts("Controller Pak FAT escaping, timestamps, malformed names, new, reused and conflicting saves + progress OK.");
}
static void profiles(void) {
    const char *lines[]={"rom = ULTRAMSX.V64 ; ok\nsave_type=5\nrom_offset=0x2DF48\n",
                        "rom=../evil","rom=sd:/a","save_type=8","save_type=-1","rom_offset=3","rom_offset=0x4000000",
                        "rom_offset=0x1001","rom_offset=123456789012345","rom_offset=0x","save_type=1X","rom_offset=0x0"};
    for(unsigned i=0;i<sizeof(lines)/sizeof(*lines);i++) {
        char buf[192];snprintf(buf,sizeof(buf),"[msx]\n%s\n",lines[i]);
        ini_t *cfg=ini_parse_buffer(buf,strlen(buf));assert(cfg);
        const char *name="msx.z64";uint32_t mode=0,offset=0x200000;
        assert(emu_override(cfg,"nes",&name,&mode,&offset,8) && !strcmp(name,"msx.z64") && mode==0 && offset==0x200000);
        assert(emu_override(cfg,"msx",&name,&mode,&offset,8)==(i==0));
        if(!i) assert(!strcmp(name,"ULTRAMSX.V64") && mode==5 && offset==0x2df48);
        ini_free(cfg);
    }
    assert(dd_name("A test.NDD") && !dd_name("../X.ndd") && !dd_name("X.ndd.bak"));
    assert(dd_pair("DMTJ","DMGJ") && dd_pair("DSCJ","DMPJ") && dd_pair("DKKJ","DKDJ"));
    assert(!dd_pair("DMPJ","DSCJ") && !dd_pair("DKKJ","EFZJ") && !dd_pair("DMPJ","ABCD"));
    puts("emulators.ini defaults, valid overrides, invalid inputs, 64DD directional pairs OK.");
}
static void audio(void) {
    id3_metadata_t tags;
    for(int i=0;i<2;i++){
        FILE *f=fopen(i?"4.mp3":"3.mp3","rb");assert(f);
        audio_tags(f,&tags);fclose(f);
        assert(!strcmp(tags.title,"Andén") && !strcmp(tags.artist,"LNR") && !strcmp(tags.album,"Órbita"));
    }
    char legacy[128]="TAGOld title";write_data("old.mp3",legacy,128);
    FILE *old=fopen("old.mp3","rb");audio_tags(old,&tags);fclose(old);
    assert(!strcmp(tags.title,"Old title"));
    for(int i=0;i<2;i++) {
        FILE *f=fopen(i?"mono.flac":"music.flac","rb"),*ref=fopen(i?"mono.pcm":"ref.pcm","rb");
        int hz,ch;float duration;
        assert(f && ref && flac_begin(f,&hz,&ch,&duration));
        assert(hz==(i?22050:44100) && ch==(i?1:2) && duration==1);
        short s[2304],r[2304];
        int n,total=0;
        while((n=flac_pcm(s,1152))>0) {
            assert(fread(r,sizeof(short)*ch,n,ref)==(size_t)n && !memcmp(r,s,n*ch*2));
            total+=n;
        }
        assert(!n && total==hz && flac_fraction(0)==1 && flac_move(0,0,true));
        rewind(ref);
        assert(flac_pcm(s,512)==512 && fread(r,2*ch,512,ref)==512 && !memcmp(r,s,512*ch*2));
        flac_end();flac_end();fclose(f);fclose(ref);
    }
    int hz,ch;float duration;FILE *bad=fopen("old.mp3","rb");
    assert(!flac_begin(bad,&hz,&ch,&duration));fclose(bad);
    puts("FLAC: mono/stereo PCM identical to FFmpeg, restart, invalid input and ID3 v1/2.3/2.4 OK.");
}
int main(void) { firmware();regions();files();profiles();audio();return 0; }
