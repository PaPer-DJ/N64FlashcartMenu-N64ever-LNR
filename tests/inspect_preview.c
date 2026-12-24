/* CPU-only references using the bundled art, fonts and ROM tables. Approximates RDP sampling and omits the background grid. */
#define LNR_CAPTURE
#include "inspect_card_test.c"
#undef main
#define BORDER_SEGS 10
#undef RGBA32
#define RGBA32(r,g,b,a) (((unsigned)(r)<<16)|((g)<<8)|(b))
static void fill(int x,int y,int r,int b,unsigned col) {
    for(int j=y;j<b;++j)for(int i=x;i<r;++i)pix(i,j,col,255);
}
#define ui_components_box_draw fill
#define rdpq_set_scissor(...) ((void)0)
#define rdpq_paragraph_render card_text
#define draw_inspect_description host_description
#include "preview.inc"
#include "icon_masks.inc"
#include "matches.inc"
static int pad_count,ram_x,ram_y;
static void shelf_icon(int g,int x,int y,color_t col) {
    if(g==GL_PAD) { assert(x==404 && y==375); pad_count++; }
    if(g==GL_RAM) { ram_x=x; ram_y=y+8; }
    for(int j=0;j<16;++j) for(int i=0;i<16;++i)
        pix(x+i,y+j,col,17*((glyph[g][2*j+i/8]>>(4*(7-i%8)))&15));
}
#define get_ticks_ms() 0
/* Inspect file text has the whole row after the document icon. */
static int file_clips;
static void file_clip(int x,int y,int r,int b) {
    if(!x && !y && r==640 && b==480) return;
    assert(x==66 && y==395 && r==596 && b==419);
    file_clips++;
}
#undef rdpq_set_scissor
#define rdpq_set_scissor file_clip
#include "ui_components/title_line.h"
/* Two connected controllers, a Rumble Pak and a Controller Pak, 4 MiB. */
static int mem_mib=4;
#define get_memory_size() (mem_mib<<20)
#define JOYPAD_PORT_FOREACH(port) for(int port=0;port<4;port++)
static int connected=2;
#define joypad_is_connected(port) ((port)<connected)
typedef enum { JOYPAD_ACCESSORY_TYPE_NONE, JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK, JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK } joypad_accessory_type_t;
#define joypad_get_accessory_type(port) ((port)==0?JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK:JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK)
static const char *player_label;
static void capture_players(const char *text, int x) {
    if(x==426) player_label=text;
}
#define inspect_line(text,x,...) (capture_players((text),(x)),inspect_line((text),(x),__VA_ARGS__))
#include "inspect_paks.h"
#undef inspect_line
static const struct { char code[5]; uint64_t check; unsigned cap; } limits[]={
#include "../tools/player_limits.inc"
};
static void check_paks(int id) {
    for(int lang=0;lang<2;lang++) {
        ui_spanish=lang;
        minx=44;maxx=596;miny=371;maxy=419;
        static const char *want[]={NULL,"1 Player","2 Players Max.","3 Players Max.","4 Players Max.",NULL};
        for(connected=0;connected<=4;connected++) for(unsigned n=0;n<=5;n++) {
            player_label=NULL;
            pad_count=file_clips=0;
            inspect_pak_row((inspect_paks_t){true,true,false,0},44,383,552,n);
            assert(want[n] ? player_label && !strcmp(want[n],player_label) : !player_label);
            inspect_file_row(44,407,552,"Juego (USA).z64",id);
            assert(pad_count==(n>=1 && n<=4) && file_clips==1);
        }
        connected=2;
        inspect_pak_row((inspect_paks_t){0},44,383,552,0);
        minx=326;maxx=596;miny=57;maxy=305;
        for(int m=4;m<=8;m+=4) for(int p=-1;p<=EXPANSION_PAK_FAULTY;p++) {
            mem_mib=m;
            inspect_paks_t caps={.known=p>=0,.expansion=p<0?0:p};
            for(int bottom=100;bottom<=281;bottom+=181) {
                inspect_ram_hint(caps,326,281,270,bottom);
                const rdpq_paragraph_t *text=(void*)grid_work.draw.next.bytes;
                int right=ram_x+22+(int)text->advance_x;
                assert(ram_x>=326 && right<=596 && abs((ram_x-326)-(596-right))<=1);
                assert(ram_y-8>=bottom+3 && ram_y+8<=305);
                assert(ram_y==(bottom==100 ? 122 : 292));
            }
        }
        mem_mib=4;
        for(int i=0;i<GAME_DB_COUNT;i++) {
            const char *desc=UI(game_db[i].description,catalog_es[i].description);
            draw(desc,0);
            const rdpq_paragraph_t *p=(void*)grid_work.draw.next.bytes;
            int bottom=inspect_desc_top+(int)(p->bbox.y1-p->bbox.y0);
            int y=inspect_ram_center(H,bottom);
            assert(!inspect_desc_last && y-8>=bottom+3 && y+8<=H+INSPECT_RAM_H);
        }
    }
    memset(rgb,0,sizeof(rgb));
}
static void capture(char **argv){
    ui_spanish=atoi(argv[4]);
    int id=0;
    while(id<GAME_DB_COUNT&&strncmp(argv[5],game_db[id].base,3))++id;
    assert(id<GAME_DB_COUNT);
    check_paks(id);
    ui_spanish=atoi(argv[4]);
    minx=0;miny=0;maxx=640;maxy=480;
    draw_glow_layer(36,28,604,420,4,162,28);
    draw_glow_layer(36,28,604,420,2,162,150);
    fill(36,28,604,420,0x0c0c14);
    rom_info_t info=header_info(argv[5],0,0);
    const char *blur=getenv("PREVIEW_BLUR");
    test_card(id,argv[5][3],blur);
    minx=0;miny=0;maxx=640;maxy=480;
    fill(44,307,596,308,0x364960);
    fill(44,370,596,371,0x364960);
    inspect_paks_t paks={info.features.known,info.features.rumble_pak,
                         info.features.controller_pak,info.features.expansion_pak};
    unsigned cap=0;
    for (unsigned j=0;j<sizeof(limits)/sizeof(limits[0]);j++)
        if (!strcmp(limits[j].code,argv[5])) cap=limits[j].cap;
    char file[128];
    snprintf(file,sizeof(file),"%s (%s).z64",!strcmp(argv[5],"NCFE")?"Clay Fighter 63 1-3":game_db[id].title,market_code(argv[5][3]));
    inspect_pak_row(paks,44,383,552,cap);
    inspect_file_row(44,407,552,file,id);
    const char *desc=UI(game_db[id].description,catalog_es[id].description);
    desc_scroll=0;
    int bottom=host_description(desc,326,81,270,H);
    inspect_ram_hint(paks,326,81+H,270,bottom);
    inspect_line(UI("Synopsis","Sinopsis"),326,inspect_desc_top-24,135,24,STL_BLUE,ALIGN_LEFT,false);
    key_bar_t bar={0};
    const char *guide=inspect_controls(blur!=NULL,getenv("PREVIEW_SAVES")!=NULL,inspect_desc_last>0);
    const char *labels[]={UI("A: Launch","A: Jugar"),UI("B: Back","B: Volver"),guide?NULL:UI("S: Launch","S: Jugar"),guide,UI("Z: Menu","Z: Menú")};
    key_bar_layout(&bar,labels,1);
    for(int k=0;k<bar.count;k++){
        key_hint_t *h=bar.hints+k;
        for(int j=0;j<24;++j)for(int i=0;i<24;i++) {
            int a=key_disc[j*12+i/2]>>(i%2?0:4);
            pix(h->x+i,VISIBLE_AREA_Y1-28+j,key_color(*h->label),(a&15)*17);
        }
        int n=1;
        rdpq_paragraph_t *p=rdpq_paragraph_build(&(rdpq_textparms_t){.style_id=*h->label=='Z'||*h->label=='C'?STL_KEY_INK:0},1,h->label,&n);
        card_text(p,h->x+h->key_dx,VISIBLE_AREA_Y1-28+h->key_dy);
        rdpq_paragraph_free(p);
        n=strlen(h->label+3);p=rdpq_paragraph_build(NULL,1,h->label+3,&n);
        card_text(p,h->x+28-h->left,VISIBLE_AREA_Y1-28+bar.baseline);
        if(h->save_icon)shelf_icon(GL_SAVE,h->x+28+h->width-16,VISIBLE_AREA_Y1-24,RGBA32(90,217,255,255));
        rdpq_paragraph_free(p);
    }
    static unsigned char art[65536];
    FILE *f=fopen(argv[3],"rb"); assert(f);
    size_t sz=fread(art,1,sizeof(art),f);fclose(f);
    int w=u16(art),h=u16(art+2);
    assert(sz>=8+2*w*h&&art[5]==130);
    cover_fit_t fit=cover_fit(w,h,272,INSPECT_BOXART_H);
    for(int j=0;j<(int)(h*fit.scale);j++)for(int i=0;i<(int)(w*fit.scale);i++){
        float x=(i+.5f)/fit.scale-.5f,y=(j+.5f)/fit.scale-.5f;
        x=fmaxf(0,x);y=fmaxf(0,y);
        int sx=(int)x,sy=(int)y;
        float rgba[4]={0};
        for(int l=0;l<=1;l++)for(int k=0;k<=1;k++){
            float amp=(k?x-sx:1-(x-sx))*(l?y-sy:1-(y-sy));
            unsigned c=u16(art+8+2*((sy+l<h?sy+l:sy)*w+(sx+k<w?sx+k:sx)));
            rgba[3]+=(c&1)*amp;
            for(int t=0;t<3;t++)rgba[t]+=amp*(c>>(11-5*t)&31)*255/31;
        }
        if(rgba[3]>.49f)pix(44+i+fit.x,57+j+fit.y,RGBA32((unsigned)rgba[0],(unsigned)rgba[1],(unsigned)rgba[2],255),255);
    }
    FILE *out=fopen(argv[6],"wb");assert(out);fprintf(out,"P6\n640 480\n255\n");fwrite(rgb,1,sizeof(rgb),out);fclose(out);
}
