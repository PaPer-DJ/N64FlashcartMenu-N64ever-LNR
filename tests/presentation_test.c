/* Exercise the N64 logo compositor and boot flow with the pinned asset
   decoder and the actual production sprite. No N64 GPU emulation. */
#define _GNU_SOURCE
#include "ui_language.h"
bool ui_spanish;
#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include "cover_cache.h"
#include "../libdragon/src/asset.c"
#include "../libdragon/src/utils.c"
#include "../libdragon/src/compress/aplib_dec.c"
#include "../libdragon/src/compress/shrinkler_dec.c"
#include "../libdragon/src/compress/lz4_dec.c"
#include "../libdragon/src/compress/ringbuf.c"
typedef struct { int width, height; unsigned stride; uint8_t *buffer; } surface_t;
typedef surface_t sprite_t;
typedef struct {
    char *cache_location;
    surface_t *splash_override;
    sprite_t *splash_sprite;
    void *image_display_list;
} component_background_t;
static component_background_t *background;
static surface_t *sync_surface;
enum { FMT_RGBA32=3, FILTER_BILINEAR=1, DISPLAY_CENTER_X=320,
       DISPLAY_CENTER_Y=240, DISPLAY_WIDTH=640, DISPLAY_HEIGHT=480, BACKGROUND_EMPTY_COLOR=0 };
static unsigned mem, reads, sd, blits, custom, alive, waits, cleared;
static int missing, denied, y_expected;
static uint8_t *raw;
static sprite_t *ui_components_try_sprite(const char *path) {
    assert(!strcmp(path,"rom:/credits_logo.sprite"));
    ++reads;
    if (denied) return NULL;
    uint8_t *p = malloc(242*78*4);
    assert(p);
    memcpy(p,raw+8,242*78*4);
    sprite_t *s = malloc(sizeof(*s));
    *s = (sprite_t){242,78,242*4,p};
    ++alive;
    return s;
}
static surface_t sprite_get_pixels(sprite_t *s) { return *s; }
static int surface_get_format(surface_t *s) { (void)s; return FMT_RGBA32; }
static void data_cache_hit_writeback(void *p, size_t n) { assert(p && n==25*242*4); }
static void rdpq_mode_push(void) {}
static void rdpq_mode_pop(void) {}
static void rdpq_set_mode_standard(void) {}
static void rdpq_mode_filter(int mode) { assert(mode==FILTER_BILINEAR); }
static void rdpq_sprite_blit(sprite_t *s,int x,int y,void *opts) {
    assert(s && x==199 && y==y_expected && !opts); ++blits;
}
static void rdpq_set_mode_copy(bool a) { assert(!a); }
static void rdpq_tex_blit(surface_t *s,int x,int y,void *opts) {
    assert(s && !x && !y && !opts); ++custom;
}
static void rdpq_clear(int color) { assert(!color); ++cleared; }
static void rspq_block_run(void *data) { (void)data; abort(); }
static unsigned get_memory_size(void) { return mem; }
static void rspq_wait(void) { ++waits; }
static void sprite_free(sprite_t *s) { assert(alive); --alive; free(s->buffer); free(s); }
static void surface_free(surface_t *s) { assert(s); }
static surface_t *decode_png_sync(char *path, int w, int h) {
    assert(!strcmp(path,"sd:/menu/n64ever/splash.png") && w==640 && h==480);
    ++sd;
    if (missing) return NULL;
    surface_t *s=calloc(1,sizeof(*s)); s->width=w; s->height=h;
    return s;
}
#include "presentation.inc"

/* Drive the production credits view, with measured dimensions supplied by
   a layout stub. Verify content, clipping, lifetime and return navigation. */
typedef struct { char branch[16],hash[16],commit_date[12]; bool dirty; } sys_version_t;
typedef struct { struct {bool back,go_down,go_up;} actions;
                 int mode,next_mode; struct {int load_return_mode;} load; } menu_t;
typedef struct { int width,height,align,valign,wrap,line_spacing; } rdpq_textparms_t;
typedef struct { struct {int y0,y1;} bbox; } rdpq_paragraph_t;
enum { FNT_DEFAULT,ALIGN_LEFT,VALIGN_TOP,WRAP_WORD,TEXT_LINE_SPACING_ADJUST,
       SFX_CURSOR,SFX_EXIT,MENU_MODE_BROWSER,MENU_MODE_CREDITS };
static unsigned layouts, released, begins, ends;
static int text_y;
static void sys_get_version(sys_version_t *v) { (void)v; }
static void view_grid_release_boxart(void) {}
static void view_grid_screensaver_begin(menu_t *m) { (void)m; ++begins; }
static void view_grid_screensaver_end(menu_t *m) { (void)m; ++ends; }
static void view_grid_screensaver_frame(menu_t *m) { (void)m; }
static void sound_play_effect(int n) { assert(n==SFX_CURSOR||n==SFX_EXIT); }
static void rdpq_attach(surface_t *d, void *z) { assert(d && !z); }
static void rdpq_detach_show(void) {}
static void ui_components_background_draw(void) {}
static void ui_components_dialog_draw(int w,int h) { assert(w==340 && h==352); }
static void rdpq_set_scissor(int x,int y,int x1,int y1) {
    assert((x==168 && y==82 && x1==472 && y1==398) ||
           (!x && !y && x1==640 && y1==480));
}
static rdpq_paragraph_t *rdpq_paragraph_build(rdpq_textparms_t *p,int font, const char *s,int *n) {
    assert(font==FNT_DEFAULT && p->width==304 && *n==(int)strlen(s) && *n<1400);
    const char *credits[]={"PaPer-DJ / LaNaveRETRO","https://github.com/PaPer-DJ/\nN64FlashcartMenu-N64ever-LNR",
        "Kunstbanause", "Bjerreman","Robin Jones","NetworkFusion","Mateusz","Faderewski",
        "Polprzewodnikowy",UI("contributors","colaboradores"),"https://github.com/bjerreman",
        "GNU AGPL-3.0","libdragon, libspng, minimp3, miniz","Firple","Atkinson Hyperlegible","Braille Institute",UI("libdragon SDK","SDK de libdragon")};
    for (size_t i=0;i<sizeof(credits)/sizeof(credits[0]);i++)assert(strstr(s,credits[i]));
    rdpq_paragraph_t *par=calloc(1,sizeof(*par));
    assert(par);
    par->bbox.y1=681; ++layouts;
    return par;
}
static void rdpq_paragraph_render(rdpq_paragraph_t *p,int x,int y) {
    assert(p && x==168 && y>=398-p->bbox.y1 && y<=170);
    text_y=y;
}
static void rdpq_paragraph_free(rdpq_paragraph_t *p) {assert(p); free(p); ++released;}
#include "credits.inc"
static void exercise_credits(void) {
    for(int i=0;i<100;i++) {
        ui_spanish=(i&1)!=0;
        menu_t m={.mode=MENU_MODE_CREDITS,.next_mode=MENU_MODE_CREDITS};
        if(i&1)m.load.load_return_mode=42;
        surface_t display={0};
        mem=(i&2?8:4)<<20; denied=0; reads=0;
        view_credits_init(&m);
        assert(cr_logo && cr_text && !cr_scroll && alive==1 && reads==1);
        y_expected=82;
        view_credits_display(&m,&display);
        assert(text_y==170);
        m.actions.go_down=true;
        for(int j=0;j<40;j++) {
            y_expected=82-(j+1)*26;
            view_credits_display(&m,&display);
        }
        assert(text_y==398-681);
        m.actions.go_down=false; m.actions.go_up=true;
        for(int j=0;j<40;j++){
            y_expected=82-(cr_scroll>26 ? cr_scroll-26 : 0);
            view_credits_display(&m,&display);
        }
        assert(text_y==170 && cr_scroll==0);
        m.actions.go_up=false;m.actions.back=true;
        view_credits_display(&m,&display);
        assert(m.next_mode==((i&1)?42:MENU_MODE_BROWSER));
        assert(!cr_logo && !cr_text && !alive && reads==1);
    }
    assert(layouts==100 && layouts==released && begins==100 && ends==begins);
    puts("Credits: 100 EN/ES visits, original attribution and LNR URL, clamped scroll, one layout and logo per visit, all released on exit.");
}

int main(int argc, char **argv) {
    asset_init_compression(3);
    algos_stream[0].state_size=sizeof(lz4dec_state_t); /* host pointer width */
    /* The PC streaming decoder has wider pointers than the N64 ABI.
       Its buffer begins at sizeof(lz4dec_state_t), not at the target constant. */
    algos_stream[0].state_size=sizeof(lz4dec_state_t);
    int size=0;
    raw=asset_load("filesystem/credits_logo.sprite",&size);
    assert(raw && size>=8+242*78*4 && raw[0]==0 && raw[1]==242 && raw[2]==0 && raw[3]==78 && (raw[5]&31)==3);
    sprite_t *reference=ui_components_load_logo();
    int changed=0;
    for(int y=0;y<78;++y) for(int x=0;x<242;++x) {
        size_t pos=(y*242+x)*4;
        const uint8_t *in=raw+8+pos, *out=reference->buffer+pos;
        if (!memcmp(in,out,4)) continue;
        assert(x>=155 && x<232 && y>=41 && y<=65);
        assert(in[0]<30 && in[1]<30 && in[2]<30);
        assert(out[0]==out[1] && out[1]==out[2] && out[0]==(y%2?174:244) && out[3]==255);
        ++changed;
    }
    assert(changed>900 && changed<1550);
    printf("N64 logo 242x78, %d white/gray pixels added. Existing artwork intact.\n",changed);
    if (argc==2) {
        FILE *f=fopen(argv[1],"wb"); assert(f);
        assert(fwrite(reference->buffer,4,242*78,f)==242*78);
        fclose(f);
    }
    y_expected=82;
    ui_components_draw_logo(reference,y_expected);
    for(int test=0;test<32;test++) {
        mem=(test&1?8:4)<<20;
        bool enable=test&2, override=test&4;
        missing=test&8; denied=test&16;
        bool load_png=enable && override && mem==(8<<20);
        bool show_png=load_png && !missing, show_logo=enable && !show_png && !denied;
        reads=sd=blits=custom=waits=cleared=0;
        ui_components_background_init("sd:/menu/cache/background.data",enable,override);
        assert(sd==load_png && reads==(enable && !show_png));
        assert(ui_components_background_has_splash()==(show_png || show_logo));
        if (show_logo) assert(!memcmp(reference->buffer,background->splash_sprite->buffer,242*78*4));
        y_expected=201;
        ui_components_background_draw_splash(override);
        assert(cleared==1 && blits==show_logo && custom==show_png);
        ui_components_background_release_splash();
        ui_components_background_release_splash();
        assert(!ui_components_background_has_splash() && waits==(show_png||show_logo));
        assert(alive==1);
        free(background->cache_location); free(background); background=NULL;
    }
    sprite_free(reference); exercise_credits(); free(raw);
    assert(!alive);
    puts("Boot: 32 combinations of RAM, splash on/off, custom, missing file, unavailable logo. Same pixels as credits, released once.");
}
