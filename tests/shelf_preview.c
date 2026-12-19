/* Reference frames with the real header, tab, footer and file-list code.
 * The RDP, controller state, file system and time are simulated on the PC. */
#define main skip_text
#include "inspect_text_test.c"
#undef main
#undef ui_margin_x
#undef ui_margin_y
#undef ui_offset_x
#undef ui_offset_y
#undef RGBA32
#include "settings.h"
#define RGBA32(r,g,b,a) (((unsigned)(r)<<16)|((g)<<8)|(b))
enum { STL_DEFAULT,STL_GREEN,STL_BLUE,STL_YELLOW,STL_ORANGE,STL_RED,STL_GRAY,STL_KEY_INK=14 };
#include "capture.inc"
typedef struct {int width,height; void *buffer; int fmt;} surface_t;
enum { FMT_I4, FMT_RGBA16, FMT_CART };
typedef struct {float scale_x,scale_y;} rdpq_blitparms_t;
static surface_t art[15],texture;
static unsigned ink;
static void pixel16(int x,int y,int c) {
    if(c&1) pix(x,y,RGBA32(((c>>11)&31)*255/31,((c>>6)&31)*255/31,((c>>1)&31)*255/31,255),255);
}
static void fill(int l,int t,int r,int b,unsigned col) {
    for(int y=t;y<b;y++)for(int x=l;x<r;x++)pix(x,y,col,255);
}
static void blit(const surface_t *src,int x,int y,const rdpq_blitparms_t *p) {
    float scale=p?p->scale_x:1;
    for(int j=0;j<(int)(src->height*scale);++j)for(int i=0;i<(int)(src->width*scale);++i){
        int k=(int)((j+.5f)/scale)*src->width+(int)((i+.5f)/scale);
        int c=src->fmt==FMT_CART?u16((uint8_t*)src->buffer+2*k):((uint16_t*)src->buffer)[k];
        pixel16(x+i,y+j,c);
    }
}
static void print_label(const rdpq_textparms_t *par,int face,int x,int y,const char *label) {
    int n=strlen(label);
    /* Match rdpq_text_printn, including the final character slot. */
    rdpq_paragraph_t *layout=calloc(1,sizeof(*layout)+(n+1)*sizeof(rdpq_paragraph_char_t));
    assert(layout);
    layout->capacity=n+1;
    rdpq_paragraph_t *p=__rdpq_paragraph_build(par,face,label,&n,layout);
    assert(p==layout && p->nchars<p->capacity);
    for(int i=0;i<p->nchars;i++) {
        rdpq_paragraph_char_t c=p->chars[i];
        glyph_t *g=font.glyphs+c.glyph;
        const uint8_t *spr=data+u32(data+u32(data+88)+g->natlas*12);
        int l=x+c.x+p->x0,t=y+c.y+p->y0;
        raster(l+g->xoff,t+g->yoff,l+g->xoff2,t+g->yoff2,g->s,g->t,g->xoff2-g->xoff,g->yoff2-g->yoff,c.style_id,spr);
    }
    free(layout);
}
#define rdpq_text_print print_label
#define rdpq_set_scissor(...) ((void)0)
#define ui_components_box_draw fill
#define rdpq_mode_push() ((void)0)
#define rdpq_mode_pop() ((void)0)
#define rdpq_set_mode_standard() ((void)0)
#define rdpq_mode_combiner(...) ((void)0)
#define rdpq_mode_alphacompare(...) ((void)0)
#define rdpq_mode_filter(...) ((void)0)
#define rdpq_set_prim_color(c) (ink=(c))
#define surface_make_linear(ptr,f,w,h) ((surface_t){w,h,ptr,f})
#define rdpq_tex_upload(t,s,p) (texture=*(s))
#define rdpq_tex_blit blit
static void icon_blit(int x,int y){
    uint32_t *v=texture.buffer;
    for(int j=0;j<16;j++)for(int i=0;i<16;i++)
        pix(x+i,y+j,ink,17*((v[2*j+i/8]>>(4*(7-i%8)))&15));
}
#define rdpq_texture_rectangle(t,x,y,...) icon_blit(x,y)
static int libs,players,ram_profile=8;
static struct {char name[32];} lib={"Nintendo 64"};
#define library_count() libs
#define library_get(i) (&lib)
#define bgm_playing() 1
static uint32_t ticks;
#define get_ticks_ms() (ticks+=550)
#define display_get_fps() (ram_profile==4?30:60)
#define get_memory_size() (ram_profile<<20)
#define JOYPAD_PORT_FOREACH(p) for(int p=0;p<4;p++)
#define joypad_is_connected(i) ((i)<players)
typedef enum { JOYPAD_ACCESSORY_TYPE_NONE, JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK, JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK } joypad_accessory_type_t;
#define joypad_get_accessory_type(i) (1+(i)%2)
typedef enum {ENTRY_TYPE_DIR,ENTRY_TYPE_DISK,ENTRY_TYPE_EMULATOR,ENTRY_TYPE_IMAGE,ENTRY_TYPE_MUSIC,ENTRY_TYPE_OTHER,ENTRY_TYPE_ROM,ENTRY_TYPE_ROM_CHEAT,ENTRY_TYPE_ROM_PATCH,ENTRY_TYPE_SAVE,ENTRY_TYPE_TEXT,ENTRY_TYPE_ARCHIVE,ENTRY_TYPE_ARCHIVED,ENTRY_TYPE_ROM_META} entry_type_t;
typedef struct {char *name;entry_type_t type;int size;} entry_t;
typedef struct {settings_t settings;struct {entry_t *list,*entry;int entries,selected;char *directory;} browser;} menu_t;
void hub_literal(char *out,int capacity,const char *src);
#include "shelf.inc"
#undef LINE
static void ui_components_actions_bar_buttons_draw(const char *a,const char *b,const char *s,const char *c,const char *z) {
    key_bar_t bar={0};
    const char *labels[]={a,b,s,c,z};
    key_bar_layout(&bar,labels,1);
    int y=VISIBLE_AREA_Y1-28;
    for(int k=0;k<bar.count;k++){
        key_hint_t *h=bar.hints+k;
        for(int j=0;j<24;++j)for(int i=0;i<24;i++) {
            int alpha=key_disc[j*12+i/2]>>(i%2?0:4);
            pix(h->x+i,y+j,key_color(*h->label),(alpha&15)*17);
        }
        char label[2]={*h->label,0};
        print_label(&(rdpq_textparms_t){.style_id=(*label=='Z'||*label=='C'||*label=='R')?STL_KEY_INK:0},1,h->x+h->key_dx,y+h->key_dy,label);
        print_label(NULL,1,h->x+28-h->left,y+bar.baseline,h->label+3);
    }
}
#define POPUP_MAX_VIS 11
#define strip_fs_prefix(a) a
#define path_get(a) a
static int popup_hscroll,popup_hscroll_sel,popup_scroll,link_pick_active,link_pick_src_is_disc;
static char link_pick_name[64];
static struct {char title[21],code[5];surface_t image;int index;}preview;
static bool file_star(menu_t *m,int i){return i==m->browser.selected;}
static int entry_is_favoritable(int t){return t==ENTRY_TYPE_ROM;}
#include "file_frame.inc"
static void check(const char *folder,int t,int f) {
    for(int y=0;y<480;y++) for(int x=0;x<640;x++)
        if(x<VISIBLE_AREA_X0||x>=VISIBLE_AREA_X1||y<VISIBLE_AREA_Y0||y>=VISIBLE_AREA_Y1)
            assert(!(rgb[y][x][0]|rgb[y][x][1]|rgb[y][x][2]));
    if(folder) {
        char file[512];
        snprintf(file,sizeof(file),"%s/%s-%s%s.ppm",folder,((const char*[]){"Modern","Classic","Premium","Retrowave"})[t],f?"Archivos":"Favoritos",ram_profile==4?"-4M":"");
        FILE *out=fopen(file,"wb"); assert(out);
        fprintf(out,"P6\n640 480\n255\n");fwrite(rgb,1,sizeof(rgb),out);fclose(out);
    }
    memset(rgb,0,sizeof(rgb));
}
static void capture(char **argv){
    char literal[32];
    hub_literal(literal,sizeof(literal),"日本^$Á");assert(!strcmp(literal,"日本__Á"));
    hub_literal(literal,5,"日本");assert(!strcmp(literal,"日"));
    hub_literal(literal,5,"\xe2");assert(!strcmp(literal,"?"));
    static uint8_t source[15][65536];
    for(int i=0;i<15;i++){
        FILE *f=fopen(argv[i+3],"rb"); assert(f);
        uint8_t *p=source[i]; size_t n=fread(p,1,65536,f); fclose(f);
        assert(n>=8+u16(p)*u16(p+2)*2 && p[5]==130);
        art[i]=(surface_t){u16(p),u16(p+2),p+8,FMT_CART};
    }
    entry_t entries[24]={{"Game Boy",0},{"Game Boy Color",0},{"NES",0},{"Saves",0},{"SNES",0},
        {"Banjo-Kazooie (USA).z64",ENTRY_TYPE_ROM,16<<20},{"Diddy Kong Racing (USA).z64",ENTRY_TYPE_ROM,12<<20},
        {"F-Zero X (USA).z64",ENTRY_TYPE_ROM,16<<20},{"GoldenEye 007 (USA).z64",ENTRY_TYPE_ROM,12<<20},
        {"Link's Awakening DX.gbc",ENTRY_TYPE_EMULATOR,1<<20},{"Metroid.nes",ENTRY_TYPE_EMULATOR,128<<10}};
    menu_t m={.settings={.margin_x=16,.margin_y=12,.show_hardware=true,.show_audio=true,.soundfx_enabled=true,.show_file_size=true},
        .browser={entries,entries+8,24,8,"/Juegos/"}};
    strcpy(preview.title,"GOLDENEYE 007"); strcpy(preview.code,"NGEE");preview.image=art[6];preview.index=8;
    for(int t=0;t<4;t++) for(int pass=0;pass<5;pass++) {
        ram_profile=pass==4?4:8;
        players=pass==0?2:pass==4?1:4; libs=pass==0||pass==4?0:8;
        ui_spanish=pass!=3;
        m.settings.soundfx_enabled=pass!=4;
        m.settings.show_fps=pass!=0;
        m.settings.margin_x=pass==1?32:pass==2?8:16;
        m.settings.margin_y=pass==1?24:pass==2?6:12;
        m.settings.theme=t;
        shelf_configure(&m.settings);
        shelf_header(&m,libs?pass:0);
        for(int k=0;k<15;k++) {
            int i=(k+7)%15;
            int x=VISIBLE_AREA_X0+8+i%5*((VISIBLE_AREA_WIDTH-16-5*104)/4+104);
            int y=(SHELF_TOP+SHELF_BOTTOM)/2+(i/5-1)*((SHELF_BOTTOM-SHELF_TOP+5)/3)-37;
            int grow=i==6?32:0;
            int w=104+grow*2,h=74+grow*2;
            if(grow) {cover_rect_t rect=cover_rect(art[i].width,art[i].height,w,h);w=rect.w;h=rect.h;}
            x-=(w-104)/2;y-=(h-74)/2;
            shelf_tile(x,y,w,h,i==6,false);
            cover_fit_t fit=cover_fit(art[i].width,art[i].height,w,h);
            blit(art+i,x+fit.x,y+fit.y,&(rdpq_blitparms_t){fit.scale,fit.scale});
        }
        shelf_footer("GoldenEye 007 (USA)","USA",7,15);
        ui_components_actions_bar_buttons_draw("A: Ver","B: Mover","S: Jugar","C: Pág.","Z: Menú");
        check(libs?NULL:argv[2],t,0);
        draw_file_popup(&m);
        check(libs?NULL:argv[2],t,1);
    }
}
int main(int argc,char **argv) {
    assert(argc==18); read_font(argv[1]);capture(argv);
    puts("40 host frames with real font, file-list and dashboard routines, both locales, 1/2/4 pads, 4/8 MiB, 0/8 libraries, 4 themes. Margins OK.");
}
