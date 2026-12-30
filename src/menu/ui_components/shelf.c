/* Dashboard shared by Files and the grid. All dimensions are in framebuffer
 * pixels. The icons are immutable 16x16 I4 masks. No per-frame Pak probes. */
#include "shelf.h"
#include "../library.h"
#include "../bgm.h"
#include "../views/hub.h"
#include <stdio.h>
#include <time.h>
#include <string.h>
#if defined(__GNUC__) && defined(__mips__)
#pragma GCC optimize ("Os")
#endif
#define C(r,g,b) RGBA32(r,g,b,255)
#define INK C(0,0,0)
#define GREY C(84,94,117)
#define CYAN C(98,204,255)
#define GOLD C(255,215,58)
#define ROSE C(255,103,206)
static const shelf_palette_t palettes[THEME_COUNT]={
    {C(3,6,16),C(12,21,37),C(21,32,54),C(50,72,103),C(46,68,106),GOLD,CYAN},
    {INK,INK,C(33,36,43),C(81,88,98),C(76,80,89),GOLD,C(73,228,255)},
    {C(9,8,12),C(20,18,21),C(33,30,31),C(104,78,41),C(65,49,26),C(255,212,129),C(255,179,65)},
    {C(10,4,34),C(22,9,47),C(45,18,77),C(103,46,142),C(91,21,110),ROSE,C(74,247,255)}
};
int ui_offset_x,ui_offset_y;
int ui_margin_x=CRT_X_BASE,ui_margin_y=CRT_Y_BASE;
const shelf_palette_t *shelf=palettes;
static unsigned theme;
void shelf_configure(const settings_t *s) {
    ui_offset_x=s->offset_x;
    ui_offset_y=s->offset_y;
    ui_margin_x=s->margin_x;
    ui_margin_y=s->margin_y;
    theme=s->theme<THEME_COUNT?s->theme:0;
    shelf=palettes+theme;
}
/* Use the same edges for the indicators and the tabs, including CRT offsets. */
enum {
    SHOULDER_W=24, SHOULDER_GAP=6, TAB_INSET=SHOULDER_W+SHOULDER_GAP,
    TAB_SPACING=4, STATUS_H=28, BRAND_W=100, BRAND_H=26,
    STATUS_INSET=(SHOULDER_W-16)/2
};
static const uint16_t logo[] __attribute__((aligned(8)))={
#include "brand.inc"
};
_Static_assert(sizeof(logo)==BRAND_W*BRAND_H*sizeof(*logo),"Check brand.inc dimensions");
/* Expand each 8-pixel pattern at build time. */
#define BIT(b,k) ((0u-(((unsigned)(b)>>(k))&1u))&255u)
#define LINE(b) ((BIT(b,7)<<24)|(BIT(b,6)<<16)|(BIT(b,5)<<8)|BIT(b,4)),((BIT(b,3)<<24)|(BIT(b,2)<<16)|(BIT(b,1)<<8)|BIT(b,0))
#define TWO(b) LINE(b),LINE(b)
#define ICON(a,b,c,d,e,f,g,h) { TWO(a),TWO(b),TWO(c),TWO(d),TWO(e),TWO(f),TWO(g),TWO(h) }
static const uint32_t glyph[][32] __attribute__((aligned(8)))={
    ICON(0x18,0x18,0xff,0x7e,0x3c,0x7e,0x66,0x42),
    ICON(0xe0,0xf0,0xff,0x81,0xff,0x81,0x81,0xff),
    ICON(0x7e,0xff,0xc3,0xc3,0xff,0xff,0x7e,0x00),
    ICON(0xf8,0x8c,0x8e,0x82,0xba,0x82,0xba,0xfe),
    ICON(0x0f,0x3f,0x31,0x21,0x21,0x27,0xe7,0xe0),
    ICON(0x10,0x32,0x71,0xf5,0xf5,0x71,0x32,0x10),
    ICON(0x00,0x66,0xff,0xbd,0x15,0xbf,0xc3,0x81),
    ICON(0x18,0x3c,0xa5,0xbd,0xbd,0xa5,0x3c,0x18),
    ICON(0x3c,0x6a,0x7e,0x42,0x5a,0x5a,0x7e,0x3c),
    ICON(0x7e,0xff,0xaa,0xaa,0xaa,0xff,0x7e,0x42),
    ICON(0xfe,0xaa,0xaa,0xfe,0x82,0xba,0x82,0xfe),
    ICON(0x7e,0x42,0x42,0x7e,0x5a,0x6e,0x7c,0x78),
    ICON(0xff,0x81,0xa1,0x85,0x8f,0xb7,0xff,0x00),
    ICON(0xff,0x91,0x89,0x91,0x89,0x99,0x81,0xff),
    /* Shoulder keys share a 16x16 mask across themes, fonts and dialogs. */
    ICON(0x60,0x60,0x60,0x60,0x60,0x60,0x7e,0x7e),
    ICON(0x7c,0x66,0x66,0x66,0x7c,0x6c,0x66,0x63),
    ICON(0x00,0x01,0x03,0x86,0xcc,0x78,0x30,0x00),
    ICON(0x00,0xc3,0x66,0x3c,0x3c,0x66,0xc3,0x00),
    ICON(0x3c,0x66,0x06,0x1c,0x18,0x00,0x18,0x00),
    ICON(0x3c,0x42,0x91,0x91,0x8d,0x81,0x42,0x3c),
    /* 3.5 inch floppy, notched corner, shutter and ruled label. */
    { LINE(0xfe),LINE(0xc6),LINE(0xc5),LINE(0xc5),
      LINE(0xc5),LINE(0xc1),LINE(0xff),LINE(0xff),
      LINE(0x81),LINE(0x81),LINE(0xbd),LINE(0x81),
      LINE(0xbd),LINE(0x81),LINE(0x81),LINE(0xff) }
};
static void box(int x,int y,int w,int h,color_t c) {
    ui_components_box_draw(x,y,x+w,y+h,c);
}
void shelf_icon(int g,int x,int y,color_t color) {
    surface_t icon=surface_make_linear((void *)glyph[g],FMT_I4,16,16);
    rdpq_mode_push();
    rdpq_set_mode_standard();
    rdpq_mode_combiner(RDPQ_COMBINER1((0,0,0,PRIM),(0,0,0,TEX0)));
    rdpq_mode_alphacompare(1);
    rdpq_set_prim_color(color);
    rdpq_tex_upload(TILE0,&icon,NULL);
    rdpq_texture_rectangle(TILE0,x,y,x+16,y+16,0,0);
    rdpq_mode_pop();
}
void shelf_shoulder(int x,int y,int w,int h,bool right) {
    box(x,y,w,h,C(205,219,237));
    shelf_icon(right ? GL_R : GL_L,x+(w-16)/2,y+(h-16)/2,C(15,35,64));
}
void shelf_label(int x,int y,int w,int align,int style,const char *label) {
    if(!label||!*label||w<=0) return;
    rdpq_text_print(&(rdpq_textparms_t){.style_id=style,.width=w,.align=align,.wrap=WRAP_ELLIPSES},
                    FNT_DEFAULT,x,y+5,label);
}
#include "../market.h"
const char *shelf_region(char c) {
    return market_code(c);
}
void shelf_rate(int x,int y) {
    static char text[14];
    static uint32_t last;
    uint32_t now=get_ticks_ms();
    if(!text[0] || now-last>=500) {
        last=now;
        float rate=display_get_fps();
        snprintf(text,sizeof(text),"%d FPS",rate>0 && rate<1000 ? (int)(rate+0.5f) : 0);
    }
    shelf_label(x,y,78,ALIGN_RIGHT,STL_GREEN,text);
}
/* Short, fixed fields need no ellipsis reservation (notably 8M at 17 pt). */
static void status_text(int x,int y,int w,int style,const char *label) {
    rdpq_text_print(&(rdpq_textparms_t){.style_id=style,.width=w,.align=ALIGN_CENTER},
                    FNT_DEFAULT,x,y+5,label);
}
static const char *clock_label(time_t now) {
    static time_t minute=(time_t)-1;
    static char stamp[6];
    if(now<0 || rtc_get_source()==RTC_SOURCE_NONE) return NULL;
    if(minute!=now/60) {
        struct tm *tm=gmtime(&now);
        if(!tm || tm->tm_year<96 || tm->tm_year>199) return NULL;
        minute=now/60;
        /* Five fixed characters. Avoid linking the complete locale formatter. */
        stamp[0]='0'+tm->tm_hour/10;
        stamp[1]='0'+tm->tm_hour%10;
        stamp[2]=':';
        stamp[3]='0'+tm->tm_min/10;
        stamp[4]='0'+tm->tm_min%10;
    }
    return stamp;
}
/* Fixed digit centres keep the colon over the gap even for proportional
   figures such as Atkinson's 1. Lay out all five glyphs in one bounded run. */
static void draw_clock(int cx,int y,const char *stamp) {
    static const int8_t centres[]={-18,-8,0,8,18};
    uint8_t bytes[sizeof(rdpq_paragraph_t)+6*sizeof(rdpq_paragraph_char_t)]
        __attribute__((aligned(8)));
    rdpq_paragraph_t *p=(void *)bytes;
    p->flags=0;
    p->capacity=6; /* HH:MM and the end marker */
    rdpq_paragraph_builder_begin(&(rdpq_textparms_t){.style_id=STL_DEFAULT,.preserve_overlap=true},FNT_DEFAULT,p);
    rdpq_paragraph_builder_span(stamp,5);
    p=rdpq_paragraph_builder_end();
    if(p->nchars!=5) return;
    const rdpq_font_t *font=rdpq_text_get_font(FNT_DEFAULT);
    for(int i=0;i<5;i++) {
        rdpq_font_gmetrics_t g;
        if(!rdpq_font_get_glyph_metrics(font,stamp[i],&g)) return;
        p->chars[i].x=centres[i]-(g.x0+g.x1)/2;
        /* libdragon also uses the run bounds for its VI antialias fix. */
        if(i==0) p->bbox.x0=p->chars[i].x+g.x0;
        if(i==4) p->bbox.x1=p->chars[i].x+g.x1;
    }
    rdpq_paragraph_render(p,cx,y+5);
}
static void status(menu_t *m) {
    int l=VISIBLE_AREA_X0,r=VISIBLE_AREA_X1,y=VISIBLE_AREA_Y0+13;
    settings_t *s=&m->settings;
    surface_t brand=surface_make_linear((void *)logo,FMT_RGBA16,BRAND_W,BRAND_H);
    rdpq_mode_push();
    rdpq_set_mode_standard();
    rdpq_tex_blit(&brand,DISPLAY_CENTER_X-BRAND_W/2,VISIBLE_AREA_Y0,NULL);
    rdpq_mode_pop();
    if(s->show_hardware) {
        shelf_icon(GL_PAD,l+STATUS_INSET,y-8,C(206,221,240));
        /* A bare controller lights up in place. Only a visible accessory
           widens its own cell, leaving a constant gap before the next port. */
        int x=l+TAB_INSET+1; /* the cyan border starts at the underline */
        static const char *const numbers[]={"1","2","3","4"};
        JOYPAD_PORT_FOREACH(port) {
            bool live=joypad_is_connected(port);
            joypad_accessory_type_t pak=live?joypad_get_accessory_type(port):JOYPAD_ACCESSORY_TYPE_NONE;
            int g=pak==JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK?GL_RUMBLE:
                  pak==JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK?GL_MEMORY:-1;
            int w=g<0?22:41;
            if(live) {
                box(x-2,y-12,w+4,24,C(14,56,109));
                box(x-1,y-11,w+2,22,CYAN);
                box(x,y-10,w,20,C(22,64,126));
            } else box(x-1,y-10,w+2,20,C(23,28,40));
            status_text(x,y,22,live?STL_DEFAULT:STL_GRAY,numbers[port]);
            if(g>=0) shelf_icon(g,x+22,y-8,g==GL_RUMBLE?GOLD:CYAN);
            x+=w+9;
        }
    }
    /* Avoid RTC work in FPS mode. Keep both readouts clear of overscan. */
    const char *stamp=(!s->show_fps && s->show_clock)?clock_label(m->current_time):NULL;
    if(s->show_fps || stamp) {
        if(s->show_fps) shelf_rate(r-78-STATUS_INSET,y);
        else draw_clock(r-SHOULDER_W-SHOULDER_GAP/2,y,stamp);
        r-=s->show_fps ? 80 : 65;
    }
    /* Place sound closest to the fixed clock/FPS slot, then music, then RAM. */
    if(s->show_audio) {
        shelf_icon(GL_SOUND,r-18,y-8,s->soundfx_enabled?C(104,245,189):GREY);
        shelf_icon(GL_NOTE,r-48,y-8,bgm_playing()?ROSE:GREY);
        r-=60;
    }
    if(s->show_hardware) {
        bool exp=get_memory_size()>=(8<<20);
        shelf_icon(GL_RAM,r-47,y-8,exp?C(255,62,68):C(172,182,199));
        status_text(r-29,y,29,exp?STL_RED:STL_GRAY,exp?"8M":"4M");
    }
}
static const char *tab_title(const folder_tabs_t *folders,int i,char safe[48],int *glyph) {
    int n=library_count();
    const char *label;
    int g=-1;
    if(!i) { label=UI("Favorites","Favoritos"); g=GL_STAR; }
    else if(i==HISTORY_TAB_ID) { label=UI("History","Historial"); g=GL_CLOCK; }
    else if(!n && i==1) label=UI("+ Library","+ Biblioteca");
    else if(i>=folder_first(n)) {
        int slot=folder_tab_slot(folders,n,i);
        g=GL_FOLDER;
        if(slot) {
            hub_literal(safe,48,folder_title(folders,slot-1));
            label=safe;
        } else label=UI("Files","Archivos");
    }
    else {
        hub_literal(safe,48,library_title(library_get(i-1)));
        label=safe;
    }
    *glyph=g;
    return label;
}
/* The pending tab is purely visual. Do not query directory contents or art. */
void shelf_tab_hint(menu_t *m,int id,int ms) {
    char text[48];int glyph;
    const char *name=tab_title(&m->settings.folders,id,text,&glyph);
    shelf_header(m,id);
    box(118,201,404,76,shelf->edge);
    box(119,202,402,74,shelf->panel);
    shelf_icon(glyph<0?GL_GAME:glyph,138,223,shelf->accent);
    shelf_label(164,232,344,ALIGN_CENTER,STL_DEFAULT,name);
    box(139,259,362,3,shelf->edge);
    int progress=362*ms/500;
    if(progress)box(139,259,progress,3,shelf->accent);
}
static void tab(const folder_tabs_t *folders,int i,int current,int x,int y,int w,int h) {
    bool active=i==current;
    int g;char safe[48];
    const char *label=tab_title(folders,i,safe,&g);
    color_t fill=active?shelf->active:shelf->tab;
    if(theme==THEME_RETROWAVE) {
        for(int j=0;j<h;j+=4) box(x+6-j/4,y+j,w-6,h-j>=4?4:h-j,fill);
    } else if(theme==THEME_PREMIUM) {
        box(x,y,w,h,active?fill:shelf->base);
        box(x,y+h-2,w,1,shelf->edge);
    } else {
        box(x,y,w,h,active?C(213,234,255):shelf->edge);
        box(x+2,y+2,w-4,h-4,fill);
    }
    if(active) box(x,y+h-3,w-3,3,shelf->accent);
    /* Keep the Files glyph at four tabs per page, including CRT margins. */
    bool compact=w<148;
    bool icon=g==GL_FOLDER || g==GL_CLOCK || (g>=0 && !compact);
    if(icon) shelf_icon(g,x+(compact?5:12),y+h/2-9,active?shelf->accent:C(178,195,220));
    int left=icon?(compact?23:30):5;
    shelf_label(x+left,y+h/2-1,w-left-5,ALIGN_CENTER,active?STL_DEFAULT:STL_GRAY,label);
}
void shelf_header(menu_t *m,int selected) {
    int l=VISIBLE_AREA_X0,r=VISIBLE_AREA_X1;
    int y=VISIBLE_AREA_Y0+STATUS_H,h=SHELF_TOP-y-3;
    box(l,VISIBLE_AREA_Y0,r-l,SHELF_TOP-VISIBLE_AREA_Y0,shelf->base);
    status(m);
    for(int i=0;i<2;i++) {
        int x=i?r-SHOULDER_W:l;
        shelf_shoulder(x,y+1,SHOULDER_W,h-2,i!=0);
    }
    int total=files_tab(&m->settings.folders,library_count())+1+m->settings.folders.history,shown=total<4?total:4;
    int first=tab_visual(&m->settings.folders,selected)-1;
    if(first>total-shown) first=total-shown;
    if(first<0) first=0;
    int span=r-l-2*TAB_INSET+TAB_SPACING;
    for(int j=0;j<shown;j++)
        tab(&m->settings.folders,tab_logical(&m->settings.folders,first+j),selected,l+TAB_INSET+j*span/shown,y,(j+1)*span/shown-j*span/shown-TAB_SPACING,h);
    int top=SHELF_TOP,ht=SHELF_BOTTOM-top;
    box(l,top,r-l,ht,shelf->base);
    if(theme==THEME_RETROWAVE) {
        for(int j=0;j<8;j++) box(l,top+ht*j/8,r-l,ht*(j+1)/8-ht*j/8,C(12+4*j,5,39+6*j));
        for(int j=0;j<6;j++) box(l,SHELF_BOTTOM-4-3*j*j,r-l,1,shelf->edge);
    }
}
/* Static instructions for the empty + Library tab. Reuse the theme, text
 * and icons already in memory. The two examples are choices in Files. */
static void guide_choice(int x,int y,int w,int glyph,color_t color,
                         const char *title,const char *detail) {
    box(x,y,w,62,shelf->tab);
    box(x,y,4,62,color);
    shelf_icon(glyph,x+18,y+23,color);
    shelf_label(x+49,y+19,w-61,ALIGN_LEFT,STL_YELLOW,title);
    shelf_label(x+49,y+43,w-61,ALIGN_LEFT,STL_DEFAULT,detail);
}
void shelf_library_guide(void) {
    const int w=532,h=272;
    int x=DISPLAY_CENTER_X-w/2;
    int y=SHELF_TOP+(SHELF_BOTTOM-SHELF_TOP-h)/2;
    box(x-1,y-1,w+2,h+2,shelf->edge);
    box(x,y,w,h,shelf->panel);
    box(x,y,w,38,shelf->active);
    shelf_label(x+10,y+19,w-20,ALIGN_CENTER,STL_YELLOW,
                UI("Two ways to pin a folder","Dos formas de fijar una carpeta"));
    for(int i=0;i<2;i++) {
        int cy=y+62+i*31;
        box(x+18,cy-11,24,22,shelf->active);
        shelf_label(x+18,cy,24,ALIGN_CENTER,STL_BLUE,i?"2":"1");
        shelf_label(x+54,cy,w-70,ALIGN_LEFT,STL_DEFAULT,i?
            UI("Highlight a folder without opening it and press Z.",
               "Marca una carpeta sin abrirla y pulsa Z."):
            UI("Press A to open Files.","Pulsa A para abrir Archivos."));
    }
    guide_choice(x+14,y+119,w-28,GL_FOLDER,CYAN,
        UI("Pin in Files","Fijar en Archivos"),
        UI("Browse files and subfolders.","Verás los archivos y las subcarpetas."));
    guide_choice(x+14,y+191,w-28,GL_GAME,GOLD,
        UI("Create N64 gallery","Crear galería N64"),
        UI("Browse N64 games by their covers.","Verás las carátulas de los juegos de N64."));
}
void shelf_tile(int x,int y,int w,int h,bool focus,bool moving) {
    if(focus) {
        box(x-3,y-3,w+6,h+6,moving?GOLD:shelf->focus);
        box(x-1,y-1,w+2,h+2,shelf->active);
        if(theme!=THEME_CLASSIC) for(int i=0;i<2;i++) for(int j=0;j<2;j++)
            box(i?x+w-11:x-3,j?y+h:y-3,14,3,shelf->accent);
    } else if(theme==THEME_MODERN) box(x-1,y-1,w+2,h+2,shelf->edge);
    else if(theme==THEME_PREMIUM) {
        box(x-5,y+h-2,w+10,4,shelf->edge);
        box(x-5,y+h,w+10,1,shelf->accent);
    } else if(theme==THEME_RETROWAVE) {
        box(x-1,y-1,w+2,1,shelf->edge);
        box(x-1,y+h,w+2,1,shelf->accent);
    }
    box(x,y,w,h,shelf->panel);
}
void shelf_footer(const char *title,const char *region,int current,int total) {
    char buf[32];
    int l=VISIBLE_AREA_X0,r=VISIBLE_AREA_X1,y=SHELF_BOTTOM;
    box(l,y,r-l,28,shelf->tab);
    box(l,y,3,28,shelf->focus);
    shelf_label(l+9,y+14,60,ALIGN_LEFT,STL_BLUE,region);
    shelf_label(l+85,y+14,r-l-188,ALIGN_CENTER,STL_YELLOW,title);
    snprintf(buf,sizeof(buf),"%d/%d",current,total);
    shelf_label(r-109,y+14,102,ALIGN_RIGHT,STL_GRAY,buf);
}
