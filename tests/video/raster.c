#include "baseframe.inc"
#include "colors.inc"
static const char *outdir;
static surface_t cards[3];
void panels(bool);
void check_fit(bool on){ testing_fit=on; }
void drawbox(int l,int t,int r,int b,unsigned c){fill(l,t,r,b,c);}
unsigned colorhue(int h,int b){return rainbow_color(h,b);}
void showrate(int x,int y){shelf_label(x,y,78,ALIGN_RIGHT,STL_GREEN,"30 FPS");}
void drawtxt(int x,int y,int w,int align,int style,const char *label) {
    shelf_label(x,y-5,w,align==1?ALIGN_CENTER:align==2?ALIGN_RIGHT:ALIGN_LEFT,style,label);
}
void drawpic(int i,int x,int y,int w,int h) {
    surface_t *s=cards+i;
    cover_fit_t fit=cover_fit(s->width,s->height,w,h);
    blit(s,x+fit.x,y+fit.y,&(rdpq_blitparms_t){fit.scale,fit.scale});
}
void controls(const char *a,const char *b,const char *s,const char *c,const char *z) {
    ui_components_actions_bar_buttons_draw(a,b,s,c,z);
}
void dump(const char *name) {
    char f[1024];snprintf(f,sizeof(f),"%s/%s.ppm",outdir,name);
    FILE *p=fopen(f,"wb");assert(p);fprintf(p,"P6\n640 480\n255\n");fwrite(rgb,1,sizeof(rgb),p);fclose(p);
    memset(rgb,0,sizeof(rgb));
}

#define DIALOG_GLOW_SEGS  10

static void dialog_glow_layer (int x0, int y0, int x1, int y1,
                               int pad, uint8_t base_hue, uint8_t brightness) {
    int lx0 = x0 - pad, ly0 = y0 - pad;
    int lx1 = x1 + pad, ly1 = y1 + pad;
    int W = lx1 - lx0;
    int H = y1  - y0;
    int N = DIALOG_GLOW_SEGS;
    for (int i = 0; i < N; i++) {
        ui_components_box_draw(lx0 + W * i / N, ly0, lx0 + W * (i + 1) / N, y0,
            rainbow_color((uint8_t)(base_hue + 64 * i / N), brightness));
    }
    for (int i = 0; i < N; i++) {
        ui_components_box_draw(x1, y0 + H * i / N, lx1, y0 + H * (i + 1) / N,
            rainbow_color((uint8_t)(base_hue + 64 + 64 * i / N), brightness));
    }
    for (int i = 0; i < N; i++) {
        ui_components_box_draw(lx1 - W * (i + 1) / N, y1, lx1 - W * i / N, ly1,
            rainbow_color((uint8_t)(base_hue + 128 + 64 * i / N), brightness));
    }
    for (int i = 0; i < N; i++) {
        ui_components_box_draw(lx0, y1 - H * (i + 1) / N, x0, y1 - H * i / N,
            rainbow_color((uint8_t)(base_hue + 192 + 64 * i / N), brightness));
    }
}

/* Sample both layers at one fixed phase. */
void host_dialog(int w,int h) {
    int l=DISPLAY_CENTER_X-w/2,t=DISPLAY_CENTER_Y-h/2;
    dialog_glow_layer(l,t,l+w,t+h,4,162,72);dialog_glow_layer(l,t,l+w,t+h,2,162,188);
}

enum {JOYPAD_ACCESSORY_TYPE_TRANSFER_PAK=3,JOYPAD_ACCESSORY_TYPE_BIO_SENSOR,JOYPAD_ACCESSORY_TYPE_SNAP_STATION};
#include "views/load_panel.h"
static load_panel_t panel={.title="GoldenEye 007",.caption="NGEE  /  USA",.connected={true,true,true,false},.accessory={1,2,0,0}};
static struct {bool loading;surface_t *image;} image_slot,*load_boxart=&image_slot;
#define ui_components_dialog_draw host_dialog
#define rdpq_mode_blender(...) ((void)0)
#define ui_components_cart_placeholder_draw(...) abort()
#define rdpq_set_mode_fill(c) (ink=(c))
#define rdpq_fill_rectangle(a,b,c,d) fill(a,b,c,d,ink)
#define ui_components_rainbow_color rainbow_color
#define ui_components_border_draw(a,b,c,d) dialog_glow_layer(a,b,c,d,1,160,196)
#include "menu/session.h"
#include "menu/sharpness.h"
#define CART_SC 3
#define cart_type CART_SC
#define is_memory_expanded() (ram_profile==8)
#define SX_ROWS 7
static bool creating_save,state_progress,sx_error;
static int sharp_launch=SHARP_ORIGINAL,sx_row;
#define JOYPAD_STYLE_N64 1
#define joypad_get_style(p) JOYPAD_STYLE_N64
#include "session_draw.inc"
#include "load152.inc"
#include "menu/resume.h"
static struct {unsigned row,count,total,queued,thumb_w;bool preview,error,activate,scanning,incomplete,zooming,confirm;uint16_t *thumb;resume_request_t slots[6];} fixture;
#define cards (&fixture)
#include "save_draw.inc"
#undef cards
static void walkthrough(void){
    ui_spanish=true;
    menu_t m={.current_time=1767225600+67500,.settings={.margin_x=16,.margin_y=12,.show_clock=true,.show_hardware=true,.show_audio=true,.soundfx_enabled=true}};
    states=1;libs=0;players=1;
    shelf_configure(&m.settings);
    shelf_header(&m,0);
    const char *txt=WELCOME_NEW;
    print_label(&(rdpq_textparms_t){.style_id=STL_DEFAULT,.width=VISIBLE_AREA_WIDTH-20,
        .height=400-VISIBLE_AREA_Y0-12,.align=ALIGN_CENTER,.valign=VALIGN_CENTER,
        .wrap=WRAP_WORD,.line_spacing=0},FNT_DEFAULT,VISIBLE_AREA_X0+10,VISIBLE_AREA_Y0+7,txt);
    ui_components_actions_bar_buttons_draw(WELCOME_LANGUAGE,NULL,NULL,NULL,"Z: Explorar");
    dump("bienvenida");
    struct tm day={.tm_year=126,.tm_mon=11,.tm_wday=0,.tm_mday=20};
    launch_date(&panel,&day);
    image_slot.image=cards+2;draw_load_content(0.68f);dump("carga");
    image_slot.image=cards;draw_load_content(0.68f);dump("carga-3d");
    sharp_launch=SHARP_ENHANCED; draw_load_content(0.68f);dump("carga-nitidez");
    sharp_launch=SHARP_MAXIMUM;state_progress=true;draw_load_content(0.32f);dump("carga-sesion");
    sharp_launch=SHARP_ORIGINAL;state_progress=false;
    ram_profile=8; m.load.rom_info.settings.session=SX_STATES;
    sx_row=0;sx_draw(&m);dump("sesion");
    sx_row=5;sx_draw(&m);dump("ranuras");
    fixture.count=fixture.total=fixture.queued=2;fixture.row=1;fixture.preview=true;
    fixture.slots[0]=(resume_request_t){.slot=1,.len=0x800000,.day=0x261222,.time=0x184500};
    fixture.slots[1]=(resume_request_t){.slot=2,.len=0x800000,.day=0x261223,.time=0x121300};
    static uint16_t shot[128*96];fixture.thumb=shot;fixture.thumb_w=128;
    for(int yy=0;yy<96;++yy)for(int xx=0;xx<128;++xx) {
        int x=xx*80/128,y=yy*60/96;
        int r=28-y/5,g=8+y/5,b=19;
        if((x-52)*(x-52)+(y-26)*(y-26)<150) r=31,g=26,b=14;
        if(y>31+abs(x-50)/6)r=13,g=6,b=23;
        if(y>46+abs(x-12)/4 || y>41+abs(x-77)/3)r=3,g=5,b=10;
        shot[yy*128+xx]=(r<<11)|(g<<6)|(b<<1)|1;
    }
    card_draw();dump("cargar-estado");
    fixture.zooming=true;card_draw();dump("zoom-saves");fixture.zooming=false;
    fixture.row=2;fixture.preview=false;card_draw();dump("inactivo");
    fixture.queued=0;card_draw();dump("activar");
    fixture.row=0;fixture.preview=true;fixture.count=1;fixture.slots[1].len=0;
    card_draw();dump("ficha-slots");
    fixture.confirm=true;card_draw();dump("borrar-saves");fixture.confirm=false;
    fixture.row=1;fixture.preview=false;card_draw();dump("disponible");
    fixture.row=2;card_draw();dump("ir-al-libre");
    m.load.rom_info.settings.session|=4;
    sx_row=1;sx_draw(&m);dump("sesion-pak");
    ram_profile=4;sx_draw(&m);dump("sesion-4m");ram_profile=8;
    states=1|(2<<2);sx_draw(&m);dump("sesion-rumble");
    states=1|(3<<2);sx_draw(&m);dump("sesion-fisico");
    states=1|(1<<2);sx_draw(&m);dump("sesion-libre");
    m.load.rom_info.settings.session|=SX_SHOT;
    m.settings.shot_mib=8;sx_row=2;sx_draw(&m);dump("sesion-png");
}

int main(int argc,char **argv){
    assert(argc==4);
    outdir=argv[2];
    read_font(argv[1]);
    ui_margin_x=16; ui_margin_y=12;

    static uint8_t cart[3][150000];
    for(int i=0;i<3;i++) {
        char file[1024];snprintf(file,sizeof(file),"%s/../cart%d",argv[2],i);
        FILE *f=fopen(file,"rb");assert(f);
        uint8_t *p=cart[i]; size_t n=fread(p,1,sizeof(cart[i]),f); fclose(f);
        assert(n>=8+u16(p)*u16(p+2)*2 && p[5]==130);
        cards[i]=(surface_t){u16(p),u16(p+2),p+8,FMT_CART};
    }
    panels(atoi(argv[3])!=0);
    walkthrough();
    puts("Video panels: NTSC, PAL, PAL60, trial screens and controls in EN/ES rendered on host.");
    return 0;
}
