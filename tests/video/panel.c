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
void check_fit(bool);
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
        h.row[H_DISPLAY]=7;
        check_fit(true);
        m.settings.game_sharpness=SHARP_ORIGINAL; FRAME("nitidez-original");
        m.settings.game_sharpness=SHARP_ENHANCED; FRAME("nitidez-mejorada");
        m.settings.game_sharpness=SHARP_MAXIMUM; FRAME("nitidez-maxima");
        ram_mib=4; FRAME("nitidez-4m"); ram_mib=8;
        check_fit(false);
        m.settings.game_sharpness=SHARP_ORIGINAL;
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
            target_library_pinned=false;
            check_fit(true);
            target_folder_slot=0; can_pin_directory=true;
            sd_actions(&m,&act);ctx=act.ctx;
            h=sd_hub; h.row[H_GAME]=1; FRAME("fijar-carpeta");
            h.row[H_GAME]=2; FRAME("fijar-biblioteca");
            h.row[H_GAME]=3; FRAME("anadir-favoritos");
            h.row[H_GAME]=4; FRAME("quitar-favoritos");
            h.row[H_GAME]=5; FRAME("gestionar-microsd");
            h.row[H_GAME]=1; target_library_pinned=true;
            target_folder_slot=1;
            sd_actions(&m,&act);ctx=act.ctx;
            FRAME("desfijar-carpeta");
            h.row[H_GAME]=2; FRAME("desfijar-biblioteca");
            target_library_pinned=false;
            check_fit(false);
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
        h.page=H_MAINT;h.row[H_MAINT]=0;FRAME("mantenimiento");

        m.settings=init;
        region=TV_NTSC;
        if(!es) continue;
        hub_begin(&h,false,"GoldenEye 007","USA  /  12 MB","NGEE");
        h.fav=grid_hub.fav=true;
        h.favorite_count=15;
        ctx=grid_actions();
        h.page=H_GAME; FRAME("juego");
        h.page=H_OPTIONS; h.sharp_profile=0; h.sharpness=SHARP_INHERIT; FRAME("opciones");
        h.row[H_OPTIONS]=4;
        check_fit(true);
        FRAME("nitidez-general");
        h.sharpness=SHARP_MAXIMUM;FRAME("nitidez-juego");
        h.sharp_profile=SHARP_MISSING;FRAME("nitidez-ausente");
        h.sharp_profile=SHARP_MANUAL;FRAME("nitidez-datel");
        check_fit(false);
        h.sharp_profile=0; h.row[H_OPTIONS]=0;
        h.page=H_COLLECTION; FRAME("coleccion");
        h.page=H_QUICK; FRAME("rapidos");
        h.page=H_SORT; FRAME("orden");
        h.page=H_LANG; FRAME("idioma");
        h.page=H_LAYOUT; FRAME("diseno"); h.row[H_LAYOUT]=4;m.settings.folders.history=true;FRAME("pestana-historial");h.row[H_LAYOUT]=3;m.settings.image_region_default=3;FRAME("japon");m.settings=init;
        h.page=H_START; FRAME("inicio");
        h.row[H_START]=m.settings.splash_enabled?2:1;
        m.settings.rom_boot_filename="Kart 64.z64";m.settings.rom_boot_enabled=true;
        FRAME("inicio-fijo");
        m.settings.rom_boot_enabled=false;m.settings.rom_boot_filename=NULL;
        h.page=H_BACKUP; FRAME("copia");
        h.page=H_FILES; FRAME("partidas");
        h.page=H_SYSTEM; h.row[H_SYSTEM]=3; FRAME("sistema");
        h.page=H_HW; FRAME("accesorios");
        h.page=H_MAINT; FRAME("mantenimiento");
        h.page=H_CRT; h.crt_x=16; h.crt_y=12; FRAME("calibracion-crt");
        h.page=H_DISPLAY;h.row[H_DISPLAY]=0; FRAME("tema");
        h.page=H_AUDIO;m.settings.bgm_enabled=1;m.settings.bgm_source=BGM_NEON; FRAME("musica");
        m.settings.bgm_source=BGM_SINGLE;
        strcpy(m.settings.bgm_track,"Retrowave.wav64");song="Retrowave.wav64"; FRAME("musica-sd");
        m.settings=init;
        preview_active=true;
        h.page=H_ART;
        for(int i=0;i<3;i++) previews[i]=1+preview_key(&h,&m.settings,i);
        FRAME("galeria");
        h.page=H_LOCAL; h.row[H_LOCAL]=1;
        for(int i=0;i<3;i++) previews[i]=1+preview_key(&h,&m.settings,i);
        FRAME("por-juego");
        preview_active=false;
        grid_hub.fav=h.fav=false;
        strcpy(h.library,"Mis juegos"); strcpy(grid_hub.library,h.library);
        ctx=grid_actions(); h.page=H_GAME;h.row[H_GAME]=ctx.count-1;FRAME("desfijar");
        h.confirm=HC_UNPIN; FRAME("confirmar");h.confirm=0;
        grid_hub.empty_library=h.empty_library=true;
        strcpy(h.title,h.library); h.row[H_GAME]=0;ctx=grid_actions();FRAME("vacia");
        entry_t dir={ENTRY_TYPE_DIR,"Juegos"},file={ENTRY_TYPE_TEXT,"LEEME.txt"};
        m.browser.entry=&dir;m.browser.valid=true;
        fm_dir_label="/Juegos";target_library_pinned=false;
        sd_actions_t act;
        hub_begin(&sd_hub,true,dir.name,NULL,NULL);
        sd_actions(&m,&act);ctx=act.ctx;h=sd_hub; FRAME("carpeta");
        sd_hub.page=H_MANAGE;sd_actions(&m,&act);ctx=act.ctx;h=sd_hub; FRAME("gestionar");
        sd_hub.page=H_TOOLS;sd_actions(&m,&act);ctx=act.ctx;h=sd_hub; FRAME("carpeta-inicio");
        m.browser.entry=&file;
        hub_begin(&sd_hub,true,file.name,NULL,NULL);
        sd_actions(&m,&act);ctx=act.ctx;h=sd_hub;FRAME("archivo");

#undef FRAME
    }
}
