#define hub_literal sample_hub_literal
#include "fixture.inc"
#include "default.inc"
enum {STL_DEFAULT,STL_GREEN,STL_BLUE,STL_YELLOW,STL_ORANGE,STL_RED,STL_GRAY,STL_KEY_INK=14};
typedef unsigned color_t;
typedef int surface_t;
enum { ALIGN_LEFT=0, ALIGN_CENTER=1, ALIGN_RIGHT=2 };
#define RGBA32(r,g,b,a) (((unsigned)(r)<<16)|((g)<<8)|(b))
extern int ui_offset_x,ui_offset_y;
#define VISIBLE_AREA_X1 (624+ui_offset_x)
void drawbox(int,int,int,int,unsigned);
void drawtxt(int,int,int,int,int,const char *);
void drawpic(int,int,int,int,int);
void controls(const char*,const char*,const char*,const char*,const char*);
void dump(const char*);
void showrate(int,int);
color_t colorhue(int,int);
#define ui_components_box_draw drawbox
#define ui_components_rainbow_color colorhue
extern void host_dialog(int w,int h);
#define ui_components_dialog_draw host_dialog
#define ui_components_boxart_blit(a,x,y,w,h,z) (drawpic(0,x,y,w,h),1)
#define ui_components_actions_bar_buttons_draw controls
#define ui_components_messagebox_draw(...) ((void)0)
#define shelf_rate showrate
#define rdpq_mode_push() ((void)0)
#define rdpq_mode_pop() ((void)0)
#define rdpq_set_mode_copy(x) ((void)0)
#define rdpq_tex_blit(s,x,y,t) drawpic(*(s),x,y,112,76)
#define thumb(i) (i)
typedef struct {int style_id,width,align,wrap;} rdpq_textparms_t;
#define WRAP_ELLIPSES 0
#define FNT_DEFAULT 1
static const char *expected_indicator;
static void rdpq_text_print(const rdpq_textparms_t *p,int font,int x,int y,const char *label) {
    if(expected_indicator && p->style_id==STL_YELLOW && !strcmp(label,expected_indicator)) {
        assert(p->align==ALIGN_RIGHT && x+p->width==553+ui_offset_x);
        expected_indicator=NULL;
    }
    drawtxt(x,y,p->width,p->align,p->style_id,label);
}
static const char *song="Andén de neón";
const char *bgm_playing(void){return song;}
music_status_t bgm_status(void){return MUSIC_OK;}
void shelf_shoulder(int,int,int,int,bool);
#include "render.inc"
void panels(bool is_classic) {
    classic=is_classic;
    for(int es=0;es<=1;es++) {
        menu_t m={.settings=init};
        ui_spanish=es;
        region=TV_NTSC;
        hub_context_t ctx=grid_actions();
        hub_t h={.favorite_count=15,.art={-1,-1,-1},.page=H_SETTINGS};
        char f[72];
#define FRAME(name) do { hub_draw(&h,&m,&ctx,NULL); snprintf(f,sizeof(f),"%s%s",name,es?"":"-en");dump(f); } while(0)
        h.row[H_SETTINGS]=6;
        FRAME("ajustes");
        h.page=H_DISPLAY;h.row[H_DISPLAY]=3;
        expected_indicator=UI("Clock","Hora");
        FRAME("pantalla");assert(!expected_indicator);
        m.settings.show_clock=false;m.settings.show_fps=true;
        expected_indicator="FPS";
        FRAME("contador");assert(!expected_indicator);
        m.settings.show_fps=false;
        expected_indicator=UI("Off","Desactivado");
        FRAME("oculto");assert(!expected_indicator);
        m.settings.show_clock=true;
        m.settings.smooth_interlaced=true;
        h.row[H_DISPLAY]=5; FRAME("pantalla-suavizado");
        h.page=H_COLLECTION;h.row[H_COLLECTION]=4; FRAME("coleccion");
        h.page=H_FILES; FRAME("archivos-opciones");
        m.settings.emu_art=EMU_ART_WHEEL;FRAME("wheel");
        m.settings.emu_art=EMU_ART_FRONT;
        h.row[H_FILES]=2; FRAME("mostrar-ocultos");
        {
            hub_t prev=h;
            hub_context_t old=ctx;
            entry_t d={ENTRY_TYPE_DIR,"ROMS"};
            m.browser.entry=&d;
            hub_begin(&sd_hub,true,"ROMS",NULL,NULL);
            sd_actions_t act;
            pin_toggle_label=UI("Pin as Library","Fijar como biblioteca");
            target_folder_slot=0; can_pin_directory=true;
            sd_actions(&m,&act);ctx=act.ctx;
            h=sd_hub; h.row[H_GAME]=1; FRAME("fijar-carpeta");
            target_folder_slot=1;
            sd_actions(&m,&act);ctx=act.ctx;
            FRAME("desfijar-carpeta");
            target_folder_slot=0;
            m.browser.entry=NULL;ctx=old;h=prev;
        }
        h.page=H_SORT; FRAME("gestion");
        h.page=H_BACKUP; FRAME("copia");
        h.page=H_PROFILES; m.settings.video_presets[0]=preset_pack(&m.settings);
        FRAME("perfiles");
        m.settings.smooth_interlaced=false;
        h.page=H_VIDEO;
        h.row[H_VIDEO]=1;FRAME("ntsc");
        video_try(&h,&m,1);ticks+=1200;FRAME("suavizado");
        video_finish(&h,&m,false);
        h.row[H_VIDEO]=2;
        video_try(&h,&m,2);FRAME("prueba");video_finish(&h,&m,true);
        FRAME("progresivo");
        region=TV_PAL;
        h.row[H_VIDEO]=3;FRAME("pal");
        video_try(&h,&m,3);ticks+=2700;FRAME("prueba-pal");
        video_finish(&h,&m,true);
        FRAME("pal60");
        h.page=H_SYSTEM;FRAME("sistema");
#undef FRAME
    }
}
