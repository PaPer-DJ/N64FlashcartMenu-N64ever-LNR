#ifndef LNR_INSPECT_HEADING_H
#define LNR_INSPECT_HEADING_H

/* The pinned SDK has no scaled paragraph API. Reuse its glyph rectangles,
   per-atlas upload blocks and the current font. Never allocate a heading
   font or a render target. See libdragon 5cb976a, rdpq_font_render_paragraph
   (Giovanni Bajo). Other builds and custom formats use the stock renderer. */
#if __has_include("../../libdragon/src/rdpq/rdpq_font_internal.h") || defined(LNR_HOST_HEADING)
#ifndef LNR_HOST_HEADING
#include "../../libdragon/src/rdpq/rdpq_font_internal.h"
#endif
static bool inspect_enlarged(const rdpq_paragraph_t *p, int x, int y, int w, int h) {
    const rdpq_font_t *f = rdpq_text_get_font(FNT_DEFAULT);
    if ((f->flags & FONT_FLAG_TYPE_MASK) != FONT_TYPE_ALIASED_OUTLINE || !p->nchars) return false;
    int x0=2048,y0=2048,x1=-2048,y1=-2048;
    for (int i=0; i<p->nchars; ++i) {
        const rdpq_paragraph_char_t *c=p->chars+i;
        const glyph_t *g=f->glyphs+c->glyph;
        if (c->x+g->xoff<x0) x0=c->x+g->xoff;
        if (c->y+g->yoff<y0) y0=c->y+g->yoff;
        if (c->x+g->xoff2>x1) x1=c->x+g->xoff2;
        if (c->y+g->yoff2>y1) y1=c->y+g->yoff2;
    }
    if (x1<=x0 || y1<=y0) return false;
    /* Fixed point in quarters of a pixel. Nearest sampling preserves the
       outline and avoids bleeding from adjacent glyphs in a packed atlas. */
    int quarter=5;
    if ((x1-x0)*quarter>w*4 || (y1-y0)*quarter>(h-3)*4) return false;
    int left=x+(w*4-(x1-x0)*quarter)/8, top=y+(h*4-(y1-y0)*quarter)/8;
    int atlas=-1, tile=0;
    for (int i=0; i<p->nchars; ++i) {
        const rdpq_paragraph_char_t *c=p->chars+i;
        const glyph_t *g=f->glyphs+c->glyph;
        const atlas_t *a=f->atlases+g->natlas;
        int gw=g->xoff2-g->xoff, gh=g->yoff2-g->yoff;
        if (gw<=0 || gh<=0) continue;
        if (atlas!=g->natlas) {
            atlas=g->natlas;
            rspq_block_run(a->up);
            rdpq_set_env_color(f->styles[STL_YELLOW].outline_color);
            rdpq_set_prim_color(f->styles[STL_YELLOW].color);
            rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
            tile=0;
        }
        int ntile=g->ntile;
        if (!a->sprite->hslices) {
            ntile=tile;
            rdpq_load_tile(ntile,g->s,g->t,g->s+gw,g->t+gh);
            tile=(tile+1)&7;
        }
        int dx=left+((c->x+g->xoff-x0)*quarter+2)/4;
        int dy=top+((c->y+g->yoff-y0)*quarter+2)/4;
        int ex=left+((c->x+g->xoff2-x0)*quarter+2)/4;
        int ey=top+((c->y+g->yoff2-y0)*quarter+2)/4;
        rdpq_texture_rectangle_scaled(ntile,dx,dy,ex,ey,g->s,g->t,g->s+gw,g->t+gh);
    }
    return true;
}
#else
#define inspect_enlarged(...) false
#endif
#endif
