/* Exercise the actual session panel on both hardware configurations.
   Only storage, pad, audio, and final RDP operations are mocked. */
#define main run_text_tests
#include "inspect_text_test.c"
#undef main
#include "session.h"
enum { STL_DEFAULT, STL_GREEN, STL_BLUE, STL_YELLOW, STL_ORANGE, STL_RED, STL_GRAY };
enum { CART_SC=1, SFX_CURSOR, SFX_ERROR, SFX_SETTING, ROM_OK=0 };
typedef struct { struct { unsigned session; } settings; } rom_info_t;
typedef struct { bool back,options,enter,go_up,go_down,go_left,go_right; } buttons_t;
typedef struct {
    buttons_t actions;
    struct {unsigned shot_mib;} settings;
    struct { rom_info_t rom_info; void *rom_path; } load;
} menu_t;
enum { JOYPAD_ACCESSORY_TYPE_NONE, JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK, JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK };
#define JOYPAD_STYLE_N64 1
#define joypad_get_style(i) 1
#define joypad_is_connected(i) ((i)<3)
#define joypad_get_accessory_type(i) (i)
static bool expanded,fail,testing_card;
static int cart_type,exits,writes,sound,fields;
static char hint[200],info[200],mode[32];
static bool is_memory_expanded(void){return expanded;}
static int get_memory_size(void){return (expanded?8:4)<<20;}
static int rom_session_save(void *path,rom_info_t *r,unsigned opt){
    assert(path && cart_type==CART_SC && expanded && sx_normalize(opt)==opt);
    writes++;
    if(fail)return 1;
    r->settings.session=opt;
    return ROM_OK;
}
static void leave_view(menu_t *menu){(void)menu;exits++;}
static void sound_play_effect(int code){sound=code;}
static void panel_box(int x,int y,int r,int b,unsigned color){
    (void)color;
    assert(x>=VISIBLE_AREA_X0 && y>=VISIBLE_AREA_Y0 && r<=VISIBLE_AREA_X1 && b<=VISIBLE_AREA_Y1);
}
static void shelf_label(int x,int y,int w,int align,int style,const char *label){
    assert(x>=VISIBLE_AREA_X0 && x+w<=VISIBLE_AREA_X1);
    int n=strlen(label);
    /* Use rdpq_text_printn's byte count + one terminator slot. */
    rdpq_paragraph_t *layout=calloc(1,sizeof(*layout)+(n+1)*sizeof(rdpq_paragraph_char_t));
    assert(layout);
    layout->capacity=n+1;
    rdpq_paragraph_t *p=__rdpq_paragraph_build(&(rdpq_textparms_t){
        .style_id=style,.width=w,.align=align,.wrap=WRAP_ELLIPSES},FNT_DEFAULT,label,&n,layout);
    assert(p && p->nchars>0 && p->nlines==1);
    for(int j=0;j<p->nchars;j++){
        rdpq_paragraph_char_t c=p->chars[j];
        if(c.glyph==font.ellipsis_glyph){
            fprintf(stderr,"Truncated at %d px: %s\n",w,label);
            abort();
        }
    }
    rdpq_paragraph_free(p);
    if(y==342) snprintf(hint,sizeof(hint),"%s",label);
    if(y==368) snprintf(info,sizeof(info),"%s",label);
    if(y==72 && x==386)snprintf(mode,sizeof(mode),"%s",label);
    if(!testing_card && y>=110 && y<=314){
        assert((style==STL_GRAY)==(!expanded || cart_type!=CART_SC));
        fields++;
    }
}
#define ui_components_dialog_draw(w,h) panel_box(320-(w)/2,240-(h)/2,320+(w)/2,240+(h)/2,0)
#define ui_components_actions_bar_buttons_draw(...) ((void)0)
#define ui_components_box_draw panel_box
#include "sx_panel.inc"
#include "resume.h"
static struct {unsigned row,count,total,queued,thumb_w;bool preview,error,activate,scanning,incomplete,zooming,confirm;uint16_t *thumb;resume_request_t slots[256];} mock_cards,*cards=&mock_cards;
#define surface_make_linear(...) 0
#define rdpq_mode_push() ((void)0)
#define rdpq_mode_pop() ((void)0)
#define rdpq_set_mode_standard() ((void)0)
#define rdpq_mode_filter(...) ((void)0)
#define rdpq_tex_blit(s,...) ((void)(s))
#define surface_t int
#define GL_SAVE 21
static void shelf_icon(int g,int x,int y,unsigned c) {
    (void)c;assert(g==GL_SAVE && x==62+ui_offset_x && y==65+ui_offset_y);
}
#include "card_draw.inc"
#undef surface_t
#undef ui_components_box_draw
static void press(menu_t *m,buttons_t pad){
    m->actions=pad;
    sx_input(m);
    if(sx_screen){fields=0;sx_draw(m);assert(fields==2*SX_ROWS);}
}
#define PUSH(k) press(&m,(buttons_t){.k=true})
static void check_panel(void){
    menu_t m={0};
    m.load.rom_path=&m;
    unsigned *opt=&m.load.rom_info.settings.session;
    for(int c=0;c<2;c++) {
        expanded=c;cart_type=c?0:CART_SC;
        *opt=SX_STATES|SX_KEYS|SX_SHOT|8u|SX_SPARE|SX_DIRECT|SX_SLOW;
        unsigned prev=*opt;
        writes=exits=0;
        sx_direct=true;sx_open(&m,NULL);
        for(int i=0;i<SX_ROWS;i++){
            PUSH(enter); PUSH(go_left); PUSH(go_right);
            assert(sx_row==i && *opt==prev && !writes);
            assert(!strcmp(mode,UI("Read only","Solo consulta")));
            if(!expanded)assert(!strcmp(info,SX_LOCKED) && !strcmp(SX_HINT,info));
            else assert(strstr(info,"SummerCart64"));
            PUSH(go_down);
        }
        assert(!sx_row);
        PUSH(back);assert(exits==1 && !sx_screen && !sx_direct);
    }
    expanded=true;cart_type=CART_SC;
    *opt=0;sx_open(&m,NULL);PUSH(go_up);assert(sx_row==6);
    PUSH(enter);assert(*opt==SX_DIRECT);PUSH(go_down);
    assert(strstr(info,"IGR") && !strstr(info,"START"));
    PUSH(enter);assert((*opt&SX_STATES) && strstr(info,"R + Z + START"));
    PUSH(go_down);PUSH(go_left);assert(sx_port(*opt)==4);PUSH(go_right);assert(!sx_port(*opt));
    for(int i=1;i<=5;i++){
        PUSH(go_right);assert(sx_port(*opt)==i%5);
        if(i==3)assert(strstr(info,"Pak"));
        if(i==4)assert(strstr(info,UI("No controller","Sin mando")));
    }
    PUSH(go_down);PUSH(enter);assert((*opt&SX_SHOT) && strstr(info,"8 MB"));
    PUSH(go_down);PUSH(enter);assert(*opt&SX_SLOW);
    PUSH(go_down);PUSH(enter);assert((*opt&SX_KEYS) && strstr(info,"L + Z + START"));
    PUSH(go_down);PUSH(go_left);assert(sx_spare(*opt)==8);PUSH(go_right);assert(sx_spare(*opt)==2);
    PUSH(go_down);PUSH(go_down);PUSH(go_left);assert(!(*opt&(SX_SLOW|SX_STATES)));
    fail=true;PUSH(enter);
    assert(sound==SFX_ERROR && sx_error && !(*opt&SX_STATES));
    assert(!strcmp(hint,UI("Could not save setting.","No se pudo guardar el ajuste.")));
    fail=false;PUSH(go_down);PUSH(go_down);PUSH(go_down);PUSH(enter);
    assert(!sx_error && sound==SFX_SETTING && (*opt&SX_SLOW) && (*opt&SX_STATES));
    PUSH(back);assert(exits==1 && !sx_screen);
    sx_direct=true;sx_open(&m,NULL);PUSH(options);assert(exits==2 && !sx_screen && !sx_direct);
    testing_card=true;
    cards->count=cards->total=256;
    for(unsigned i=0;i<256;i++)cards->slots[i]=(resume_request_t){.slot=i+1,.len=0x800000,.day=i?0x261231:0,.time=0x235900};
    for(unsigned i=0;i<256;i++) {
        cards->thumb_w=(int[]){80,120,128}[i%3];cards->zooming=(i&2)!=0;
        cards->row=i;cards->error=i%3==0;cards->preview=i%2;cards->scanning=i!=255;
        card_draw();
    }
    cards->zooming=cards->error=cards->scanning=false;
    cards->confirm=true;
    for(unsigned i=0;i<256;i++){cards->row=i;cards->preview=i%2;card_draw();}
    cards->confirm=false;cards->total=2; cards->scanning=cards->error=false;
    for(unsigned state=0;state<4;state++) {
        cards->count=state?2:1;
        cards->slots[1].len=state?0x800000:0;
        cards->activate=state==2;cards->queued=state==3?2:0;
        for(unsigned k=0;k<6;++k){cards->row=k;card_draw();}
    }
    testing_card=false;
    shelf_label(300,0,211,ALIGN_CENTER,STL_GREEN,UI("Maximum sharpness","Nitidez máxima"));
    shelf_label(300,0,211,ALIGN_CENTER,STL_GREEN,UI("Enhanced sharpness","Nitidez mejorada"));
}
int main(int argc,char **argv){
    assert(argc==3);
    (void)state_progress;(void)sx_error_message;(void)sharp_launch;
    read_font(argv[1]);
    for(int i=0;i<2;i++){ui_spanish=i;check_panel();}
    printf("%s: ES/EN, seven fields, read-only 4 MiB, cart gate, 8 MiB settings, IGR, save error, B/Z and label widths OK.\n",argv[2]);
    return 0;
}
