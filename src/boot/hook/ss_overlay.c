/* SC64SS save states: the in-game overlay and everything drawn on the screen.
 * Included by hook.c after the state engine and the SD mirror (needs pio_*,
 * pi_dma, sd_*, st_hdr, state_do_save, hook_cfg, pad_dma_poll, si_wait).
 *
 * All of this runs inside the exception with the game frozen: the VI keeps
 * showing the frame it was showing, we draw straight into that buffer through
 * the uncached segment, poll the controller with our own SI transfers, and when
 * the player leaves, the game continues and its next frame simply overwrites
 * what we drew. */

#include "ss_font.h"

#define STATE_OP_MENU   9u
#define VI_Y_SCALE_REG  (*(vu32 *)0xA4400034u)
#define SC64_CMD_TIME_GET 0x74u                /* 't' */
#define MENU_MAX_ROWS   8u
#define MSG_TICKS       75u                    /* combo feedback stays ~1.25 s */

/* a frozen frame */
struct ov_screen {
    uint32_t fb;        /* KSEG1 address of the displayed buffer */
    uint32_t width;     /* the stride (VI_WIDTH) */
    uint32_t vis;       /* the columns on screen: what the panel lays itself out in */
    uint32_t height;
    uint32_t bpp;       /* 2 or 4 */
    uint32_t scale;     /* 1 up to 511 visible columns, 2 from 512 */
    uint32_t height_all;   /* the lines as the VI shows them, the hook's home included (a screenshot in
                            * borrowed mode reads those from the stash; the panel never draws there) */
};

#if SC64SS_CARD_DIRECT
static uint32_t thumb_buf[THUMB_SECTOR_BYTES / 4u] __attribute__((aligned(16))) = {0};
#else
_Static_assert(sizeof(bounce)>=THUMB_W*24u,"capture block");
#endif
static uint32_t thumb_ready = 0;               /* the live thumbnail belongs to the next save */
/* (fb_origins, the last few displayed buffers, is defined ahead of ov_field_base below) */
static uint32_t fb_expect_width = 0;             /* the loaded world's VI_WIDTH: draw only once the live VI agrees */
static const char *msg_text = 0;
static uint32_t msg_ticks = 0;
static uint32_t menu_saves = 0, menu_loads = 0, menu_opens = 0;
#define MENU_CAM_ROW    1u                          /* the Game page's FREECAM HERE row */


/* ---- colours --------------------------------------------------------------- */
static uint32_t ov_rgb(const struct ov_screen *s, uint32_t r, uint32_t g, uint32_t b) {   /* 0..255 each */
    if (s->bpp == 2u) {
        return ((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | 1u;
    }
    return (r << 24) | (g << 16) | (b << 8) | 0xFFu;
}

static uint32_t fb_origins[3] = {0};           /* the last few displayed buffers: feedback is drawn on all */

/* An interlaced mode shows one buffer from two origins a line apart (the odd field's a
 * line in). The buffer begins at the lower one: anything drawn over its full height from
 * the other runs a line past its end, into whatever the game keeps there (a 640x480
 * game's heap: the panel's dimming corrupted a chunk header and its next free crashed). */
static uint32_t ov_field_base(uint32_t origin) {
    if (!vi_fld_lineoff || (vi_fld_seen != 3u)) return origin;
    uint32_t d = (vi_fld_lineoff > 0) ? (uint32_t)vi_fld_lineoff : (uint32_t)(-vi_fld_lineoff);
    if (((vi_fld_origin[0] + d) == vi_fld_origin[1]) || ((vi_fld_origin[1] + d) == vi_fld_origin[0])) {
        uint32_t lo = (vi_fld_origin[0] < vi_fld_origin[1]) ? vi_fld_origin[0] : vi_fld_origin[1];
        if ((origin == lo) || (origin == lo + d)) return lo;
    }
    for (uint32_t k = 0; k < 3u; k++) {
        if (fb_origins[k] && (origin == fb_origins[k] + d)) return fb_origins[k];
        if (fb_origins[k] && (fb_origins[k] == origin + d)) return origin;
    }
    return origin;
}

static void ov_screen_read(struct ov_screen *s) {
    uint32_t status = VI_STATUS_REG, origin = VI_ORIGIN_REG & 0x00FFFFFFu, width = VI_WIDTH_REG;
    uint32_t vv = VI_V_VIDEO_REG, ys = VI_Y_SCALE_REG & 0xFFFu;
    if (vi_frz_active && vi_frz_base0) origin = vi_frz_base0;   /* ORIGIN alternates per field during a freeze */
    origin = ov_field_base(origin);
    s->fb = 0xA0000000u | origin;
    s->width = width;
    s->bpp = ((status & 3u) == 3u) ? 4u : 2u;
    uint32_t lines = (((vv & 0x3FFu) - (vv >> 16)) / 2u);
    uint32_t h = (ys ? (lines * ys) / 1024u : lines);
    if (h < 200u) h = 240u;
    if (h > 480u) h = 480u;
    /* never a line past RDRAM */
    if (width && (origin < 0x00800000u)) {
        uint32_t max_all = (0x00800000u - origin) / (width * s->bpp);
        if (h > max_all) h = max_all;
    } else {
        h = 0;
    }
    s->height_all = h;
    /* never a line past the hook's home (0x807D0000, resident and borrowed alike): a
     * buffer that reaches the top of RAM (Castlevania LoD's interlaced hi-res mode keeps
     * one there; Rush 2049's and Indiana Jones' hi-res menus too) must not have the
     * panel dim or draw over the hook. A screenshot in borrowed mode still gets those
     * lines, from the stash (hook.c shot_take). */
    if (width && (origin < HOOK_HOME_OFF)) {
        uint32_t max_h = (HOOK_HOME_OFF - origin) / (width * s->bpp);
        if (h > max_h) h = max_h;
    } else {
        h = 0;
    }
    s->height = h;
    /* the columns the VI shows, from its window and horizontal scale: how much of the
     * stride is on screen. Castlevania LoD's hi-res draws 490 columns of a 640 stride
     * and shows just those (X_SCALE 0.77 over the full window); the rest is never on
     * screen nor repainted by the game, so a panel laid out over the stride was a
     * third too big, cut off on the right, and left flashing remnants there */
    uint32_t hv = VI_H_VIDEO_REG, xs = VI_X_SCALE_REG & 0xFFFu;
    uint32_t cols = ((hv & 0x3FFu) > (hv >> 16)) ? ((hv & 0x3FFu) - (hv >> 16)) : 0u;
    uint32_t vis = xs ? (cols * xs) / 1024u : width;
    if ((vis < 256u) || (vis > width)) vis = width;
    s->vis = vis;
    s->scale = (vis >= 512u) ? 2u : 1u;
}

static uint32_t ov_screen_ok(const struct ov_screen *s) {
    return ((s->fb & 0x00FFFFFFu) != 0) && (s->width >= 256u) && (s->width <= 640u) && (s->vis >= 256u) &&
           (s->height >= 160u);
}
#if SC64SS_CARD_DIRECT
/* the mode's check, the buffer's whole height: for the visit's display switch, whose work is a
 * shown buffer with no line of its own clear of our home (hook.c bufsw_begin) */
static uint32_t ov_mode_ok(const struct ov_screen *s) {
    return ((s->fb & 0x00FFFFFFu) != 0) && (s->width >= 256u) && (s->width <= 640u) && (s->vis >= 256u) &&
           (s->height_all >= 160u);
}
#endif

#define OV_STASH_CART   FRAME_STASH_PI         /* the picture under the panel: cart SDRAM above the slots (hook.c) */
static uint32_t stash_origin = 0, stash_len = 0;

/* the displayed frame -> cart, so it can be put back later (before a save from the
 * panel: states then never contain the panel; around a load: the picture holds until
 * the restored game draws its first frame) */
#if SC64SS_CARD_DIRECT
static uint32_t frame_stash(void) {           /* card-direct: nowhere to stash a frame (a save from the panel keeps it) */
    stash_len = 0;
    return 0;
}
#else
static uint32_t frame_stash(void) {
    struct ov_screen s;
    ov_screen_read(&s);
    stash_len = 0;
    if (!ov_screen_ok(&s)) return 0;
    uint32_t len = (s.width * s.height * s.bpp + 15u) & ~15u;
    if (len > FRAME_STASH_LEN) return 0;    /* (1.25 MiB: every mode fits; a save from the panel would otherwise keep the panel) */
    stash_origin = s.fb & 0x00FFFFFFu;
    dcache_writeback_all();
    for (uint32_t off = 0; off < len; off += STATE_CHUNK) {
        uint32_t n = ((len - off) < STATE_CHUNK) ? (len - off) : STATE_CHUNK;
        if (!pi_dma(0x80000000u | (stash_origin + off), OV_STASH_CART + off, n, 1u)) return 0;
    }
    stash_len = len;
    return 1;
}
#endif

/* the displayed buffer's RDRAM range (start offset from 0x80000000, byte length) */
static void ov_disp_range(uint32_t *start, uint32_t *len) {
    struct ov_screen s;
    ov_screen_read(&s);
    *start = 0; *len = 0;
    if (!ov_screen_ok(&s)) return;
    *start = s.fb & 0x00FFFFFFu;
    *len = (s.width * s.height * s.bpp + 15u) & ~15u;
}

/* After a save made with the panel on screen: the slot's copy of the displayed
 * buffer gets the clean frame stashed when the panel opened (cart -> bounce -> slot),
 * so the state never carries the panel while the screen never changes. */
#define bounce_buf bounce                 /* hook.c's transfer buffer: never in use at the same time (the borrowed
                                           * copies of a save end before this runs, the PNG writer has its own op) */
static void slot_patch_clean_frame(uint32_t slot_base) {
    if (!stash_len) return;
    uint32_t image = st_hdr.image_len;
    for (uint32_t off = 0; off < stash_len; off += sizeof(bounce_buf)) {
        uint32_t n = ((stash_len - off) < sizeof(bounce_buf)) ? (stash_len - off) : sizeof(bounce_buf);
        uint32_t dst = stash_origin + off;
        if (dst + n > image) break;              /* the buffer lies outside the saved image */
        if (!pi_dma((uint32_t)(uintptr_t)bounce_buf, OV_STASH_CART + off, n, 0u)) return;
        if (!pi_dma((uint32_t)(uintptr_t)bounce_buf, slot_base + STATE_IMAGE_OFF + dst, n, 1u)) return;
    }
}


static void ov_rect(const struct ov_screen *s, uint32_t x0, uint32_t y0, uint32_t w, uint32_t h, uint32_t color) {
    for (uint32_t y = y0; y < y0 + h; y++) {
        if (y >= s->height) break;
        if (s->bpp == 2u) {
            vu16 *row = (vu16 *)(s->fb + (y * s->width + x0) * 2u);
            for (uint32_t x = 0; (x < w) && (x0 + x < s->width); x++) row[x] = (uint16_t)color;
        } else {
            vu32 *row = (vu32 *)(s->fb + (y * s->width + x0) * 4u);
            for (uint32_t x = 0; (x < w) && (x0 + x < s->width); x++) row[x] = color;
        }
    }
}

/* darken the visible frame so the panel stands out (columns past the visible ones are
 * never on screen; left alone, the game need not repaint them) */
static void ov_dim(const struct ov_screen *s) {
    for (uint32_t y = 0; y < s->height; y++) {
        if (s->bpp == 2u) {
            vu16 *p = (vu16 *)(s->fb + y * s->width * 2u);
            for (uint32_t x = 0; x < s->vis; x++) {
                uint32_t v = p[x];
                p[x] = (uint16_t)(((v >> 2) & 0x39CEu) | 1u);      /* each channel / 4 */
            }
        } else {
            vu32 *p = (vu32 *)(s->fb + y * s->width * 4u);
            for (uint32_t x = 0; x < s->vis; x++) {
                uint32_t v = p[x];
                p[x] = ((v >> 2) & 0x3F3F3F00u) | 0xFFu;
            }
        }
    }
}

static void ov_glyph(const struct ov_screen *s,uint32_t x,uint32_t y,uint32_t sy,uint32_t c,uint32_t color) {
    const uint8_t *cols=ig_font[c-32u];
    for(uint32_t i=0;i<5;i++)
        for(uint32_t bits=cols[i],j=y;bits;bits>>=1,j+=sy)
            if(bits&1u) ov_rect(s,x+i*s->scale,j,s->scale,sy,color);
}

static void ov_text(const struct ov_screen *s,uint32_t x,uint32_t y,const char *str,uint32_t color) {
    for(;*str;str++,x+=7u*s->scale){
        uint32_t c=(uint8_t)*str;
        if(c>='a' && c<='z')c-=32u;
        ov_glyph(s,x,y,s->scale,c<32 || c>95?'?':c,color);
    }
}

static char *ov_cat(char *d, const char *src) {
    while (*src) *d++ = *src++;
    *d = 0;
    return d;
}

static char *ov_num2(char *d, uint32_t bcd) {           /* two BCD digits */
    *d++ = (char)('0' + ((bcd >> 4) & 0xFu));
    *d++ = (char)('0' + (bcd & 0xFu));
    *d = 0;
    return d;
}

static char *ov_dec(char *d, uint32_t v) {
    char tmp[12];
    uint32_t n = 0;
    do { tmp[n++] = (char)('0' + (v % 10u)); v /= 10u; } while (v);
    while (n) *d++ = tmp[--n];
    *d = 0;
    return d;
}

/* "20YY-MM-DD HH:MM" from the two SC64 RTC words, or "NO CLOCK" */
static void ov_stamp_text(char *d, uint32_t date, uint32_t time) {
    uint32_t year = (date >> 16) & 0xFFu, month = (date >> 8) & 0xFFu, day = date & 0xFFu;
    uint32_t hour = (time >> 16) & 0xFFu, minute = (time >> 8) & 0xFFu;
    if ((date == 0) || (month == 0) || (month > 0x12u) || (day == 0) || (day > 0x31u)) {
        ov_cat(d, "NO CLOCK");
        return;
    }
    d = ov_cat(d, "20"); d = ov_num2(d, year); *d++ = '-'; d = ov_num2(d, month); *d++ = '-'; d = ov_num2(d, day);
    *d++ = ' '; d = ov_num2(d, hour); *d++ = ':'; d = ov_num2(d, minute); *d = 0;
}

/* the cart's clock into the header (0 when unavailable) */
static void ov_stamp_now(uint32_t *date, uint32_t *time) {
    uint32_t d0 = 0, d1 = 0;
    *date = 0; *time = 0;
    if (!ensure_unlocked()) return;
    if (!sc64_command_long(SC64_CMD_TIME_GET, 0, 0, CMD_TIMEOUT_TICKS)) return;
    pio_read(SC64_DATA0, &d0);
    pio_read(SC64_DATA1, &d1);
    *time = d0;
    *date = d1;
}

/* ---- thumbnails --------------------------------------------------------------- */
/* 128 sample offsets, 96 row starts. One RGB332 conversion per pixel,
 * no quantizer or heap. Four aligned strips in the normal path. In direct
 * mode use the idle transfer lane for the columns, not the image tail. */
static void thumb_capture(void) {
    struct ov_screen s;
    ov_screen_read(&s);
    thumb_ready=0;
    if(!ov_screen_ok(&s))return;
    _Static_assert(THUMB_H==4u*24u && THUMB_W*(24u+2u)<=sizeof(bounce_buf),"strip and offsets");
#if SC64SS_CARD_DIRECT
    uint8_t *dst=(uint8_t *)thumb_buf;
    uint8_t *tail=(uint8_t *)bounce_buf;
#else
    uint8_t *dst=(uint8_t *)bounce_buf;
    uint8_t *tail=dst+24u*THUMB_W;
#endif
    typedef uint16_t thumb_col_t __attribute__((may_alias));
    thumb_col_t *col=(thumb_col_t *)tail;
    for(unsigned x=0;x<THUMB_W;x++)col[x]=(x*s.vis+s.vis/2u)/THUMB_W;
    for(unsigned y=0;y<THUMB_H;y++) {
        vi_frz_service();
        unsigned row=(y*s.height+s.height/2u)/THUMB_H*s.width;
        if(s.bpp==2u){
            const vu16 *p=(const vu16 *)s.fb+row;
            for(unsigned x=0;x<THUMB_W;x++) *dst++=thumb_pack16(p[col[x]]);
        }else{
            const vu32 *p=(const vu32 *)s.fb+row;
            for(unsigned x=0;x<THUMB_W;x++) *dst++=thumb_pack32(p[col[x]]);
        }
#if !SC64SS_CARD_DIRECT
        if(dst==(uint8_t *)bounce_buf+24u*THUMB_W) {
            dst=(uint8_t *)bounce_buf;
            dcache_writeback_all();
            if(!pi_dma((uint32_t)(uintptr_t)dst,THUMB_LIVE_PI+(y-23u)*THUMB_W,24u*THUMB_W,1u))return;
        }
#endif
    }
    thumb_ready=1;
}
static void thumb_store(uint32_t slot_base) {
#if SC64SS_CARD_DIRECT
    (void)slot_base;
#else
    if(!thumb_ready)return;
    dcache_writeback_all();
    for(unsigned b=0;b<THUMB_BYTES;b+=sizeof(bounce_buf)){
        unsigned n=THUMB_BYTES-b;
        if(n>sizeof(bounce_buf))n=sizeof(bounce_buf);
        if(!pi_dma((uint32_t)(uintptr_t)bounce_buf,THUMB_LIVE_PI+b,n,0u) ||
           !pi_dma((uint32_t)(uintptr_t)bounce_buf,slot_base+STATE_THUMB_OFF+b,n,1u)){
            st_hdr.flags&=~2u; /* the machine image can still be saved */
            return;
        }
    }
#endif
}

/* Stream each tile once in source order. The 3:2 and 2:1 magnifications
 * only replicate pixels at draw time. No zoom texture, no RDP calls. */
static unsigned thumb_draw(const struct ov_screen *s,uint32_t slot,uint32_t x0,uint32_t y0,uint32_t sy,unsigned out,unsigned ci) {
    unsigned width=ci==SLX_RGB332?THUMB_W:ci==SLX_V15?120u:80u;
    unsigned bytes=ci==SLX_RGB332?THUMB_BYTES:ci==SLX_V15?THUMB_V15_BYTES:THUMB_OLD_BYTES;
    if(out*s->scale+x0>s->vis || (out*3u/4u)*sy+y0>s->height)return 0;
    const vu32 *src=(const vu32 *)(0xA0000000u|((uint32_t)(uintptr_t)bounce_buf&0x1FFFFFFFu));
    dcache_writeback_all();
#if SC64SS_CARD_DIRECT
    if(slot && !cd_begin(cd_thumb_slot,0))return 0;
#endif
    unsigned b=0,dy=0,ay=width/2;
    for(unsigned y=0;y<width*3u/4u;y++){
        vi_frz_service();
        unsigned dx=0,ax=width/2,ny=dy;
        ay+=out;
        while(ay>=width){ay-=width;ny+=sy;}
        for(unsigned x=0;x<width;x++,b+=(ci?1:2)){
            unsigned idx=b%sizeof(bounce_buf);
            if(!idx) {
                unsigned n=bytes-b;
                if(n>sizeof(bounce_buf))n=sizeof(bounce_buf);
#if SC64SS_CARD_DIRECT
                if(slot && !cd_xfer((STATE_THUMB_OFF+b)/512u,(uint32_t)(uintptr_t)bounce_buf,(n+511u)/512u,0))return 0;
#else
                if(!pi_dma((uint32_t)(uintptr_t)bounce_buf,(slot?slot+STATE_THUMB_OFF:THUMB_LIVE_PI)+b,n,0u))return 0;
#endif
            }
            unsigned nx=dx;
            ax+=out;
            while(ax>=width){ax-=width;nx+=s->scale;}
            if(nx!=dx && ny!=dy){
                const volatile uint8_t *base=(const volatile uint8_t *)src+idx;
#if SC64SS_CARD_DIRECT
                if(!slot)base=(const uint8_t *)thumb_buf+b;
#endif
                unsigned p=ci?thumb_5551(*base):((unsigned)base[0]<<8)|base[1];
                if(s->bpp==4u) {
                    unsigned rgb=((p&0xf800u)<<16)|((p&0x7c0u)<<13)|((p&0x3eu)<<10);
                    p=rgb|((rgb>>5)&0x07070700u)|255u;
                }
                if(nx==dx+1 && ny==dy+1) {
                    unsigned pos=(y0+dy)*s->width+x0+dx;
                    if(s->bpp==2u)((vu16 *)s->fb)[pos]=(uint16_t)p;
                    else ((vu32 *)s->fb)[pos]=p;
                } else ov_rect(s,x0+dx,y0+dy,nx-dx,ny-dy,p);
            }
            dx=nx;
        }
        dy=ny;
    }
    return 1;
}

static void menu_rom_title(char *d) {
    uint32_t w;
    char *p = d;
    for (uint32_t i = 0; i < 5u; i++) {
        if (!pio_read(0xB0000020u + 4u * i, &w)) break;
        for (uint32_t k = 0; k < 4u; k++) {
            char c = (char)((w >> (24u - 8u * k)) & 0xFFu);
            if ((c < 32) || (c > 126)) c = ' ';
            *p++ = c;
        }
    }
    *p = 0;
    while ((p > d) && (p[-1] == ' ')) *--p = 0;   /* trailing blanks */
}

static const char *const speed_names[5]={"Normal","1/2","1/4","1/8","Step"};
static const uint32_t speed_divs[5]={1u,2u,4u,8u,SPEED_STEP};
#include "igr_panel.inc"

/* The first free physical slot, n if full, n+1 if full with a pending
 * request. Never treat a failed index read as a free slot or permission. */
static uint32_t card_gap(uint32_t n, uint32_t except) {
    unsigned pending=0;
    for(unsigned i=0;i<n;++i) {
        uint32_t st;
        if(i==except) continue;
        if(!slx_rd(SLX_CARD+12u*i,&st)) return SLX_NONE;
        if(!(st&255u)) return i;
        pending |= st&8u;
    }
    return n+!!pending;
}

static uint32_t pair_offer(uint32_t n,uint32_t slot) {
    uint32_t st=0;
    if(n<2 || n>254 || slot>=n || (hook_cfg.card_flags&2u) ||
       !card_info(slot,&st,0,0) || (st&255u)) return 0;
    uint32_t gap=card_gap(n,slot);
    return gap>=n && gap!=SLX_NONE;
}

/* Returns 0 = resume the game, 1 = load st_slot. Saves happen inside.
 * Two pages, L or R switches: Slots (states) and Options. */
static uint32_t menu_run(uint32_t cause, uint32_t mi) {
    struct ov_screen s;
    ig_panel_t ui;
    uint32_t n = card_count();
    menu_opens++;
    thumb_capture();                              /* the frame a save from here belongs to */
    ov_screen_read(&s);
    crumb(0x70u, (s.width << 16) | s.vis, (s.scale << 16) | s.height);   /* the panel's view of the screen */
    if (!ov_screen_ok(&s)) return 0;              /* (n == 0, states off: the Game page still serves) */
    frame_stash();                                /* the clean frame, put back under every save */
    if(stash_len)ov_dim(&s);
    ig_begin(&ui,&s);
    uint32_t vrows=(ui.h-59)/12;
    if(vrows>MENU_MAX_ROWS)vrows=MENU_MAX_ROWS;
    const unsigned shown=slot_rows(n);
    if(shown && vrows>shown)vrows=shown;

    /* the list is the card's: every file of this game, in a window of MENU_MAX_ROWS rows.
     * A row's date and time come from the index; the thumbnail from the cart slot holding
     * the state or, for one on the card only, from its file's head read into the scratch */
    uint32_t cur = (n && (hook_cfg.cur_slot < n)) ? hook_cfg.cur_slot : 0, top = 0;
    uint32_t prev = 0xFFFFu, confirm = 0, result = 0, redraw = 1, page = 0, grow = 0, exit_after = 0;
    /* Fixed actions first. Optional rows are absent from input AND drawing. */
    unsigned pak_on=!!(hook_cfg.spare&4u);
    unsigned speed_at=4u+pak_on;
    unsigned gcam=speed_at+((hook_cfg.spare&0x04000000u) && !borrowed_mode()?2u:0u);
    unsigned rows=gcam+MENU_CAM_ROW;
    uint32_t thumb_n = SLX_NONE;                  /* the card slot whose head is in the scratch */
    uint32_t cst = 0;                             /* the highlighted row's state word */
    if (pak_on && !borrowed_mode()) pak_live_from_cfg();
    if(st_pending==STATE_OP_EXIT){page=1;confirm=2;}
    unsigned zooming=0;
    uint32_t last_move = c0_count();
    const char *note = 0;
    crumb(0x71u, cur, n);                         /* about to draw */
    for (;;) {
        if (sd_state == 1u) sd_service();        /* a mirror write may still be streaming */
        if (redraw) {
            if(cur<top)top=cur;
            if(cur>=top+vrows)top=cur+1-vrows;
            cst=0;
            if(cur<n)card_info(cur,&cst,0,0);
            ig_action(&ui,page,grow,speed_at,cur,n,top,rows,vrows,confirm,cst,&thumb_n,note);
            note=0;
            redraw=0;
        }
        uint32_t b = 0;
        if (!pad_dma_poll(&b)) {
            uint32_t t1 = c0_count();
            while ((c0_count() - t1) < (46875u * 16u)) { vi_frz_service(); }
            continue;
        }
        uint32_t pressed = b & ~prev;
        if (prev == 0xFFFFu) pressed = 0;          /* the buttons that opened the menu do not count */
        prev = b;
        int32_t sy = (int32_t)(int8_t)(pif_stick_y), sx = (int32_t)(int8_t)(pif_stick_x);
        uint32_t up = (pressed & 0x0800u) != 0, down = (pressed & 0x0400u) != 0;
        uint32_t left = (pressed & 0x0200u) != 0, right = (pressed & 0x0100u) != 0;
        if ((c0_count() - last_move) > (46875u * 180u)) {
            if (sy > 40) up = 1;
            if (sy < -40) down = 1;
            if (sx < -40) left = 1;
            if (sx > 40) right = 1;
            if ((b & 0x0800u) && !up) up = 1;
            if ((b & 0x0400u) && !down) down = 1;
            if ((b & 0x0200u) && !left) left = 1;
            if ((b & 0x0100u) && !right) right = 1;
        }
        if (up || down || left || right) {
            last_move = c0_count();
        }
        /* Hold C-left to inspect the saved image. Do not redraw or poll
           storage on held frames, and never let a zoom chord act on a slot. */
        if(zooming){
            if(!(b&2u)){
                zooming=0;ig_begin(&ui,&s);redraw=1;
            }
        }else if(!confirm && !page && (cst&2u) && (pressed&2u)){
            zooming=1;
            unsigned w=(cst&SLX_RGB332) && ui.w>=260 && ui.h>=196?256:
                       ui.w>=244 && ui.h>=184?240:ui.h>=154?200:176;
            ig_preview(&ui,cur,cst,0,&thumb_n,w,1);
        }else if (!confirm && (pressed & 0x0030u)) {   /* L or R: the other page */
            page ^= 1u;
            grow=0;
            redraw = 1;
        } else if (confirm==7u) {
            /* The exit always goes through the normal unsaved-game warning.
             * Neither opening this help nor moving the cursor changes the SD. */
            if(pressed & 0xC000u) {
                confirm=(pressed & 0x4000u)?0u:2u;
                redraw=1;
            }
        } else if ((confirm == 2u) || (confirm == 3u)) {   /* leaving: yes or no */
            if (!(pressed & 0x4000u) && (pressed & (confirm==2u?0x9000u:0x8000u))) {
                if (confirm == 3u) {
                    confirm = 0;
                    exit_after = 1u;
                    goto do_save;
                }
                confirm = 0;
                ig_progress(&ui,IG("Leaving...","Saliendo..."));
                if (!menu_exit()) note = IG("Exit unavailable","Salida no disponible");   /* the cart did not switch */
                redraw = 1;
            } else if (pressed & 0x4000u) {
                confirm = 0;
                redraw = 1;
            }
        } else if (confirm == 5u) {              /* deleting: yes or no */
            /* A must be a fresh press after releasing C. B always wins. */
            if ((b & 0xF00Fu)==0x8000u && (pressed & 0x8000u)) {
                confirm = 0;
                ig_progress(&ui,IG("Deleting...","Borrando..."));
                note = cur<n && (cst&1u) && sd_state!=1u && card_delete(cur) ?
                    IG("State deleted","Estado borrado") :
                    IG("Delete failed","Error al borrar");
                ui.shown=thumb_n=SLX_NONE;
                redraw = 1;
            } else if (pressed & 0x4000u) {
                confirm = 0;
                redraw = 1;
            }
        } else if (page == 1u) {
            if (up || down) {
                grow = up ? ((grow + rows - 1u) % rows) : ((grow + 1u) % rows);
                redraw = 1;
                continue;
            }
            if (grow==3u && (left || right || (pressed&0x8000u))) {
                *digital_switch()^=1;
                redraw=1;
            } else if (pak_on && grow==4u && (left || right || (pressed & 0x8000u))) {
                if(!pak_try_move(left))note=IG("Busy. Resume and retry.","Ocupado. Reanuda y reintenta.");
                redraw = 1;
            } else if ((grow<3u || grow==gcam) && (left || right)) {   /* no value here: the other page */
                page = 0;
                redraw = 1;
                continue;
            }
            if (grow>=speed_at && grow<gcam && (left || right || (pressed & 0x8000u))) {
                if (grow == speed_at) {
                    speed_sel = (right || (pressed & 0x8000u)) ? ((speed_sel + 1u) % 5u) : ((speed_sel + 4u) % 5u);
                    speed_div = speed_divs[speed_sel];
                    step_prev = 0xFFFFu;
                } else {
                    slow_sound ^= 1u;
                }
                redraw = 1;
            } else if ((grow < 2u) && (pressed & 0x8000u)) {   /* A: exit, or suspend */
                if ((grow == 1u) && cur>=n) { note = IG("No slots","Sin ranuras"); redraw = 1; continue; }
                if ((grow == 1u) && (sd_state == 1u)) { note = IG("Card busy","Tarjeta ocupada"); redraw = 1; continue; }
                confirm = grow+2u;
                redraw = 1;
            } else if ((grow == gcam) && (pressed & 0x8000u)) {   /* A: FreeCam on the live game (the caller saves it to a scratch slot and views it) */
                result = 3u;
                break;
            } else if ((grow == 2u) && (pressed & 0x8000u)) {   /* A: delete the highlighted slot's state */
                if (!(cst & 0xFFu)) { note = IG("Empty slot","Ranura libre"); redraw = 1; continue; }
                if (sd_state == 1u) { note = IG("Card busy","Tarjeta ocupada"); redraw = 1; continue; }
                confirm = 5u;
                redraw = 1;
            }
            if (pressed & 0x5000u) {              /* B or Start: close */
                result = 0;
                break;
            }
        } else if (confirm == 6u) {              /* the refusal: back */
            if (pressed & 0xC000u) {
                confirm = 0;
                redraw = 1;
            }
        } else if (confirm) {                    /* 1 overwrite, 4 the last empty slot */
            if (pressed & 0x8000u) {              /* A: go on */
                confirm = 0;
                goto do_save;
            }
            if (pressed & 0x4000u) {              /* B */
                confirm = 0;
                redraw = 1;
            }
        } else {
            if (n && (up || down)) {
                cur = up ? ((cur + shown - 1u) % shown) : ((cur + 1u) % shown);
                redraw = 1;
            }
            if (n && (pressed & 0x0008u)) {       /* C-up: a page up */
                cur = (cur >= vrows) ? (cur - vrows) : 0u;
                redraw = 1;
            }
            if (n && (pressed & 0x0004u)) {       /* C-down: a page down */
                cur = ((cur + vrows) < shown) ? (cur + vrows) : (shown - 1u);
                redraw = 1;
            }
            if (left || right) {                  /* the Game page, as L and R */
                page = 1u;
                grow=0;
                redraw = 1;
                continue;
            }
            if (pressed & 0x4000u || pressed & 0x1000u) {   /* B or Start: close */
                result = 0;
                break;
            }
            /* A movement and a command may arrive in the same SI poll.
             * Never apply a button to a slot the player has not seen yet. */
            if(redraw)continue;
            if(cur>=n) {
                if((pressed & 0xA001u)==0x8000u && n && cur<n+2 && ui.gap!=SLX_NONE) {
                    if(ui.gap<n)cur=ui.gap;
                    else confirm=7u;
                    redraw=1;
                }
            } else if(b&1u) {
                /* C-right never loads or saves, even in a chord. */
                if((pressed&1u) && !(b&0xF03Eu) && (cst&1u)) {
                    if(sd_state==1u) note=IG("Card busy","Tarjeta ocupada");
                    else confirm=5u;
                    redraw=1;
                }
            } else if ((pressed & 0x8000u) && (cst & 0xFFu)) {   /* A: load */
                if (borrowed_mode() && (cst & SLX_RESIDENT)) { confirm = 6u; redraw = 1; continue; }   /* saved with Slow motion on: it needs it */
                if (sd_state == 1u) { note = IG("Card busy","Tarjeta ocupada"); redraw = 1; continue; }
                ig_progress(&ui,(cst & 0xFF00u) ? IG("Loading...","Cargando...") : IG("Reading card...","Leyendo tarjeta..."));
                uint32_t base = card_bind(cur, 1u, 0xFFu);   /* its cart slot; the file read in when it is not there */
                if (!base) { note = IG("Card error","Error de tarjeta"); redraw = 1; continue; }
                st_slot = base;
                st_card = cur;
                hook_cfg.cur_slot = cur;
                result = 1;
                menu_loads++;
                ig_progress(&ui,IG("Loading...","Cargando..."));
                /* the press must be over before the load starts: the loaded game's first
                 * poll found the A that picked the slot and acted on it (Episode I Racer);
                 * a tap shorter than a poll never showed it */
                {
                    uint32_t t1 = c0_count();
                    while ((c0_count() - t1) < (46875u * 1000u)) {
                        if (!pad_dma_poll(&b) || !(b & 0x8000u)) break;
                        vi_frz_service();
                    }
                }
                break;
            }
            if (cur<n && !(b&1u) && (pressed & 0x2000u)) {       /* Z: save */
                if (sd_state == 1u) { note = IG("Card busy","Tarjeta ocupada"); redraw = 1; continue; }
                if (cst & 0xFFu) { confirm = 1; redraw = 1; continue; }
                if ((n<2 || n>254) && card_gap(n,cur)>=n) { confirm=4u; redraw=1; continue; }
                goto do_save;
            }
        }
        {
            uint32_t t1 = c0_count();
            while ((c0_count() - t1) < (46875u * 16u)) { vi_frz_service(); }
        }
        continue;
do_save:
        {
            if(cur>=n) continue;  /* including Save & exit on the Game tab */
            ig_progress(&ui,exit_after ? IG("Saving and exiting...","Guardando y saliendo...") : IG("Saving...","Guardando..."));
            uint32_t base = card_bind(cur, 0, 0xFFu);   /* a cart slot for it (the least recently used one goes) */
            if (!base) {
                note = IG("No free space","Sin espacio libre");
                st_pair=0;
                exit_after = 0;
                st_suspend = 0;
                redraw = 1;
                continue;
            }
            st_slot = base;
            st_card = cur;
            hook_cfg.cur_slot = cur;
            st_dma_ticks = 0;
            uint32_t added=pair_offer(n,cur);
            st_pair=(added || (cst&8u)) ? n : 0;
            st_suspend=exit_after;
            uint32_t r = state_do_save(cause, mi);
            st_suspend = st_pair = 0;
            if (r == ST_OK) {
                slot_patch_clean_frame(st_slot);  /* the state gets the frame under the panel */
                rom_write_set(0);                 /* before the mirror (see the combo save path) */
                card_set(cur, st_hdr.flags, st_hdr.stamp, st_hdr.stamp_time, st_hdr.image_len);
                unsigned mirrored=sd_write_card2(cur,st_slot,0);
                if (!mirrored && sd_state==1u) {
                    sd_pending_slot = st_slot;
                }
                ui.shown=thumb_n=SLX_NONE;
                menu_saves++;
                note = !added ? IG("State saved","Estado guardado") : ui.w>=280 ?
                    IG("Saved. +2 on restart if space allows.","Guardado. +2 al reiniciar si hay espacio.") :
                    IG("Saved. +2 on restart if space.","Guardado. +2 al volver si caben.");
                if(!mirrored && sd_state!=1u) {
                    note=IG("Check SD. Save not confirmed.","Revisa SD. Guardado sin confirmar");
                    exit_after=0;
                }
                if (exit_after) {
                    exit_after = 0;
                    ig_progress(&ui,added?note:IG("Leaving...","Saliendo..."));
                    if (!menu_exit()) note = IG("Exit unavailable","Salida no disponible");
                }
            } else {
                note = IG("Save failed","Error al guardar");
                exit_after = 0;
            }
            /* the panel is still there; the frame under it is unchanged */
            redraw = 1;
        }
    }
    c0_set_compare(c0_count() + 46875u);          /* the OS timer after a long freeze */
    return result;
}

/* ---- quick-combo feedback drawn after the fact -------------------------------------
 * Shadowed text, drawn once into each buffer as it becomes the displayed one (checked
 * on every exception, so it lands within a few hundred microseconds of the swap). The
 * earlier version painted a box and the text into the three buffers last seen on every
 * VI tick: ~17000 uncached stores in Turok 2's hi-res mode (2.7 ms), which held the
 * game's own VI programming past the top of the field and made the picture judder for
 * as long as the message was up. */
static uint32_t fb_drawn = 0;

/* interlaced modes show one buffer from two origins a line apart: one name for both */
/* Another whole frame buffer of the game's, clear of the hook's home, for the panel when the
 * one on screen reaches into the home: the last buffers the VI showed (the monitor's history
 * in the cart buffer, borrowed mode), the one on screen
 * and anything over it left out, an interlaced field's second origin (a line into its
 * buffer) left out for its base. 0 when there is none. */
static uint32_t ov_other_buffer(const struct ov_screen *s) {
    uint32_t cand[3] = {0, 0, 0}, i, j, line = s->width * s->bpp, size = line * s->height_all;
    uint32_t shown = s->fb & 0x00FFFFFFu;
    uint32_t d = (vi_fld_lineoff > 0) ? (uint32_t)vi_fld_lineoff : (uint32_t)(-vi_fld_lineoff);
    if (!size) return 0;
    {   /* the monitor's history (borrowed mode; a resident game cannot have a buffer under the hook) */
        uint32_t magic = 0;
        if (!borrowed_mode() || !pio_read(VIHIST_BRAM + 0xCu, &magic) || (magic != 0x56494831u)) return 0;
        for (i = 0; i < 3u; i++) {
            if (!pio_read(VIHIST_BRAM + 4u * i, &cand[i])) return 0;
        }
    }
    for (i = 0; i < 3u; i++) {
        uint32_t c = cand[i] & 0x00FFFFFFu;
        if ((c < 0x1000u) || (c + size > HOOK_HOME_OFF)) continue;      /* whole, and clear of the home */
        if ((c + size > shown) && (c < shown + size)) continue;         /* the one on screen, or over it */
        if (d) {
            for (j = 0; j < 3u; j++) {
                if (((cand[j] & 0x00FFFFFFu) + d) == c) break;             /* a field's second origin: its base is listed too */
            }
            if (j < 3u) continue;
        }
        return c;
    }
    return 0;
}

static uint32_t fb_same_buffer(uint32_t origin) {
    if (vi_fld_lineoff && (vi_fld_seen == 3u)) {
        uint32_t d = (uint32_t)vi_fld_lineoff;
        for (uint32_t k = 0; k < 3u; k++) {
            if (fb_origins[k] && ((origin == fb_origins[k] + d) || (origin == fb_origins[k] - d))) {
                return (fb_origins[k] < origin) ? fb_origins[k] : origin;   /* the buffer's base */
            }
        }
    }
    return ov_field_base(origin);
}

static void feedback_service(void) {
    if (!msg_ticks || !msg_text) return;
    uint32_t origin = fb_same_buffer(VI_ORIGIN_REG & 0x00FFFFFFu);
    if (!origin || (origin == fb_drawn)) return;
    if (fb_expect_width && (VI_WIDTH_REG != fb_expect_width)) return;   /* the game has not set its mode yet */
    if ((VI_STATUS_REG & 3u) == 0) return;                               /* blanked: the origin may be stale */
    struct ov_screen s;
    ov_screen_read(&s);
    if (!ov_screen_ok(&s)) return;
    s.fb = 0xA0000000u | origin;
    if ((origin + s.width * s.height * s.bpp) > 0x007C0000u) return;   /* never past the image (the hook lives above it) */
    uint32_t sc = s.scale, x = 22u * sc, y = s.height - 36u * sc;
    ov_text(&s, x + sc, y + sc, msg_text, ov_rgb(&s, 8, 8, 24));
    ov_text(&s, x, y, msg_text, ov_rgb(&s, 255, 220, 60));
    fb_drawn = origin;
}

static uint32_t ready_shown = 0, ready_origin0 = 0, ready_ticks = 0;

static void feedback_tick(void) {
    uint32_t origin = fb_same_buffer(VI_ORIGIN_REG & 0x00FFFFFFu);
    if (!ready_shown && hook_cfg.feedback) {
        /* Once the game is up and showing its own picture, never earlier: right after
         * the hand-over the VI still points at the menu's leftover buffer, which is
         * where the game is loading its code (Mario 64 booted to a black screen when
         * the text went there). So: the origin has moved on from the one seen first,
         * the VI shows a picture, the game has polled the controller, two seconds in. */
        uint32_t o = VI_ORIGIN_REG & 0x00FFFFFFu;
        if (ready_origin0 == 0) ready_origin0 = o ? o : 1u;
        if ((++ready_ticks > 120u) && pad_valid && o && (o != ready_origin0) && ((VI_STATUS_REG & 3u) != 0)) {
            struct ov_screen s;
            ov_screen_read(&s);
            if (ov_screen_ok(&s)) {
                ready_shown = 1;
                feedback_show("SAVE STATES READY");
            }
        }
    }
    if (origin && (origin != fb_origins[0])) {
        fb_origins[2] = fb_origins[1];
        fb_origins[1] = fb_origins[0];
        fb_origins[0] = origin;
    }
    if (msg_ticks) msg_ticks--;
    feedback_service();
}

/* A load replaced the world: the buffers seen so far may be anything now. */
static void feedback_reset(uint32_t origin, uint32_t width) {
    fb_origins[0] = origin;
    fb_origins[1] = 0;
    fb_origins[2] = 0;
    fb_drawn = 0;
    fb_expect_width = width;
}

static void feedback_show(const char *text) {
    if (!hook_cfg.feedback) return;
    msg_text = text;
    msg_ticks = MSG_TICKS;
}

/* Borrowed mode: a declined FreeCam has no tick of ours after the visit to carry its message
 * (the game resumed with nothing said, Resident Evil 2's 2D rooms), so it goes on the loaded
 * frame here and the game is held a second to show it. */
static void view_decline_notice(void) {
    struct ov_screen s;
    if (!hook_cfg.feedback) return;
    ov_screen_read(&s);
    if (!ov_screen_ok(&s)) return;
    {
        /* at the top of the picture: every mode shows its first lines, while the bottom of the
         * height ov_screen_read guesses can lie past a short buffer (Resident Evil 2's title:
         * 264 wide, 32-bit, scaled 0.75 in the VI; the message went unseen there) */
        uint32_t sc = s.scale, x = 22u * sc, y = 16u * sc, t0 = c0_count();
        ov_text(&s, x, y, "NO FRAME TO FLY", ov_rgb(&s, 255, 220, 60));   /* (no shadow line: the blob's 128 KiB are full) */
        while ((c0_count() - t0) < (46875u * 1000u)) vi_frz_service();
    }
}
