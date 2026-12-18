#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include "settings.h"
bool file_exists(char *s) { return !access(s,F_OK); }
static void write_cfg(char *path, const char *s) {
    FILE *f=fopen(path,"w"); assert(f);
    fputs(s,f); assert(!fclose(f));
}
int main(int argc,char **argv) {
    assert(argc==2);
    char *file=argv[1];
    settings_init(file);
    settings_t s={0};
    settings_load(&s);
    assert(!s.bgm_enabled && s.bgm_volume==3 && s.bgm_source==BGM_NEON && s.soundfx_enabled);
    write_cfg(file,"[menu]\nbgm_enabled=true\nsoundfx_enabled=false\nlanguage=es\nscreensaver_timeout_sec=120\n");
    settings_load(&s);
    assert(s.bgm_enabled && s.bgm_volume==3 && s.bgm_source==BGM_NEON && !s.soundfx_enabled && ui_spanish);
    for(int i=0;i<=4;i++) {
        char data[100];snprintf(data,sizeof data,"[menu]\nbgm_enabled=true\nbgm_source=%d\n",i);
        write_cfg(file,data);settings_load(&s);
        assert(s.bgm_enabled && s.bgm_source==i);
        settings_save(&s);s.bgm_source=99;settings_load(&s);assert(s.bgm_source==i);
    }
    assert(BGM_ORBIT==0 && BGM_ORDER==1 && BGM_SHUFFLE==2 && BGM_SINGLE==3 && BGM_NEON==4);
    write_cfg(file,"[menu]\nbgm_enabled=true\nsoundfx_enabled=false\nlanguage=es\nscreensaver_timeout_sec=120\n");
    settings_load(&s);
    s.bgm_source=BGM_SINGLE; s.bgm_volume=8;
    const char *name="La Nave #4 ; Órbita's track.MP3";
    strcpy(s.bgm_track,name);
    settings_save(&s);
    s.bgm_volume=0; s.bgm_track[0]=0;
    settings_load(&s);
    assert(ui_spanish && s.bgm_volume==8 && s.bgm_source==BGM_SINGLE && !strcmp(s.bgm_track,name));
    assert(s.screensaver_timeout_sec==120 && !s.soundfx_enabled && s.bgm_enabled);
    strcpy(s.bgm_track,"01-Anden-de-neon.wav64");
    settings_save(&s); s.bgm_track[0]=0; settings_load(&s);
    assert(s.bgm_source==BGM_SINGLE && !strcmp(s.bgm_track,"01-Anden-de-neon.wav64"));
    write_cfg(file,"[menu]\nbgm_volume=700\nbgm_source=-1\n");
    settings_load(&s);
    assert(s.bgm_volume==3 && s.bgm_source==BGM_NEON && !s.bgm_enabled);
    free(s.default_directory); free(s.disc_folder); free(s.rom_boot_path); free(s.rom_boot_filename);
    puts("Config OK. Fresh, migrated ON, SFX independent, EN/ES, quoted MP3 names, WAV64, invalid source/volume, save and reload.");
}
