/* Exercise the new one-line builder and IA8 heading draw calls with the
   actual packed fonts. Optional reference output is a CPU approximation. */
#define main run_text_tests
#include "inspect_text_test.c"
#undef main
#include "inspect_card.h"
#include "game_special.h"
#include "rom_custom.h"
#include <strings.h>
enum { STL_DEFAULT, STL_GREEN, STL_BLUE, STL_YELLOW, STL_ORANGE, STL_RED, STL_GRAY, STL_KEY_INK=14 };
typedef struct { char game_code[5]; bool is_disk; } grid_entry_t;
static rom_custom_t inspect_custom;
static bool inspect_has_custom,inspect_has_meta;
static game_meta_t inspect_meta;
static int inspect_platform,inspect_build;
static unsigned inspect_bytes;
static struct {const char *primary_path;} grid_items[1]={{"fallback"}};
static void fav_name_from_filename(const char *s,char *b,int n) { snprintf(b,n,"%s",s); }
static void game_display_name(int i,char *b,int n) { (void)i; snprintf(b,n,"?"); }
static int yellow_field;
static int atlas_id,field_count,ellipses,scaled,header,caption;
static int minx,maxx,miny,maxy;
static sprite_t sprite[64];
static atlas_t atlases[64];
static style_t styles[16];
#ifdef LNR_CAPTURE
#include "capture.inc"
#endif
static void glyph_draw(int x,int y,int r,int b,int u,int v,int w,int h,int style,int atlas) {
    assert(u>=0 && v>=0 && x<r && y<b && w>0 && h>0);
    assert(atlas>=0 && (unsigned)atlas<font.num_atlases);
    const uint8_t *spr=data+u32(data+u32(data+88)+atlas*12);
    assert(u+w<=u16(spr) && v+h<=u16(spr+2));
    assert(x>=minx && y>=miny && r<=maxx && b<=maxy);
    #ifdef LNR_CAPTURE
    raster(x,y,r,b,u,v,w,h,style,spr);
    #else
    (void)style;
    #endif
}
static void scale_rect(int tile,int x,int y,int r,int b,int s,int t,int u,int v) {
    assert(tile>=0 && tile<8);
    glyph_draw(x,y,r,b,s,t,u-s,v-t,STL_YELLOW,atlas_id);
    scaled++;
}
#define LNR_HOST_HEADING
#define rspq_block_run(arg) (atlas_id=(int)(uintptr_t)(arg))
#define rdpq_set_env_color(c) ((void)0)
#define rdpq_set_prim_color(c) ((void)0)
#define rdpq_mode_blender(m) ((void)0)
#define rdpq_load_tile(...) ((void)0)
#define rdpq_texture_rectangle_scaled scale_rect
#include "inspect_heading.h"
static void card_text(const rdpq_paragraph_t *p,float x,float y) {
    x+=p->x0; y+=p->y0;
    assert(p->nchars>0);
    if (y>=307) { field_count++; if(p->chars->style_id==STL_YELLOW) yellow_field++; }
    else if (p->chars->style_id==STL_YELLOW) header++;
    else caption++;
    for(int i=0;i<p->nchars;i++) {
        rdpq_paragraph_char_t c=p->chars[i];
        const glyph_t *g=font.glyphs+c.glyph;
        if(c.glyph==font.ellipsis_glyph) {
            assert(inspect_has_custom);
            ++ellipses;
        }
        glyph_draw(x+c.x+g->xoff,y+c.y+g->yoff,x+c.x+g->xoff2,y+c.y+g->yoff2,
                   g->s,g->t,g->xoff2-g->xoff,g->yoff2-g->yoff,c.style_id,g->natlas);
    }
}
#define rdpq_paragraph_render card_text
#include "card.inc"
#undef rdpq_paragraph_render
static void test_card(int i,char market,const char *blur) {
    const game_db_entry_t *g=game_db+i;
    inspect_meta=(game_meta_t){.title=g->title,.developer=g->developer,
        .release_jp=g->release_jp,.release_us=g->release_us,.release_eu=g->release_eu,
        .genre=UI(catalog_es[i].genre_en,catalog_es[i].genre_es)};
    grid_entry_t e={0};
    memcpy(e.game_code,g->base,3);
    e.game_code[3]=market;
    inspect_bytes=(!strcmp(g->base,"NGE")||!strcmp(g->base,"NCF"))?12582912:
                  (!strcmp(g->base,"NSM")||!strcmp(g->base,"NWR"))?8388608:33554432;
    inspect_has_meta=true;
    char fallback[128];
    yellow_field=scaled=header=field_count=caption=0;
    minx=44;maxx=596;miny=28;maxy=57;
    assert(!strcmp(inspect_title(0,fallback),g->title));
    inspect_line(inspect_title(0,fallback),44,28,552,INSPECT_HEAD_H,STL_YELLOW,ALIGN_CENTER,true);
    assert((scaled>0)+header==1);
    if (!strcmp(g->base,"NGE")) assert(scaled);
    miny=309;maxy=371;
    bool fallback_status=inspect_fields(&e,44,310,552,60,blur);
    assert(yellow_field==!!blur);
    assert(!fallback_status && field_count==(blur?12:10));
}
int main(int argc,char **argv) {
    assert(argc>=3);
    read_font(argv[1]);
    font.atlases=atlases;
    font.styles=styles;
    assert((font.flags & FONT_FLAG_TYPE_MASK)==FONT_TYPE_ALIASED_OUTLINE);
    for (unsigned i=0;i<font.num_atlases;i++) {
        const uint8_t *spr=data+u32(data+u32(data+88)+i*12);
        sprite[i].hslices=spr[6];
        atlases[i].sprite=&sprite[i];
        atlases[i].up=(void *)(uintptr_t)i;
    }
    for (int l=0;l<2;l++) {
        ui_spanish=l;
        const char *modes[]={NULL,UI("Disabled","Desactivado"),UI("Enabled","Activado"),
            UI("AA + Dither","AA + Tramado"),UI("Off (4 MB)","Desact. 4 MB"),UI("Off (manual)","No (manual)")};
        for(int i=0;i<GAME_DB_COUNT;++i)
            for(const char *p="EJP"; *p; ++p) test_card(i,*p,modes[i%6]);
        for(const char *p="EJNPYDFIHSWXULBCKGA?";*p;++p)
            for(int j=0;j<6;j++)test_card(0,*p,modes[j]);
        minx=326;maxx=596;miny=281;maxy=307;
        for(int j=1;j<6;j++){
            char status[48];
            snprintf(status,sizeof(status),UI("De-Blur available  %s","De-Blur disponible  %s"),modes[j]);
            inspect_line(status,326,282,270,24,STL_YELLOW,ALIGN_CENTER,false);
        }
        minx=44;maxx=596;miny=309;maxy=371;
    }
    printf("%s: %d card layouts, both locales, 3 regions, conditional De-Blur and combined region/video. Ellipses for long values: %d.\n",
           argv[2],GAME_DB_COUNT*6,ellipses);
    inspect_has_meta=false;
    char fallback[128];
    assert(!strcmp(inspect_title(0,fallback),"fallback"));
    inspect_has_custom=true;
    inspect_custom.field_count=6;
    for(int j=0;j<6;++j) {
        strcpy(inspect_custom.fields[j].label,"$02 ^22 literal");
        strcpy(inspect_custom.fields[j].value,"Prueba de texto largo, con tildes y $99.");
    }
    strcpy(inspect_custom.fields[0].label,"Título");
    assert(!strcmp(inspect_title(0,fallback),inspect_custom.fields[0].value));
    field_count=0; assert(inspect_fields(&(grid_entry_t){0},44,310,552,60,"Activado"));
    assert(field_count==10);
    inspect_has_custom=false;
    #ifdef LNR_CAPTURE
    if(argc==7) capture(argv);
    #endif
}
