/* Serialize the per-character metrics and IA8 pixels, excluding atlas packing
   and glyph indices. This lets a slim font be compared to the full 1.1.0 one. */
#define main inspect_tests
#include "inspect_text_test.c"
#undef main

int main(int argc, char **argv) {
    assert(argc==2);
    read_font(argv[1]);
    FILE *f=fopen("assets/fonts/menu-latin.txt","rb");
    assert(f);
    char str[2048]={0};
    size_t n=fread(str,1,sizeof(str)-1,f);
    assert(n>0 && feof(f));
    fclose(f);
    unsigned count=0;
    for(const char *p=str;*p;) {
        uint32_t cp=__utf8_decode(&p);
        if(cp<32) continue;
        int idx=__rdpq_font_glyph(&font,cp);
        assert(idx>=0 && idx<(int)font.num_glyphs);
        glyph_t *g=font.glyphs+idx;
        int x=g->s,y=g->t,w=g->xoff2-g->xoff,h=g->yoff2-g->yoff;
        assert(u32(data+4)==3 && g->natlas<font.num_atlases);
        const uint8_t *spr=data+u32(data+u32(data+88)+g->natlas*12);
        int sx=u16(spr),sy=u16(spr+2);
        assert(x+w<=sx && y+h<=sy && spr[5]==141);
        printf("%u %u %d %d %d %d ",cp,g->xadvance,g->xoff,g->yoff,g->xoff2,g->yoff2);
        for(int j=0;j<h;j++) for(int i=0;i<w;i++)
            printf("%02x",spr[8+(j+y)*sx+x+i]);
        puts("");
        ++count;
    }
    assert(count==339);
}
