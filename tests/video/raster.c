#include "baseframe.inc"
#include "colors.inc"
static const char *outdir;
static surface_t cards[3];
void panels(bool);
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
int main(int argc,char **argv){
    assert(argc==4);
    outdir=argv[2];
    read_font(argv[1]);
    ui_margin_x=16; ui_margin_y=12;
    panels(atoi(argv[3])!=0);
    puts("Video panels: NTSC, PAL, PAL60, trial screens and controls in EN/ES rendered on host.");
    return 0;
}
