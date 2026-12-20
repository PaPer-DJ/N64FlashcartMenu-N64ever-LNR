#ifndef LNR_TITLE_LINE_H
#define LNR_TITLE_LINE_H
#include <string.h>

/* One moving field at a time: selected title or inspected basename.
   Caller supplies the idle decoder lane. Break long names into literal
   UTF-8 spans to stay inside the SDK's signed 12-bit glyph coordinates. */
static int title_offset(uint32_t elapsed, int extra) {
    if(extra<=0) return 0;
    uint32_t walk=(uint32_t)extra*30u;
    elapsed%=1000u+walk+1500u;
    if(elapsed<1000u) return 0;
    elapsed-=1000u;
    return elapsed>=walk ? extra : (int)(elapsed/30u);
}

static rdpq_paragraph_t *title_span(void *scratch,const char *s,int n,int style) {
    rdpq_paragraph_t *p=scratch;
    p->flags=0;
    p->capacity=128;
    rdpq_paragraph_builder_begin(&(rdpq_textparms_t){.style_id=style},FNT_DEFAULT,p);
    rdpq_paragraph_builder_span(s,n);
    return rdpq_paragraph_builder_end();
}

static void title_line(void *scratch,const char *s,int x,int cy,int w,int style,
                       int slot,bool center) {
    if(!s || !*s || w<4) return;
    static uint32_t key,started;
    static int width;
    static const rdpq_font_t *face;
    const rdpq_font_t *f=rdpq_text_get_font(FNT_DEFAULT);
    uint32_t now=get_ticks_ms(),id=((uint32_t)slot<<12)^(unsigned)w^style;
    int len=0;
    while(s[len]) id=(id^(unsigned char)s[len++])*16777619u;
    if(id!=key || f!=face) {
        key=id;
        face=f;
        started=now;
        width=0;
        for(int i=0;i<len;) {
            int end=i+80<len?i+80:len;
            while(end>i && (s[end]&0xc0)==0x80) --end;
            if(end<=i) return;
            rdpq_paragraph_t *p=title_span(scratch,s+i,end-i,style);
            width+=p->advance_x;
            if(end==len && p->bbox.x1>p->advance_x) width+=(int)p->bbox.x1-p->advance_x;
            i=end;
        }
    }
    int extra=width+4-w;
    int dx=extra>0 ? -title_offset(now-started,extra) : center ? -extra/2 : 0;
    int left=x+2+dx;
    rdpq_set_scissor(x,cy-12,x+w,cy+12);
    for(int i=0;i<len && left<x+w;) {
        int end=i+80<len?i+80:len;
        while(end>i && (s[end]&0xc0)==0x80) --end;
        if(end<=i) break;
        rdpq_paragraph_t *p=title_span(scratch,s+i,end-i,style);
        if(p->nchars && left+p->advance_x>=x)
            rdpq_paragraph_render(p,left,cy+5);
        left+=p->advance_x;
        i=end;
    }
    rdpq_set_scissor(0,0,DISPLAY_WIDTH,DISPLAY_HEIGHT);
}
#endif
