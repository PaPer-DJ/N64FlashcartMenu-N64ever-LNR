/* Exercise the production INI path and staged writes on a private host SD. */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "settings.h"
enum { JOYPAD_ACCESSORY_TYPE_NONE, JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK,
       JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK, JOYPAD_ACCESSORY_TYPE_TRANSFER_PAK,
       JOYPAD_ACCESSORY_TYPE_BIO_SENSOR, JOYPAD_ACCESSORY_TYPE_SNAP_STATION };
#include "views/load_panel.h"
bool file_exists(char *s) { return !access(s,F_OK); }
static void put(const char *file,const char *data) {
    FILE *f=fopen(file,"wb"); assert(f && fputs(data,f)>=0 && !fclose(f));
}
static void check(const char *file,const char *text) {
    char buf[500]={0};
    FILE *f=fopen(file,"rb");assert(f && fread(buf,1,sizeof(buf),f)==strlen(text) && !fclose(f));
    assert(!strcmp(buf,text));
}
int main(void) {
    settings_t s={0};
    char legacy[]="[menu]\nlanguage=es\nfirst_run=false\nshow_file_size=false\ntheme=3\nmargin_x=22\nmargin_y=17\nbgm_enabled=true\n";
    assert(sizeof(s.video_presets)==12);
    char other[]="[menu]\nlanguage=en\ntheme=1\n";
    char name[]="config-lnr.ini",bak[]="config-lnr.bak",tmp[]="config-lnr.tmp";
    put("config.ini",legacy);
    settings_init(name); settings_load(&s);
    assert(!settings_write_failed() && file_exists(name) && !file_exists(tmp));
    assert(s.show_file_size && s.bgm_enabled && ui_spanish && s.theme==3 && !s.first_run && s.margin_x==22);
    assert(s.game_sharpness==SHARP_ORIGINAL);
    for(int i=0;i<4;i++){
        s.game_sharpness=i;
        settings_save(&s);settings_load(&s);
        assert(s.game_sharpness==(i<3?i:0));
    }
    assert(s.emu_art==1 && !s.video_presets[0] && !s.shortcuts[5]);
    s.emu_art=2;s.video_presets[2]=233346612;s.shortcuts[5]=strdup("/roms/NES & homebrew");
    settings_save(&s);settings_load(&s);
    assert(s.emu_art==2 && s.video_presets[2]==233346612 && !strcmp(s.shortcuts[5],"/roms/NES & homebrew"));
    s.emu_art=3;settings_save(&s);settings_load(&s);assert(s.emu_art==EMU_ART_WHEEL);
    /* Preserve every saved choice, including the two separate beta.22 IDs. */
    const int migrated[]={0,1,2,3,4,5,6,7,8,9,EMU_ART_MARQUEE,EMU_ART_WHEEL};
    for(int id=0;id<12;id++){
        s.emu_art=id;settings_save(&s);settings_load(&s);
        assert(s.emu_art==migrated[id]);
        settings_save(&s);settings_load(&s);
        assert(s.emu_art==migrated[id]);
    }
    puts("emu_art: 0..9 unchanged, 10 -> Marquee, 11 -> Wheel, stable after re-save OK.");
    s.emu_art=99;settings_save(&s);settings_load(&s);assert(s.emu_art==EMU_ART_FRONT);
    free(s.shortcuts[5]);s.shortcuts[5]=NULL;s.emu_art=0;
    assert(!s.folders.count && !s.folders.visible);
    s.folders.path[0]=strdup("/ROMS");s.folders.path[1]=strdup("/.BAK/NES");
    s.folders.path[2]=strdup("/Mis juegos/SEGA 8.bit");s.folders.count=3;
    s.show_protected_entries=false;
    settings_save(&s);settings_load(&s);assert(!s.emu_art && !s.shortcuts[5]);
    assert(s.folders.count==3 && s.folders.visible==2 && s.folders.order[1]==3);
    assert(folder_find(&s.folders,"/roms")==1 && !strcmp(s.folders.path[2],"/Mis juegos/SEGA 8.bit"));
    s.show_protected_entries=true;
    settings_save(&s);settings_load(&s);
    assert(s.folders.visible==3 && s.folders.order[1]==2);
    assert(settings_folder_alias(&s,2,"Retro"));
    settings_load(&s);
    assert(!strcmp(folder_title(&s.folders,2),"Retro"));
    assert(!mkdir(tmp,0700));
    assert(!settings_folder_alias(&s,2,"Oops"));
    assert(!strcmp(folder_title(&s.folders,2),"Retro"));
    assert(!rmdir(tmp)); settings_load(&s);
    assert(!strcmp(folder_title(&s.folders,2),"Retro"));
    assert(!settings_folder_alias(&s,3,"x") && !settings_folder_alias(&s,-1,"x"));
    assert(settings_folder_alias(&s,2,"")); settings_load(&s);
    assert(!strcmp(folder_title(&s.folders,2),"SEGA 8.bit"));
    assert(!strcmp(s.folders.path[2],"/Mis juegos/SEGA 8.bit"));
    puts("Folder titles: save, failure, reload, reset and path OK.");
    folder_tabs_clear(&s.folders);
    settings_save(&s);settings_load(&s);assert(!s.folders.count);
    puts("Folders saved, hidden and restored in config-lnr.ini independently of quick links.");
    check("config.ini",legacy);
    put("config.ini",other);
    assert(s.show_clock); s.show_clock=false;
    s.offset_x=-20; s.offset_y=17; s.show_file_size=false;
    settings_save(&s); settings_load(&s);
    assert(!settings_write_failed() && file_exists(bak) && s.offset_x==-20 && s.offset_y==17 && !s.show_file_size);
    assert(s.theme==3 && ui_spanish && !s.show_clock);
    s.offset_x=31;s.offset_y=-18;settings_save(&s);settings_load(&s);
    assert(!s.offset_x && !s.offset_y);
    put(name,"[menu]\nlanguage=en\n");
    settings_load(&s);
    assert(!settings_write_failed() && s.offset_x==-20 && s.offset_y==17 && ui_spanish);
    assert(!remove(name));settings_load(&s);
    assert(!settings_write_failed() && file_exists(name) && s.theme==3 && !s.show_file_size);
    assert(!mkdir(tmp,0700));
    s.theme=2;settings_save(&s);assert(settings_write_failed());
    assert(!rmdir(tmp)); settings_load(&s); assert(s.theme==3);
    assert(!remove(bak) && !rename(name,tmp)); settings_load(&s);
    assert(!settings_write_failed() && file_exists(name) && s.theme==3);
    assert(settings_reset_to_defaults());
    settings_save(&s); settings_load(&s);
    assert(!settings_write_failed() && s.show_file_size && !ui_spanish && !s.offset_x && !s.offset_y && s.margin_x==16 && s.margin_y==12);
    check("config.ini",other);
    put(name,"incomplete"); put(bak,"incomplete");
    settings_load(&s); assert(settings_write_failed());
    settings_save(&s);check(name,"incomplete");check("config.ini",other);
    assert(!remove(name) && !remove(bak) && !remove("config.ini"));
    settings_load(&s);
    assert(!settings_write_failed() && file_exists(name) && !file_exists("config.ini") && s.show_file_size);
    assert(!s.smooth_interlaced && !s.force_progressive_scan && !s.pal60_enabled);
    s.pal60_enabled=true; s.smooth_interlaced=true;
    settings_save(&s); settings_load(&s);
    assert(!s.force_progressive_scan && s.smooth_interlaced && s.pal60_enabled);
    s.force_progressive_scan=true;
    settings_save(&s); settings_load(&s);
    assert(s.force_progressive_scan && !s.smooth_interlaced && s.pal60_enabled);
    put(name,"[menu]\nlanguage=es\nshow_file_size=true\nforce_progressive_scan=true\n"
             "[rom_boot]\ncountdown_sec=5\n[lnr]\ncomplete=1\n");
    settings_load(&s);
    assert(s.force_progressive_scan && !s.smooth_interlaced && !s.pal60_enabled && ui_spanish);
    ui_spanish=false;
    for(int bits=0;bits<4;bits++) {
        char old[256];
        snprintf(old,sizeof(old),"[menu]\nlanguage=es\nshow_file_size=true\nshow_clock=%s\nshow_fps=%s\nsmooth_interlaced=true\n[rom_boot]\ncountdown_sec=5\n[lnr]\ncomplete=1\n",
                 bits&1?"true":"false",bits&2?"true":"false");
        put(name,old);
        settings_load(&s);
        assert(s.show_clock==(bits==1) && s.show_fps==!!(bits&2) && s.smooth_interlaced);
        settings_save(&s);settings_load(&s);
        assert(s.show_clock==(bits==1) && s.show_fps==!!(bits&2) && s.smooth_interlaced);
    }
    ui_spanish=false;
    puts("Corner indicator: 4 old INI combinations, FPS priority, smooth 480i and persistence OK.");
    puts("Video INI: defaults, smooth, progressive, PAL60 and legacy migration OK.");
    puts("config-lnr.ini: import once, independent writes, clean install, signed offsets, interrupted writes, backup, reset and blocked writes OK.");
    struct tm t={.tm_year=126,.tm_mon=11,.tm_wday=6,.tm_mday=19};
    load_panel_t panel={0};
    launch_date(&panel,&t); assert(!strcmp(panel.date,"Saturday, December 19, 2026"));
    ui_spanish=true;launch_date(&panel,&t);assert(!strcmp(panel.date,"Sábado, 19 de diciembre de 2026"));
    t.tm_wday=7;launch_date(&panel,&t);assert(!*panel.date);
    t.tm_year=70;t.tm_wday=1;launch_date(&panel,&t);assert(!*panel.date);
    launch_date(&panel,NULL);assert(!*panel.date);
    const char *names[]={"Sin accesorio","Rumble Pak","Controller Pak","Transfer Pak","Sensor BIO","Snap Station","Desconocido"};
    for(int i=0;i<7;i++) {
        assert(!strcmp(launch_accessory(true,i),names[i]));
        assert(!strcmp(launch_accessory(false,i),"Sin conectar"));
    }
    puts("Launch: Spanish/English date, missing or invalid clock, disconnected, bare controller, five accessories and unknown OK.");
    free(s.default_directory); free(s.disc_folder); free(s.rom_boot_path);free(s.rom_boot_filename);
    return 0;
}
