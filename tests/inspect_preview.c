/* CPU-only reference for NGEE, 12 MiB. Approximates RDP sampling and omits the background grid. */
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
static void capture(char **argv){
    ui_spanish=atoi(argv[4]);
    int id=0;
    while(id<GAME_DB_COUNT&&strncmp(argv[5],game_db[id].base,3))++id;
    assert(id<GAME_DB_COUNT);
    minx=0;miny=0;maxx=640;maxy=480;
    draw_glow_layer(36,28,604,420,4,162,28);
    draw_glow_layer(36,28,604,420,2,162,150);
    fill(36,28,604,420,0x0c0c14);
    test_card(id,argv[5][3]);
    minx=0;miny=0;maxx=640;maxy=480;
    fill(44,355,596,356,0x364960);
    const char *desc=UI(game_db[id].description,catalog_es[id].description);
    desc_scroll=0;
    host_description(desc,326,81,270,272);
    inspect_line(UI("Synopsis","Sinopsis"),326,inspect_desc_top-24,135,24,STL_BLUE,ALIGN_LEFT,false);
    key_bar_t bar={0};
    const char *labels[]={UI("A: Launch","A: Jugar"),UI("B: Back","B: Volver"),NULL,UI("C: Scroll","C: Avanzar"),UI("Z: Menu","Z: Menú")};
    key_bar_layout(&bar,labels,1);
    for(int k=0;k<bar.count;k++){
        key_hint_t *h=bar.hints+k;
        for(int j=0;j<24;++j)for(int i=0;i<24;i++) {
            int a=key_disc[j*12+i/2]>>(i%2?0:4);
            pix(h->x+i,428+j,key_color(*h->label),(a&15)*17);
        }
        int n=1;
        rdpq_paragraph_t *p=rdpq_paragraph_build(&(rdpq_textparms_t){.style_id=k>=2?STL_KEY_INK:0},1,h->label,&n);
        card_text(p,h->x+h->key_dx,428+h->key_dy);
        rdpq_paragraph_free(p);
        n=strlen(h->label+3);p=rdpq_paragraph_build(NULL,1,h->label+3,&n);
        card_text(p,h->x+28-h->left,428+bar.baseline);
        rdpq_paragraph_free(p);
    }
    static unsigned char art[65536];
    FILE *f=fopen(argv[3],"rb"); assert(f);
    size_t sz=fread(art,1,sizeof(art),f);fclose(f);
    int w=u16(art),h=u16(art+2);
    assert(sz>=8+2*w*h&&art[5]==130);
    cover_fit_t fit=cover_fit(w,h,272,296);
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
