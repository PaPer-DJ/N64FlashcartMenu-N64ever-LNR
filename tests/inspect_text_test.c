/* Host adaptation of the pinned SDK's layout engine. Read the actual .font64
   metrics in N64 byte order. No artwork or special fonts in the test sources. */
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "ui_language.h"
#include "welcome.h"
#include "inspect_card.h"
bool ui_spanish;
#include "rdpq_text.h"
#include "rdpq_paragraph.h"
#include "game_metadata_db.h"
#include "game_catalog_es.h"
#include "ui_components/constants.h"
/* Recheck the narrowest supported CRT geometry with the real fonts. */
#define ui_margin_x 32
#define ui_margin_y 24
#define ui_offset_x 0
#define ui_offset_y 0
#include "geometry.inc"
#include "cover_cache.h"
typedef struct { int hslices; } sprite_t;
typedef uint32_t color_t;
#define assertf(cond,...) assert(cond)
#define UNLIKELY(x) (x)
#define fm_truncf truncf
#define fm_ceilf ceilf
#define FNT_DEFAULT 1
#include "paragraph.inc"
#include "ui_components/button_bar.h"

static uint32_t u32(const uint8_t *b) {
    return (uint32_t)b[0]<<24 | (uint32_t)b[1]<<16 | (uint32_t)b[2]<<8 | b[3];
}
static uint16_t u16(const uint8_t *b) { return b[0]<<8 | b[1]; }
static rdpq_font_t font;
static sparse_range_t sparse;
static range_t ranges[20];
static glyph_t glyphs[4096];
static uint16_t disp[600];
static int16_t values[2500];
static uint8_t data[1024*1024];

static void read_font(const char *file) {
    FILE *f=fopen(file,"rb"); assert(f);
    size_t n=fread(data,1,sizeof data,f); fclose(f);
    assert(n>100 && !memcmp(data,"FNT\x0b",4));
    font.flags=u32(data+4); font.point_size=u32(data+8); font.ascent=u32(data+12);
    font.descent=u32(data+16); font.line_gap=u32(data+20);
    font.ellipsis_width=u16(data+28); font.ellipsis_glyph=u16(data+30);
    font.ellipsis_reps=u16(data+32); font.ellipsis_advance=u16(data+34);
    font.num_ranges=u32(data+36); font.num_glyphs=u32(data+40);
    font.num_atlases=u32(data+44);
    assert(u32(data+48)==0 && font.num_ranges<=20 && font.num_glyphs<=4096);
    font.ranges=ranges; font.sparse_range=&sparse; font.glyphs=glyphs;
    for (unsigned i=0;i<font.num_ranges;i++) {
        const uint8_t *p=data+u32(data+72)+12*i;
        ranges[i]=(range_t){u32(p),u32(p+4),(int32_t)u32(p+8)};
    }
    if (!u32(data+76)) {
        font.sparse_range=NULL;
    } else {
    const uint8_t *s=data+u32(data+76);
    sparse=(sparse_range_t){u32(s),u32(s+4),u32(s+8),disp,values};
    assert(sparse.r<=600 && sparse.m<=2500);
    for (unsigned i=0;i<sparse.r;i++) disp[i]=u16(data+u32(s+12)+i*2);
    for (unsigned i=0;i<sparse.m;i++) values[i]=u16(data+u32(s+16)+i*2);
    }
    for (unsigned i=0;i<font.num_glyphs;i++) {
        const uint8_t *g=data+u32(data+80)+8*i;
        memcpy(&glyphs[i],g,7);
        glyphs[i].natlas=g[7]>>2;
        glyphs[i].ntile=g[7]&3;
    }
}
const rdpq_font_t *rdpq_text_get_font(uint8_t id) {
    assert(id==FNT_DEFAULT); return &font;
}
void rdpq_paragraph_free(rdpq_paragraph_t *p) { free(p); }

static struct { cover_work_t draw; } grid_work;
static int caption_h_cached[TEXT_LINES_MAX+1], desc_scroll;
static int inspect_desc_top, inspect_desc_last;
static int track,first,last_y,rendered,draws;
enum { W = INSPECT_W-3*INSPECT_PAD-INSPECT_LEFT_W-2, H = INSPECT_BOXART_H - INSPECT_SYN_H - INSPECT_RAM_H };
#define RGBA32(r,g,b,a) 0
static void ui_components_box_draw(int x,int y,int r,int b,int color) {
    (void)color;
    assert(x>W && x<r && r<W+INSPECT_PAD && y>=0 && b<=H && b>y);
    if(track==0) assert(y==0 && b==H);
    else { first=y; last_y=b; }
    track++;
}
static void rdpq_set_scissor(int x,int y,int r,int b) {
    assert(!x && !y && ((r==W && b==H) || (r==DISPLAY_WIDTH && b==DISPLAY_HEIGHT)));
}
void rdpq_paragraph_render(const rdpq_paragraph_t *p,float x,float y) {
    assert(x==0 && p->bbox.y0+y>=0 && p->bbox.y1+y<=H);
    assert(p->chars[p->nchars].sort_key==0);
    for(int i=0;i<p->nchars;i++) {
        assert(p->chars[i].y+y>=0 && p->chars[i].y+y<H);
        assert(p->chars[i].font_id==1);
    }
    rendered=p->nchars;
    ++draws;
}
#include "inspect.inc"

static void draw(const char *d,int line) {
    memset(grid_work.draw.next.bytes,0xa5,sizeof grid_work.draw.next);
    track=rendered=draws=0;
    desc_scroll=line;
    int bottom=draw_inspect_description(d,0,0,W,H);
    rdpq_paragraph_t *p=(rdpq_paragraph_t *)(void *)grid_work.draw.next.bytes;
    assert(inspect_desc_top>=0 && bottom<=H && bottom==inspect_desc_top+p->bbox.y1-p->bbox.y0);
    assert(draws==1 && (track==0 || track==2));
}
static int height(const char *d,int w,int *count) {
    int len=strlen(d);
    rdpq_paragraph_t *p=rdpq_paragraph_build(&(rdpq_textparms_t){.width=w,.height=2040,.wrap=WRAP_WORD},1,d,&len);
    *count=p->nchars;
    int h=p->bbox.y1-p->bbox.y0;
    rdpq_paragraph_free(p);
    return h;
}
static void test_footer(const char *name) {
    const char *bars[][5]={
        {"A: Inspect","B: Move (hold)","S: Launch","C: Page","Z: Menu"},
        {"A: Ver","B: Añadir *","S: Jugar","C: ▲▼ Pág. ◀▶ Ini/Fin","Z: Menú"},
        {"A: Ver","B: Quitar *","S: Jugar","C: ▲▼ Pág. ◀▶ A/Z","Z: Menú"},
        {"A: View","B: Remove *","S: Launch","C: ▲▼ Page ◀▶ Ends","Z: Menu"},
        {"A: View","B: Remove *","S: Launch","C: ▲▼ Page ◀▶ A/Z","Z: Menu"},
        {"A: Ver","B: Quitar *","S: Jugar","C: Pág.","Z: Menú"},
        {"A: Ver","B: Mover","S: Jugar","C: Pág.","Z: Menú"},
        {"A: Colocar","B: Cancelar","S: Colocar",NULL,"R: Quitar (mant.)"},
        {"A: Place","B: Cancel","S: Place",NULL,"R: Unfav (hold)"},
        {"A: Jugar","B: Volver","S: Jugar","C: Avanzar","Z: Menú"},
        {"A: Abrir","B: Volver","S: Galería","C: Pág.","Z: Menú"},
        {"A: Inspect",NULL,"S: Launch","C: A-Z","Z: Menu"},
        {"A: Done","B: Done","S: Done",NULL,"R: Unfav (hold)"},
        {"A: Launch","B: Back",NULL,"C: Scroll","Z: Menu"},
        {"A: Launch","B: Back",NULL,"C: ◀▶ De-Blur ▼Text ▲Saves","Z: Menu"},
        {"A: Jugar","B: Volver",NULL,"C: ◀▶ De-Blur ▼Texto ▲Saves","Z: Salir"},
        {"A: Launch","B: Fav (hold)","S: Grid","C: Scroll","Z: Menu"},
        {"A: Open","B: Up",NULL,"C: Scroll","Z: Cancel"},
        {"A: Select","B: Delete","S: OK","","Z: Cancel"},
        {"A: Load","B: Back",NULL,"L: +ROM","Z: Options"},
        {"A: Link & play","B: Cancel",NULL,NULL,NULL},
        {NULL,NULL,NULL,NULL,"Z: File Browser"},
        {"A: Ficha","B: Mover (mant.)","S: Jugar","C: Pág.","Z: Menú"},
        {"A: Ficha",NULL,"S: Jugar","C: A-Z","Z: Menú"},
        {"A: Listo","B: Listo","S: Listo",NULL,"R: Quitar (mant.)"},
        {"A: Jugar","B: Volver",NULL,"C: Avanzar","Z: Menú"},
        {"A: Jugar","B: Fav. (mant.)","S: Galería","C: Avanzar","Z: Menú"},
        {"A: Abrir","B: Subir",NULL,"C: Avanzar","Z: Cancelar"},
        {"A: Elegir","B: Borrar","S: Aceptar","","Z: Cancelar"},
        {"A: Cargar","B: Volver",NULL,"L: +ROM","Z: Opciones"},
        {"A: Vincular y jugar","B: Cancelar",NULL,NULL,NULL},
        {"A: Copiar Pak","B: Volver",NULL,"L: Copiar nota","Z: Opciones"},
        {"A: Aplicar","B: Volver",NULL,"L: Guardar","Z: Opciones"},
        {"A: Reproducir","B: Volver",NULL,"C: ◀▶ Salto rápido",NULL},
        {"A: Cargar","B: Volver","S: Borrar","C: ◀ Mantén para ampliar",NULL},
        {"A: Load","B: Back","S: Delete","C: ◀ Hold to zoom",NULL},
        {"A: Confirmar","B: Cancelar","S: Confirmar",NULL,NULL},
        {"A: Confirm","B: Cancel","S: Confirm",NULL,NULL},
        {"A: Ajustar","B: Volver",NULL,NULL,"Z: Guardar"},
        {NULL,"B: Reintentar",NULL,NULL,"Z: Salir sin guardar"},
        {WELCOME_LANGUAGE,NULL,"S: Importar",NULL,"Z: Explorar"},
        {WELCOME_LANGUAGE,NULL,"S: Import",NULL,"Z: Browse"}
    };
    const int y=VISIBLE_AREA_Y1-KEY_D-4;
    const int left=42, edge=DISPLAY_WIDTH-left;
    const rdpq_font_t *face=rdpq_text_get_font(FNT_DEFAULT);
    assert(y>=GRID_Y1+2+caption_box_h(1)+1);
    key_bar_t row;
    int first_gap=0,min_gap=1024;
    for (unsigned k=0;k<sizeof(bars)/sizeof(*bars);k++) {
        key_bar_layout(&row,bars[k],k+1);
        assert(row.count>0 && row.count<=5 && row.revision==k+1);
        int right=0;
        for(int i=0;i<row.count;i++) {
            key_hint_t *h=row.hints+i;
            assert(!h->clipped && h->x>=left && h->label[1]==':');
            if(i) {
                int gap=h->x-right;
                if(gap<min_gap)min_gap=gap;
                if(k==0 && i==1)first_gap=gap;
                assert(gap>=KEY_MIN_SPACE);
            }
            rdpq_font_gmetrics_t m;
            assert(rdpq_font_get_glyph_metrics(face,h->label[0],&m));
            assert(h->key_dx+m.x0>=2 && h->key_dx+m.x1<=KEY_D-2);
            assert(h->key_dy+m.y0>=2 && h->key_dy+m.y1<=KEY_D-2);
            int x=h->x+KEY_D+KEY_GAP;
            right=x+h->width;
            assert(right<=edge);
            const char *s=h->label+3;
            int n=strlen(s);
            rdpq_paragraph_t *p=rdpq_paragraph_build(NULL,row.font,s,&n);
            assert(p->nchars>0);
            for(int j=0;j<p->nchars;++j) {
                rdpq_paragraph_char_t *c=p->chars+j;
                glyph_t *g=&face->glyphs[c->glyph];
                int x0=x-h->left+c->x+g->xoff;
                int x1=x-h->left+c->x+g->xoff2;
                assert(x0>=x && x1<=right && row.baseline+g->yoff>=0 &&
                       y+row.baseline+g->yoff2<=VISIBLE_AREA_Y1);
            }
            rdpq_paragraph_free(p);
        }
        if(row.count>1) assert(right==edge);
    }
    assert(first_gap>=KEY_MIN_SPACE && first_gap==(font.point_size==15 ? 29 : 26));
    bool was_es=ui_spanish;
    for(int es=0;es<2;es++)for(int mask=0;mask<8;mask++){
        ui_spanish=es;
        const char *guide=inspect_controls(mask&1,mask&2,mask&4);
        assert(!!guide==!!mask);
        if(!mask)continue;
        assert(strlen(guide+3)<=32);
        assert(!!strstr(guide,"Saves")==!!(mask&2));
        assert(!!strstr(guide,"▲")==!!(mask&2));
        assert(!!strstr(guide,"▼")==!!(mask&4));
        assert(!!strstr(guide,"◀▶ De-Blur")==!!(mask&1));
        const char *hints[]={UI("A: Launch","A: Jugar"),UI("B: Back","B: Volver"),NULL,guide,UI("Z: Menu","Z: Menú")};
        key_bar_layout(&row,hints,50+es*8+mask);
        assert(row.count==4);
        assert(row.hints[2].save_icon==!!(mask&2));
        for(int k=0;k<4;k++)assert(!row.hints[k].clipped);
    }
    ui_spanish=was_es;
    const char *huge[]={"A: Select item in this folder","B: Long label for an action",
        "S: Launch your selected item","C: Go to the previous page","Z: Go to the settings menu"};
    key_bar_layout(&row,huge,42);
    assert(row.hints[4].clipped && row.hints[4].x+KEY_D+KEY_GAP+row.hints[4].width<=edge);
    printf("%s footer: A/B gap %dpx, minimum gap %dpx over 32 EN/ES layouts. Labels, keycaps and long-name fallback OK.\n",
            name,first_gap,min_gap);
}
/* Run the actual popup renderer with each resident face. Check
   the current selection even with an empty separator before the last rows. */
typedef struct {
    int row_count, row_selected;
    bool left_align, hide_pending; unsigned char muted_row;
    struct { const char *text, *text_es; } list[32];
} component_context_menu_t;
static component_context_menu_t *get_current_submenu(component_context_menu_t *m){return m;}
static int hi0,hi1,expected_face,lines_in_menu,expected_row;
static void check_dialog(int w,int h) {
    assert(w>=240 && w<=VISIBLE_AREA_WIDTH);
    assert(h>0 && h<=VISIBLE_AREA_HEIGHT);
}
static void check_highlight(int x,int y,int r,int b,unsigned color) {
    assert(x>=VISIBLE_AREA_X0 && r<=VISIBLE_AREA_X1 && y>=VISIBLE_AREA_Y0 && b<=VISIBLE_AREA_Y1);
    hi0=y;hi1=b;
}
static void check_menu(const rdpq_paragraph_t *p,float x,float y) {
    x+=p->x0; y+=p->y0; /* same offsets as rdpq_paragraph_render */
    assert(p->nlines==lines_in_menu);
    int baseline[32],n=0;
    for(int i=0;i<p->nchars;i++) {
        rdpq_paragraph_char_t c=p->chars[i];
        assert(c.font_id==expected_face);
        const rdpq_font_t *f=rdpq_text_get_font(c.font_id);
        glyph_t *g=f->glyphs+c.glyph;
        assert(c.glyph!=f->ellipsis_glyph);
        assert(x+c.x+g->xoff>=VISIBLE_AREA_X0 && x+c.x+g->xoff2<=VISIBLE_AREA_X1);
        assert(y+c.y+g->yoff>=VISIBLE_AREA_Y0 && y+c.y+g->yoff2<=VISIBLE_AREA_Y1);
        int j=0;
        while(j<n && baseline[j]!=c.y)++j;
        if(j==n)baseline[n++]=c.y;
    }
    assert(n==lines_in_menu-1);
    for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)
        if(baseline[i]>baseline[j]){int t=baseline[j];baseline[j]=baseline[i];baseline[i]=t;}
    int b=y+baseline[expected_row];
    assert(b-6>=hi0 && b-6<hi1);
}
#define rdpq_paragraph_render check_menu
#define ui_components_dialog_draw check_dialog
#define ui_components_box_draw check_highlight
#define STL_DEFAULT 0
#define STL_GRAY 6
#include "context.inc"
#undef STL_DEFAULT
#undef STL_GRAY
#undef rdpq_paragraph_render
#undef ui_components_dialog_draw
#undef ui_components_box_draw
static void test_menu(void) {
    component_context_menu_t m={0};
    for(int count=5; count<=22;count++)for(int left=0;left<2;left++){
        m.left_align=left; m.muted_row=left?1:0;
        m.row_count=lines_in_menu=count;
        int split=count-4; m.list[split].text_es=NULL;
        for(int i=0;i<count;i++)
            m.list[i].text=i==split ? "" : (i==count-1 ? "Reset settings" :
                (i%2 ? "Rumble Feedback: Normal" : "Selection Zoom: Extra Large"));
        for(int i=0;i<count;i++) if(i!=split)
            m.list[i].text_es=i==count-1 ? "Restablecer ajustes" :
                 (i%2 ? "Idioma: Español" : "Zoom de selección: Extragrande");
        expected_face=FNT_DEFAULT;
        for(int i=0;i<count;i++)if(i!=split){
            m.row_selected=i;
            expected_row=i-(i>split);
            ui_components_context_menu_draw(&m);
        }
    }
    int rows=FILE_LIST_ENTRIES;
    int pitch=caption_box_h(2)-caption_box_h(1);
    assert((rows-1)*pitch+caption_box_h(1)-CAPTION_PAD<=FILE_LIST_AREA_H);
    assert(FILE_LIST_TOP_Y+rows*pitch<LAYOUT_ACTIONS_SEPARATOR_Y);
    printf("Menus: 5..22 rows, both alignments, selection and final row, %d file rows OK.\n", rows);
}

static void test_welcome(void) {
    {
        const rdpq_font_t *f=rdpq_text_get_font(FNT_DEFAULT);
        for (const char *q="áéíóúñüÁÉÍÓÚÑÜ¡¿★…ⒶⒷⓈⓏⓁⓇ◀▶▼▲";*q;) {
            int g=__rdpq_font_glyph(f,__utf8_decode(&q));
            assert(g>=0 && g<(int)f->num_glyphs && f->glyphs[g].xoff2!=0);
        }
    }
    char folder[1024];
    int written=snprintf(folder,sizeof(folder),WELCOME_FOLDER,"Favourites","Favourites");
    assert(written>0 && written<(int)sizeof(folder));
    const char *text[]={WELCOME_NEW,folder,INTRO_BUTTONS};
    for(int i=0;i<3;i++){
        int n=strlen(text[i]);
        int w=i==2?336:556, h=i==2?36:364;
        rdpq_paragraph_t *p=rdpq_paragraph_build(&(rdpq_textparms_t){
            .width=w,.height=h,.align=ALIGN_CENTER,.valign=VALIGN_CENTER,
            .wrap=WRAP_WORD},1,text[i],&n);
        int lines=1;
        for(const char *s=text[i];*s;s++)if(*s=='\n') ++lines;
        assert(p->nlines==lines && n==(int)strlen(text[i]));
        for (int j=0;j<p->nchars;j++) {
            rdpq_paragraph_char_t c=p->chars[j];
            glyph_t *g=font.glyphs+c.glyph;
            assert(c.glyph!=font.ellipsis_glyph);
            assert(p->x0+c.x+g->xoff>=0 && p->x0+c.x+g->xoff2<=w);
            if(i<2) {
                int y=VISIBLE_AREA_Y0+TEXT_MARGIN_VERTICAL+TEXT_OFFSET_VERTICAL+p->y0+c.y;
                assert(y+g->yoff>=SHELF_TOP && y+g->yoff2<LAYOUT_ACTIONS_SEPARATOR_Y);
            }
        }
        printf("Welcome %d: %d lines, %.0f x %.0f pixels, accents OK\n",i,lines,
               p->bbox.x1-p->bbox.x0,p->bbox.y1-p->bbox.y0);
        rdpq_paragraph_free(p);
    }
}

int main(int argc,char **argv) {
    assert(argc==3);
    read_font(argv[1]);
    assert(font.point_size==(!strcmp(argv[2],"Atkinson") ? 17 : 15));
    FILE *chars=fopen("assets/fonts/menu-latin.txt","rb");
    assert(chars);
    char glyphs_in_menu[2048]={0};
    size_t count=fread(glyphs_in_menu,1,sizeof(glyphs_in_menu)-1,chars);
    assert(count>339 && feof(chars));
    fclose(chars);
    int covered=0;
    for(const char *q=glyphs_in_menu;*q;) {
        uint32_t cp=__utf8_decode(&q);
        if(cp<32)continue;
        int idx=__rdpq_font_glyph(&font,cp);
        assert(idx>=0 && idx<(int)font.num_glyphs);
        assert(cp==' ' || font.glyphs[idx].xoff2!=0);
        ++covered;
    }
    assert(covered==339);
    printf("%s: %d menu characters present.\n",argv[2],covered);
    test_footer(argv[2]);
    test_welcome();
    test_menu();
    ui_spanish=true;
    test_menu();
    ui_spanish=false;
    assert(W==270 && H==200 && INSPECT_RAM_H==24 && INSPECT_BOXART_H==248 && INSPECT_BOXART_W==272);
    assert(INSPECT_W==568 && INSPECT_H==392);
    /* Even the largest possible Extra Large tile has less room in both axes.
       Compare fitted image sizes across landscape, square and JP art. */
    for (int sw=1;sw<=158;sw++) for(int sh=1;sh<=158;sh++) {
        cover_fit_t detail = cover_fit(sw,sh,INSPECT_BOXART_W,INSPECT_BOXART_H);
        cover_fit_t maximum = cover_fit(sw,sh,LAND_W*13/10+80,PORT_H*13/10+80);
        assert(detail.scale>maximum.scale);
    }
    assert(INSPECT_CENTER_X-INSPECT_W/2-GLOW_OUTER==GRID_X0);
    assert(INSPECT_CENTER_X+INSPECT_W/2+GLOW_OUTER==GRID_X1);
    assert(INSPECT_CENTER_Y-INSPECT_H/2-GLOW_OUTER==VISIBLE_AREA_Y0);
    assert(INSPECT_CENTER_Y+INSPECT_H/2+GLOW_OUTER==VISIBLE_AREA_Y1-KEY_D-8);
    int meta=INSPECT_H-INSPECT_HEAD_H-INSPECT_BOXART_H-INSPECT_INFO_H-7;
    printf("Footer %dpx, single row min %dpx, 3 lines: %dpx.\n",meta,caption_box_h(1)-2,caption_box_h(3)-2);
    assert(meta==60 && meta/3>=caption_box_h(1)-2 && text_lines_that_fit(meta)>=3);
    int before=0,after=0,checked=0,tallest=0;
    int pitch=caption_box_h(2)-caption_box_h(1);
    assert(pitch==font.ascent-font.descent+font.line_gap);
    memset(&grid_work.draw.focus,0x55,sizeof grid_work.draw.focus);
    for(int lang=0;lang<2;lang++)for(int i=0;i<GAME_DB_COUNT;i++){
        const char *d=lang ? catalog_es[i].description : game_db[i].description;
        if(!d||!*d)continue;
        int n;
        before+=height(d,164,&n)<=160;
        int size=height(d,W,&n);
        if(size>tallest)tallest=size;
        /* Count the drawable glyphs in the source independently. A too-long
           word must not silently turn a supposedly complete story into "…". */
        int glyphs_expected=0;
        for (const char *q=d;*q;) {
            int g=__rdpq_font_glyph(&font,__utf8_decode(&q));
            if(g>=0 && font.glyphs[g].xoff2!=0) ++glyphs_expected;
        }
        assert(glyphs_expected==n);
        int limit=size>H?(size-H+pitch-1)/pitch:0;
        draw(d,0); assert(desc_scroll==0 && rendered);
        if(!limit){assert(!track && rendered==n);++after;}
        else {
            assert(track==2 && first==0 && rendered<n);
            draw(d,10000);
            assert(desc_scroll==limit && last_y==H && rendered>0);
        }
        ++checked;
    }
    assert(checked==890 && after==checked);
    char long_text[1024]={0};
    for(int i=0;i<44;i++) strcat(long_text,"Full line of text.\n");
    strcat(long_text,"Last line $01 ^99");
    draw(long_text,0); assert(track==2 && first==0);
    int top=first;
    for(int i=1;i<45;i++){
        draw(long_text,i);
        assert(track==2 && first>=top && rendered>0);
        top=first;
    }
    assert(last_y==H && desc_scroll==45-(H-1)/pitch);
    draw("Short description",1);
    assert(!track && !desc_scroll && rendered>0);
    for(int i=0;i<COVER_WORK_BYTES;i++)assert(grid_work.draw.focus.bytes[i]==0x55);
    printf("%s: %d descriptions, %d fit at 164x160, %d fit at 270x200, max %d px plus RAM row. %d complete lines. Scroll and focus OK.\n",
        argv[2],checked,before,after,tallest,(H-1)/pitch);
}
