/* Exercise the same INI, menu actions, and draw_tile as the cartridge. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ini_parser.h"
#include "settings.h"
#include "cover_cache.h"
#include "ui_components/constants.h"
#include "geometry.inc"

typedef struct { settings_t settings; } menu_t;
bool file_exists(char *path) { return !access(path, F_OK); }
int ui_margin_x=16,ui_margin_y=12,ui_offset_x,ui_offset_y;
static int grid_tab;
#define LIBRARY_ITEMS_MAX 1024
static uint8_t library_mark[256];
enum { GL_SAVE=1, GL_STAR=2 };
static int badge_paint,save_x;
static void shelf_icon(int g,int x,int y,int c);

#define ui_components_box_draw(...) ((void)0)
static int sel_fav, move_tick, cap;
static int fav_indices[2] = {0, 1};
static struct { bool is_disk; } fav_entry_cache[2];
static struct { unsigned save_mark; } grid_items[2];
static bool badge_saved(unsigned mark) { return mark!=0; }
typedef int component_boxart_t;
/* Check worst-case full frames. Native-aspect trimming is exercised with
   actual component state and dimensions in cover_residency_test. */
static cover_rect_t ui_components_zoom_frame(const component_boxart_t *b, int w, int h, int grow) {
    (void)b;
    return (cover_rect_t){w+2*grow,h+2*grow};
}
static component_boxart_t *boxart_cache[2];
static bool grid_captions_on(void) { return cap != 0; }
static int caption_lines(void) { return 1; }
static int caption_strip_h(void) { return cap; }
static int caption_box_h(int n) { return 17*n; }
static bool has_art, selected;
static int x0_, y0_, x1_, y1_, glow, captions, blits, placeholders;
#define RGBA32(r,g,b,a) 0
static void shelf_icon(int g,int x,int y,int c) {
    (void)c;
    assert(x>=x0_ && x+16<=x1_ && y==y0_+2 && y+16<=y1_);
    if(g==GL_SAVE)save_x=x;
    if(g==GL_STAR && (badge_paint&GL_SAVE))assert(save_x+16<x);
    badge_paint|=g;
}
static void shelf_tile(int l,int t,int w,int h,bool focus,bool moving) {
    (void)moving;
    int pad=focus?3:0;
    if(focus) {
        assert(l-pad>=GRID_X0 && t-pad>=GRID_Y0 && l+w+pad<=GRID_X1 && t+h+pad<=GRID_Y1);
        ++glow;
    }
    x0_=l; y0_=t; x1_=l+w; y1_=t+h;
}
static bool ui_components_boxart_blit(component_boxart_t *b,int x,int y,int w,int h,bool zoom) {
    (void)b;
    assert(x==x0_ && y==y0_ && w==x1_-x0_ && h==y1_-y0_-cap && zoom==selected);
    blits++;
    return has_art;
}
static void draw_tile_caption(int fi,int x,int y,int w,int h,int lines) {
    (void)fi;
    assert(x==x0_ && x+w==x1_ && y+h==y1_ && lines==1 && h==(cap?cap:17));
    ++captions;
}
static void ui_components_cart_placeholder_draw(int x,int y,int r,int b) {
    assert(x==x0_ && y==y0_ && r==x1_ && b==y1_-(cap?cap:17));
    ++placeholders;
}
#define ui_components_disc_placeholder_draw ui_components_cart_placeholder_draw
#include "selection.inc"

static void check_prefs(const char *path, settings_t *s) {
    settings_load(s);
    assert(!ui_spanish && s->first_run && s->splash_enabled && s->soundfx_enabled &&
           s->use_legacy_font && s->screensaver_mode==SCREENSAVER_ON &&
           s->screensaver_timeout_sec==60 && !s->bgm_enabled);
    assert(!strcmp(grid_image_name(2),"3D Box"));
    assert(s->theme==THEME_MODERN && s->margin_x==16 && s->margin_y==12 && !s->show_fps && s->show_audio && s->show_hardware);
    s->theme=THEME_RETROWAVE;s->show_fps=true;s->show_audio=false;s->show_hardware=false;
    s->margin_x=31;s->margin_y=23;
    settings_toggle_language(s);
    assert(ui_spanish && !strcmp(grid_image_name(2),"Caja 3D"));
    settings_load(s);
    assert(ui_spanish);
    assert(s->theme==THEME_RETROWAVE && s->margin_x==31 && s->margin_y==23 && s->show_fps && !s->show_audio && !s->show_hardware);
    s->soundfx_enabled=s->splash_enabled=s->use_legacy_font=s->first_run=false;
    s->screensaver_timeout_sec=180;
    settings_save(s);settings_load(s);
    assert(ui_spanish && !s->first_run && !s->splash_enabled && !s->soundfx_enabled &&
           !s->use_legacy_font && s->screensaver_timeout_sec==180);
    settings_toggle_language(s);settings_load(s);
    assert(!ui_spanish && s->screensaver_timeout_sec==180);
    settings_toggle_language(s);
    settings_reset_to_defaults(); settings_load(s);
    assert(!ui_spanish && s->use_legacy_font && s->screensaver_timeout_sec==60);
    puts("New defaults, language change, reload, custom values and reset OK.");
    assert(s->image_view_grid==2 && s->image_view_inspect==0 && s->image_view_load==3);
    assert(s->rumble_mode==RUMBLE_NORMAL && s->grid_selection_zoom==GRID_ZOOM_LARGE);
    int order[]={-1,0,2,3,4,5};
    for (int i=0;i<6;i++) {
        assert(grid_image_next(order[i],1)==order[(i+1)%6]);
        if (i) assert(grid_image_next(order[i],0)==order[1+i%5]);
        assert(strstr(grid_image_name(order[i]),"Back")==NULL);
    }
    assert(!grid_image_valid(1) && !grid_image_valid(-1) && !grid_image_valid(6));
    int old[][3]={{0,1,3},{1,1,1},{5,1,4},{0,0,3},{2,2,0},{9,-2,99},{4,5,1}};
    int now[][3]={{2,0,3},{2,0,3},{5,0,4},{0,0,3},{2,2,0},{2,0,3},{4,5,3}};
    for(unsigned k=0;k<sizeof(old)/sizeof(*old);++k) {
        for(int mode=-1;mode<=4;mode++){
            FILE *f=fopen(path,"w");assert(f);
            fprintf(f,"[menu]\nimage_view_grid=%d\nimage_view_inspect=%d\nimage_view_load=%d\n"
                      "rumble_feedback=%d\nuse_legacy_font=true\nscreensaver_timeout_sec=60\n",
                      old[k][0],old[k][1],old[k][2],mode);
            fclose(f);
            settings_load(s);
            for (int pass=0; pass<2; ++pass) {
                assert((int)s->image_view_grid==now[k][0] && (int)s->image_view_inspect==now[k][1] &&
                       (int)s->image_view_load==now[k][2]);
                assert(s->rumble_mode==rumble_checked(mode));
                assert(s->use_legacy_font && s->screensaver_timeout_sec==60);
                settings_save(s);settings_load(s);
            }
        }
    }
    FILE *f=fopen(path,"w");assert(f);
    fputs("[menu_beta_flag]\nrumble_enabled=false\n",f);fclose(f);
    settings_load(s);assert(s->rumble_mode==RUMBLE_OFF);
    printf("Settings: new, legacy and custom profiles, stale Back, both image cycles and 42 save/reload cases OK.\n");
}

int main(int argc,char **argv) {
    assert(argc==2);
    menu_t m={0};
    settings_init(argv[1]);
    check_prefs(argv[1], &m.settings);
    settings_load(&m.settings);
    assert(m.settings.grid_selection_zoom==GRID_ZOOM_LARGE);
    const char *bad[]={NULL,"-1","4","garbage","4294967296"};
    for (unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++) {
        FILE *f=fopen(argv[1],"w"); assert(f);
        fputs("[menu]\ngrid_large_tiles=true\nscreensaver_timeout_sec=60\n",f);
        if(bad[i]) fprintf(f,"grid_selection_zoom=%s\n",bad[i]);
        fclose(f);
        settings_load(&m.settings);
        assert(m.settings.grid_selection_zoom==GRID_ZOOM_LARGE);
    }
    for (int i=0;i<8;i++) {
        adjust_zoom(&m.settings,1);
        unsigned level=(3+i)%4;
        assert(m.settings.grid_selection_zoom==level);
        m.settings.grid_selection_zoom=GRID_ZOOM_NORMAL;
        settings_load(&m.settings);
        assert(m.settings.grid_selection_zoom==level && m.settings.grid_large_tiles);
        assert(m.settings.screensaver_timeout_sec==60);
    }
    free(m.settings.default_directory); free(m.settings.disc_folder);
    free(m.settings.rom_boot_path); free(m.settings.rom_boot_filename);
    int n=0, caps[]={0,17,22,25,30,40,47};
    for(int k=10;k<=13;k+=3) for(int type=0;type<3;type++)
    for(int c=0;c<7;c++) for(int z=0;z<4;z++) for(int pos=0;pos<9;pos++)
    for(int step=0;step<=6;step++) for(int mode=0;mode<3;mode++) for(int art=0;art<3;art++){
        cap=caps[c];
        int w=(type==1?PORT_W:LAND_W)*k/10;
        int h=(type==1?PORT_H:type==2?LAND_W:LAND_H)*k/10+cap;
        int x[]={GRID_X0+8,(GRID_X0+GRID_X1-w)/2,GRID_X1-8-w};
        int y[]={GRID_Y0+8,(GRID_Y0+GRID_Y1-h)/2,GRID_Y1-8-h};
        int l=x[pos%3],t=y[pos/3];
        float f=step==6?1.f:step*0.19f;
        int extra=(int)(((int[]){8,20,32,40})[z]*f);
        has_art=art==0; selected=step!=0;
        fav_entry_cache[!selected].is_disk=art==2;
        move_tick=mode==2?8:0;
        glow=blits=captions=placeholders=0;
        badge_paint=0;grid_tab=(int)(pos%3)-1;
        library_mark[0]=art==0?10:0;
        grid_items[!selected].save_mark=step%2;
        draw_tile(!selected,l,t,w,h,z,f,mode!=0);
        assert(badge_paint==((step%2?GL_SAVE:0)|(grid_tab&&art==0?GL_STAR:0)));
        assert(glow==selected && blits==1 && captions==(cap||!has_art) && placeholders==!has_art);
        assert(x1_-x0_==w+extra*2 && y1_-y0_==h+extra*2);
        if(!selected) assert(x0_==l && y0_==t);
        if(pos==4 && !mode) assert(x0_==l-extra && y0_==t-extra);
        ++n;
    }
    printf("Zoom: %d draws with 4 levels, corners, captions, move mode and placeholders. INI round trips OK.\n",n);
}
