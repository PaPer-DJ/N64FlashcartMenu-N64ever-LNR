#include "menu/ui_language.h"
#include "../az_nav.h"
#include "../welcome.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <malloc.h>
#include <fatfs/ff.h>

#include "../bookkeeping.h"
#include "../cover_cache.h"
#include "../disclink.h"
#include "../disk_info.h"
#include "../fonts.h"
#include "../game_metadata.h"
#include "../game_special.h"
#include "../library.h"
#include "../path.h"
#include "../rom_custom.h"
#include "../rom_info.h"
#include "../settings.h"
#include "../screensaver_controls.h"
#include "../sound.h"
#include "../ui_components/constants.h"
#include "utils/fs.h"
#include "views.h"
#include "hub.h"
#include "../rumble.h"
#include "../inspect_card.h"
#include "../inspect_heading.h"

#include "../ui_components/shelf.h"
#include "../ui_components/title_line.h"

/* Favorites, pinned libraries (or the empty guide), Files. Files owns its
   own view, so the grid owner's index never changes while it is open. */
#define GRID_X0             (VISIBLE_AREA_X0)
#define GRID_Y0             (grid_y0())
#define GRID_X1             (VISIBLE_AREA_X1)
#define GRID_Y1             SHELF_BOTTOM
static int grid_y0(void) {
    return SHELF_TOP;
}

/* ---------- Flow (masonry) layout ----------
   Small tiles always use five columns. Large box rows can pack more
   Japanese vertical covers across.  Orientation comes from the ROM region byte (4th game-code
   character), so it is known synchronously — no need to wait for the PNG to
   decode, and the layout never reflows once a cover loads. */
#define G_PADX              8
#define G_PADY              0
#define G_GAP               (OVERSCAN_HEIGHT>20 ? 2 : 5)
#define LAND_W              104     /* landscape cover cell (≈158:112) */
#define LAND_H              74
#define PORT_W              80      /* Japanese vertical cover cell (taller, narrower) */
#define PORT_H              112
/* Filename caption strip ADDED to the bottom of a tile when captions are on (same
   setting for every tab) -- disambiguates ROM hacks that share their base game's art.
   Its height is measured from the live font at runtime (see caption_box_h), never
   hardcoded: rdpq silently discards a text line that doesn't fit its box. */
#define CAPTION_PAD         2       /* breathing room between the art edge and the glyphs */
#define TEXT_LINES_MAX      4       /* upper bound for the measured line-height cache */
/* Full-name strip under the grid, above the action bar. The buttons start
   at y=428, leaving room for the name strip below GRID_Y1,
   which is why this strip costs the grid no height and can never drop a tile row. */
#define FOOTER_GAP          2       /* px between the tile area and the full-name strip */

/* Inspect replaces the entire shelf, including the tab bar. Keep its rim
   inside the CRT safe area. The footer begins at y=428, four pixels below
   the outer edge. No additional framebuffer or upscaled image is stored. */
#define INSPECT_W           (VISIBLE_AREA_WIDTH - 2*GLOW_OUTER)
#define INSPECT_H           (INSPECT_BOTTOM - VISIBLE_AREA_Y0 - 2*GLOW_OUTER)
#define INSPECT_BOTTOM      (VISIBLE_AREA_Y1 - 32)
#define INSPECT_PAD         8
#define INSPECT_CENTER_X    DISPLAY_CENTER_X
#define INSPECT_CENTER_Y    ((VISIBLE_AREA_Y0 + INSPECT_BOTTOM) / 2)
#define INSPECT_LEFT_W      272
#define INSPECT_BOXART_W    INSPECT_LEFT_W
#define INSPECT_INFO_H       48
#define INSPECT_BOXART_H    (INSPECT_H - INSPECT_HEAD_H - INSPECT_INFO_H - 67)
#define INSPECT_HEAD_H       29
#define INSPECT_SYN_H        24
#define INSPECT_RAM_H        24
#define INSPECT_FIELD_SPLIT 316
#define INSPECT_KEY_LEFT    108
#define INSPECT_KEY_RIGHT   118
/* Rainbow glow layers (px outside dialog edge) */
#define GLOW_OUTER          4
#define GLOW_INNER          2
/* Gradient segments per border side (more = smoother rainbow) */
#define BORDER_SEGS         10
/* Hover: selected cell enlarges and gets a rainbow glow rim */
#define CELL_GLOW_OUTER     3
#define CELL_GLOW_INNER     2
/* Hold R (in move mode) / B (in inspect) this many frames to toggle favorite */
#define UNFAV_HOLD_FRAMES   20
/* First pixel row available for tiles */
#define TILE_AREA_Y0        (GRID_Y0 + G_PADY)
/* Remove-favorite confirmation popup (centered over the inspect dialog) */
#define CONFIRM_W           324
#define CONFIRM_H           80

/* ---------- Per-slot data ---------- */
typedef struct {
    uint32_t art_last_visible;
    uint16_t title_id;
    char game_code[5];
    char destination_code;
    int8_t special;
    bool is_disk : 1;
    bool info_loaded : 1;
    bool grid_view_cached : 1;
    bool art_attempted : 1;
    uint8_t art_status : 3;
    int8_t grid_view_override;
    uint8_t retry_frames; /* retry delay <= 90 */
} grid_entry_t;
_Static_assert(sizeof(grid_entry_t) <= 16 && COVER_DEFER<=7, "keep grid memory bounded");
static grid_entry_t fav_entry_cache[FAVORITES_COUNT];

/* The optional header fallback used to cost 21 bytes in every slot even
   with warm, code-only favorites. Inspect already refreshes the header.
   A serial follows a moved entry and cannot pick up a recycled title. */
#define GRID_TITLE_SLOTS 64u
static uint32_t title_serial;
static char recent_titles[GRID_TITLE_SLOTS][21];
static void grid_set_title(grid_entry_t *e, const char *title) {
    /* Slide the serial window by a multiple of the ring size before the
       16-bit field could wrap. Preserve all 64 live titles across moves. */
    if(title_serial==UINT16_MAX) {
        const unsigned shift=65536u-2*GRID_TITLE_SLOTS;
        for(int i=0;i<FAVORITES_COUNT;i++) {
            unsigned id=fav_entry_cache[i].title_id;
            fav_entry_cache[i].title_id=id>shift?id-shift:0;
        }
        title_serial-=shift;
    }
    ++title_serial;
    e->title_id = title_serial;
    char *dst = recent_titles[title_serial % GRID_TITLE_SLOTS];
    memcpy(dst, title, 20);
    dst[20] = '\0';
}

static const char *grid_title(const grid_entry_t *e) {
    static const char empty[21] = {0};
    if (!e->title_id || title_serial - e->title_id >= GRID_TITLE_SLOTS) return empty;
    return recent_titles[e->title_id % GRID_TITLE_SLOTS];
}

/* The A-Z sort and ROM decompression both run synchronously on the menu
   thread. Neither keeps pointers into the workspace across frames. */
/* Use the spare top bit of the in-memory sort index, not another two
   padded bytes per slot. The two 50 KiB artwork lanes keep their size. */
typedef struct { uint16_t idx:15, empty:1; char key[48]; } gm_sort_ent_t;
_Static_assert(sizeof(gm_sort_ent_t)==50 && FAVORITES_COUNT<=32768,"sort slot");
static union {
    gm_sort_ent_t sort[FAVORITES_COUNT];
    cover_work_t draw;
} grid_work;
_Static_assert(sizeof(grid_work.draw) <= sizeof(grid_work.sort), "unexpected decoder RAM growth");

/* Copying in the browser and preparing a grid tile are synchronous,
   mutually exclusive menu operations. Use only the transient half. The
   focus texture can still be on screen under the browser popup. */
void *view_grid_idle_scratch(void) {
    _Static_assert(sizeof(grid_work.draw.next) >= BROWSER_COPY_CHUNK, "copy scratch");
    _Static_assert(sizeof(grid_work.draw.next) >= 8192 &&
                   __alignof__(grid_work.draw.next.bytes) >= 16, "SC64 build load scratch");
    return grid_work.draw.next.bytes;
}

static cover_work_t *grid_decoder(void) {
    return get_memory_size() < (8 << 20) ? &grid_work.draw : NULL;
}

/* Persistent caches across row changes — indexed by fav_index */

static component_boxart_t *boxart_cache[FAVORITES_COUNT];

/* The active tab's item array: menu->bookkeeping.favorite_items[] on the Favorites tab,
   or a pinned library's item array on a library tab. Every "favorite index" (fav_i,
   fav_indices[...], near_i, gi, fa/fb) below indexes INTO THIS, not necessarily into the
   real favorites list -- see gm_target_fav_index() for the (separate) real-favorites search
   used by the handful of call sites that must stay bound to favorites.ini regardless of tab. */
static bookkeeping_item_t *grid_items     = NULL;
static int                 grid_items_cap = 0;

/* -1 = History, 0 = Favorites, 1..library_count() = a pinned library (see grid_tab_count() above). */
static int  grid_tab = 0;
static struct { int16_t selected,scroll; } lib_pos[LIBRARIES_MAX];
static uint8_t library_mark[LIBRARY_ITEMS_MAX/4];
/* Two bits per item. 0 unknown, 1 absent, 2 present. Never load a ROM or
   query its metadata for this mark. Only resolve a newly visible file once. */
static int favorite_slot(menu_t *menu,path_t *p) {
    for(int k=0;k<FAVORITES_COUNT;k++) {
        bookkeeping_item_t *it=menu->bookkeeping.favorite_items+k;
        if(it->bookkeeping_type!=BOOKKEEPING_TYPE_EMPTY && path_are_match(p,it->primary_path)) return k;
    }
    return -1;
}
static bool library_star(menu_t *menu,int fi) {
    if(!grid_tab || (unsigned)fi>=LIBRARY_ITEMS_MAX || !grid_items) return false;
    int shift=(fi&3)*2;
    uint8_t *v=library_mark+(fi>>2);
    if(!((*v>>shift)&3)) {
        int slot=favorite_slot(menu,grid_items[fi].primary_path);
        if(slot>=0) {
            bookkeeping_item_t *fav=menu->bookkeeping.favorite_items+slot;
            if(fav->save_mark)grid_items[fi].save_mark=fav->save_mark;
            else fav->save_mark=grid_items[fi].save_mark;
        }
        int state=1+(slot>=0);
        *v|=state<<shift;
    }
    return ((*v>>shift)&3)==2;
}

/* The empty + Library tab has no items of its own: park the Favorites cache
   instead of discarding it. Real libraries still have distinct slot indices. */
static bool favorites_cache_parked = false;
static bool favorites_position_valid = false;
static int favorites_saved_sel = 0, favorites_saved_scroll = 0;
static uint32_t favorites_saved_sig = 0;
static bool grid_sig_valid = false;
static uint32_t last_grid_sig = 0;
static uint32_t grid_art_clock = 0;

/* Show progress while a first visit or explicit rescan yields between SD batches. */
static bool lib_scan_working = false;
static int  lib_scan_tab     = -1;

static int16_t fav_indices[FAVORITES_COUNT];
static int  fav_count = 0;

/* ---- Flow layout, recomputed each frame from the favorites order ---- */
static int16_t row_of[FAVORITES_COUNT];        /* flow row of each favorite */
#include "../grid_cells.h"
_Static_assert(DISPLAY_WIDTH<16384,"coordinate budget");
_Static_assert(LAND_W >= PORT_W && LAND_W * 13 / 10 <= 255, "tile width range");
/* Even with large tiles every complete row has at least this many cells. */
#define MIN_FULL_ROW ((DISPLAY_WIDTH - 2*CRT_X_MAX - 2*G_PADX + 5) / (LAND_W * 13 / 10 + 5))
#define MAX_GRID_ROWS ((FAVORITES_COUNT + MIN_FULL_ROW - 1) / MIN_FULL_ROW)
_Static_assert(MIN_FULL_ROW > 0 && LIBRARY_ITEMS_MAX <= FAVORITES_COUNT, "grid bounds");
static int16_t row_h[MAX_GRID_ROWS];     /* height of each flow row */
static int16_t row_first[MAX_GRID_ROWS]; /* first favorite index of each row */
static int  total_rows = 0;

static void gm_invalidate_one_art(int fav_i, bool keep_info);   /* fwd decl (defined later) */

static int  scroll_row = 0;     /* first visible flow row */
static int  sel_fav    = 0;     /* selected favorite (index into fav order) */
static int  prev_sel_fav = -1;  /* drives the selection-grow animation */

static bool library_az;
static az_index_t grid_az;
static char jump_letter;
static int jump_selection, page_slot=-1, page_offset, page_center, page_top;
static uint32_t jump_tick;
static bool    show_inspect  = false;
static bool    show_confirm_remove = false; /* Z: remove-favorite confirmation popup */
static bool    show_confirm_sort   = false; /* Favorites submenu: confirm Sort A-Z */
static bool    show_confirm_clear  = false; /* Favorites submenu: confirm Clear all */
static bool    show_confirm_autosort = false; /* Favorites submenu: confirm enabling Always sort */
static bool    fav_working         = false; /* drives the "Working..." box during a sort */
static int     fav_working_phase   = 0;     /* 0 = show the box this frame, 1 = run */
static bool    reopen_inspect = false;      /* Z→Info page: reopen popup on return to grid */
static int     desc_scroll   = 0; /* first visible description line */

static uint8_t inspect_hue   = 0;    /* rainbow colour rotation */
static uint8_t inspect_pulse = 0;    /* brightness breathing */

static bool         grid_sq             = false;
static bool         grid_large          = false;  /* Tile size: false=Small (default), true=Large */
static bool         grid_caption_favs   = false;  /* common preference, same saved key */
static int          inspect_fav_i_cached = -1;
static bool         inspect_spanish;
static unsigned     inspect_bytes;
static inspect_intro_t inspect_intro = {.slot=-1};
static int          inspect_desc_top, inspect_desc_last;
static rom_custom_t inspect_custom;
static bool         inspect_has_custom  = false;
static game_meta_t  inspect_meta;
static bool         inspect_has_meta    = false;
static int          inspect_platform    = GAME_PLATFORM_N64; /* Aleck64 / iQue warning flag */
static int          inspect_build        = GAME_BUILD_RETAIL; /* Demo / Prototype / Beta flag */
static sprite_t    *inspect_logo        = NULL; /* logo shown when a game has no description */
static int          inspect_logo_fav    = -1;
static bool         splash_active       = false;
static bool         splash_shown        = false; /* true after first display; never shows again this boot */

/* ---- Screensaver: 3D boxes, 3D cartridges, 3D boxes ----
   Alternate directions. Recycle art only as it leaves the screen.
   Engages after the Screensaver Timer idle period
   (ss_idle_timeout_ms) of no input on the plain grid, OR by holding L+R for SS_LR_MS.
   Any input wakes it. The gallery shares its cover budget with the saver.
   Use CPU ticks between samples: neither frame rate nor the shared wall clock
   determines the timeout. Each frame loads at most one integrated image. */
static bool     ss_active       = false;
static ss_timer_t ss_timer;
static int      ss_saved_sel    = -1;  /* cursor saved on entry (restored on wake) */
static int      ss_saved_scroll = 0;
static int      ss_manual_port = -1;  /* ignore only residual L/R until released */
static uint64_t ss_next_load_ms = 0;  /* failed-load backoff */
static uint32_t ss_rng         = 0x4D5A0001u;

/* Idle time before the screensaver auto-engages — user-configurable (Screensaver Timer
   setting), clamped to the allowed 30 s .. 3600 s range. */
static uint32_t ss_idle_timeout_ms(menu_t *menu) {
    int s = menu->settings.screensaver_timeout_sec;
    if (s < 30)   s = 30;
    if (s > 3600) s = 3600;
    return (uint32_t)s * 1000u;
}
/* SS_LR_MS (1500) is shared with the host-tested control state machine. */
#define SS_CELL_W         152
#define SS_CELL_H         160
#define SS_ROWS             3
/* At any phase the last visible column starts before x=640. The extra
   slot enters from either edge as the row rotates. */
#define SS_COLS ((DISPLAY_WIDTH + SS_CELL_W - 1) / SS_CELL_W + 1)
#define SS_MAX_TILES (SS_ROWS * SS_COLS)
#define SS_RETRY_MS       750u
#define SS_INDEX_PATH     "rom:/screensaver.idx"
#define SS_INDEX_LIMIT    8192
/* v1.4.0 was 0.3 pixels per frame at 60 fps. Keep the same pace
   when a redraw takes two fields. Never jump several cells after a stall. */
#define SS_PX_PER_MS      0.018f
static uint32_t ss_last_ms;
#define SS_BOX             '2'  /* SS01 type bytes, independent of file_image_type_t */
#define SS_CART            '4'
_Static_assert(SS_MAX_TILES <= COVER_SLOT_COUNT, "marquee must fit the shared budget");

typedef struct { char code[4]; char type; } ss_art_entry_t;
_Static_assert(sizeof(ss_art_entry_t) == 5, "Screensaver index record must be 5 bytes");
static ss_art_entry_t *ss_index = NULL;
static int ss_index_count = 0, ss_box_count = 0;

/* Only the pool owns storage. Multiple cells can display one pool entry.
   In particular the two outer rows can always share the last remaining
   box without borrowing a cart or freeing the same pixels twice. */
typedef struct {
    cover_scratch_t *storage;
    const ss_art_entry_t *art;
    surface_t image;
    char kind;
} ss_picture_t;
static ss_picture_t ss_pool[SS_MAX_TILES];
static int ss_pool_count;
static ss_picture_t *ss_cells[SS_ROWS][SS_COLS];
static float ss_off[SS_ROWS];
static bool ss_index_unavailable = false;


static bool surprise,temp_order;
static bool    move_mode     = false;
static int     move_origin, move_scroll;   /* position and viewport at pickup */

static uint8_t move_tick     = 0;
static int     move_r_held   = 0;    /* R-hold frames while in move mode (unfavorite) */

static float   sel_enter_t   = 1.0f; /* 0→1: newly-selected cell growing */

/* ====================================================================
   Grid universal "More" menu — overlaid directly on the grid/inspect
   without navigating to browser.c at all.
   ==================================================================== */

/* State */
static bool    grid_more_active      = false;  /* More menu is open */
static bool    grid_more_from_inspect= false;  /* opened via Z in inspect view */
static path_t *grid_more_target      = NULL;   /* path of the ROM this menu targets */

static bool    show_metadata         = false;  /* "Game Metadata" art-register panel open */

static hub_t grid_hub;
static int requested_grid_action;
static int requested_tab=TAB_KEEP;

/* Return-from-Game-settings: reopen the More menu instead of dumping to the grid. */
static bool    gm_reopen_pending     = false;
static path_t *gm_reopen_path        = NULL;

/* History popup — forward-declared; built by gm_rebuild_history() */
#define GM_HIST_MAX 20
static char                 gm_hist_lbuf[GM_HIST_MAX][64];

/* History modal (Files-style popup): names in gm_hist_lbuf, bookkeeping indices in
   hist_idx, count in hist_n. */
static bool history_from_sd;
static bool show_history  = false;
static int  hist_sel      = 0;
static int  hist_scroll   = 0;
static int  hist_idx[GM_HIST_MAX];
static int  hist_n        = 0;
static int  hist_b_hold   = 0;
static bool gm_fav_dirty  = false;  /* a History fav/unfav changed bookkeeping; the grid re-flow is
                                       deferred until the overlays close (no live churn behind them) */
#define GM_HIST_VIS 12

static bool ss_activate(menu_t *menu, int manual_port);

/* ------------------------------------------------------------------ */
/* Release market label for the ROM's destination code. */
static const char *region_label(char dest) {
    switch (dest) {
        case 'J': return "NTSC-J";                          /* Japan */
        case 'E': return "NTSC";                            /* USA */
        case 'P': case 'A': case 'U':                       /* Europe, Australia */
        case 'D': case 'F': case 'I': case 'S':             /* DE, FR, IT, ES */
        case 'X': case 'Y':
            return "PAL";
        default:  return UI("Unknown", "Desconocido");
    }
}

/* hue 0-255, brightness 0-255 */
static color_t rainbow_color(uint8_t hue, uint8_t brightness) {
    uint8_t sector = hue / 43;
    uint8_t frac   = (uint8_t)((hue % 43) * 6);
    uint8_t inv    = 255 - frac;
    uint8_t r, g, b;
    switch (sector) {
        case 0:  r=255; g=frac; b=0;    break;
        case 1:  r=inv; g=255;  b=0;    break;
        case 2:  r=0;   g=255;  b=frac; break;
        case 3:  r=0;   g=inv;  b=255;  break;
        case 4:  r=frac;g=0;    b=255;  break;
        default: r=255; g=0;    b=inv;  break;
    }
    r = (uint8_t)((uint16_t)r * brightness / 255);
    g = (uint8_t)((uint16_t)g * brightness / 255);
    b = (uint8_t)((uint16_t)b * brightness / 255);
    return RGBA32(r, g, b, 255);
}

/* Clean a raw ROM-header title for display on a no-art tile: keep only printable
   ASCII, drop the rdpq '^' style-escape, and trim trailing spaces. Removes the
   high/control-byte garbage some headers carry (e.g. "40 Winks <junk>") so the
   fallback name reads cleanly. (Note: headers that are junky in pure ASCII, like
   some JP titles, can only be fixed by a DB entry -- this just kills the worst.) */
static void sanitize_display_name(char *s) {
    int w = 0;
    for (int r = 0; s[r]; r++) {
        unsigned char c = (unsigned char)s[r];
        /* Drop BOTH rdpq_text inline-escape introducers: '^' (style) and '$' (font). A name
           with either followed by non-hex (e.g. "...$,4") makes rdpq_paragraph assert
           "invalid font/style id". */
        if (c >= 0x20 && c <= 0x7E && c != '^' && c != '$') s[w++] = (char)c;
    }
    while (w > 0 && s[w - 1] == ' ') w--;
    s[w] = '\0';
}

/* Draw one layer of the glow border as a continuous clockwise rainbow gradient. */
static void draw_glow_layer(int x0, int y0, int x1, int y1,
                             int pad, uint8_t base_hue, uint8_t brightness) {
    int lx0 = x0 - pad, ly0 = y0 - pad;
    int lx1 = x1 + pad, ly1 = y1 + pad;
    int W = lx1 - lx0;
    int H = y1  - y0;
    int N = BORDER_SEGS;

    for (int i = 0; i < N; i++) {
        int sx0 = lx0 + W * i / N;
        int sx1 = lx0 + W * (i + 1) / N;
        ui_components_box_draw(sx0, ly0, sx1, y0,
            rainbow_color((uint8_t)(base_hue + 64 * i / N), brightness));
    }
    for (int i = 0; i < N; i++) {
        int sy0 = y0 + H * i / N;
        int sy1 = y0 + H * (i + 1) / N;
        ui_components_box_draw(x1, sy0, lx1, sy1,
            rainbow_color((uint8_t)(base_hue + 64 + 64 * i / N), brightness));
    }
    for (int i = 0; i < N; i++) {
        int sx0 = lx1 - W * (i + 1) / N;
        int sx1 = lx1 - W * i / N;
        ui_components_box_draw(sx0, y1, sx1, ly1,
            rainbow_color((uint8_t)(base_hue + 128 + 64 * i / N), brightness));
    }
    for (int i = 0; i < N; i++) {
        int sy0 = y1 - H * (i + 1) / N;
        int sy1 = y1 - H * i / N;
        ui_components_box_draw(lx0, sy0, x0, sy1,
            rainbow_color((uint8_t)(base_hue + 192 + 64 * i / N), brightness));
    }
}

/* ------------------------------------------------------------------ */
/* True when the current grid image view is a *box* type — only box art is
   portrait (and only for JP). Cart / 3D-cart / logo art is landscape for every
   region, so those views must not force JP tiles vertical. Updated whenever the
   grid view changes (init + the cycle action). */
static bool gv_is_box = true;
static bool is_box_view(grid_image_view_t v) {
    return v == GRID_IMAGE_BOX_FRONT || v == GRID_IMAGE_BOX_3D;
}

/* Japanese *box* covers are vertical; everything else is landscape. Region is the
   4th game-code char (ROM destination byte), read straight from the header. */
static bool fav_is_portrait(int gi) {
    return gv_is_box && fav_entry_cache[fav_indices[gi]].destination_code == MARKET_JAPANESE;
}

/* Keep the same density in Favorites and pinned folders. The selected
   filename is always available below the grid, even with labels off. */
static bool grid_captions_on(void) {
    return grid_caption_favs;
}

/* Measured box heights, indexed by line count. 0 = not measured yet.
   Reset in init() -- Settings can swap the font live. */
static int caption_h_cached[TEXT_LINES_MAX + 1] = { 0 };

/* Height of an N-line filename caption strip, measured from whatever font is loaded.
   This CANNOT be a hardcoded constant: rdpq DISCARDS a text line outright when the box is
   shorter than the font's line height (rdpq_paragraph.c: `ascent - descent >= height`
   -> skip_current_line), so an undersized strip renders NOTHING rather than clipping --
   which is exactly how the original 14px constant failed silently, the bundled 12px font
   needing 15. Measuring keeps a legacy or SD custom.font64 from resurrecting the bug.

   Ask the layout engine directly -- lay N lines out at each height and take the first that
   actually emits every glyph -- rather than deriving it from the reported bbox: a laid-out
   line's bbox is (ascent - descent + line_gap + 1), and mkfont gives BOTH bundled fonts a
   line_gap of -1, so the bbox reads one pixel UNDER the height the skip test demands.
   Probe with the wrap mode we actually render with, and with explicit newlines: rdpq
   re-evaluates the skip test per line, so a too-short box drops the LAST lines, not all. */
static int caption_box_h(int lines) {
    if (lines < 1) lines = 1;
    if (lines > TEXT_LINES_MAX) lines = TEXT_LINES_MAX;
    if (caption_h_cached[lines]) return caption_h_cached[lines];

    /* "Ag" per line, newline-separated. Newlines aren't glyphs, so a fully laid-out
       probe reports exactly 2 chars per line; anything less means a line was skipped. */
    char probe[TEXT_LINES_MAX * 3];
    int  plen = 0;
    for (int i = 0; i < lines; i++) {
        if (i) probe[plen++] = '\n';
        probe[plen++] = 'A';
        probe[plen++] = 'g';
    }
    probe[plen] = '\0';

    for (int h = 8; h <= 64 * TEXT_LINES_MAX; h++) {
        int nbytes = plen;
        rdpq_paragraph_t *p = rdpq_paragraph_build(
            &(rdpq_textparms_t){ .width = 64, .height = h, .wrap = WRAP_WORD },
            FNT_DEFAULT, probe, &nbytes);
        bool fits = p && p->nchars >= 2 * lines;
        if (p) rdpq_paragraph_free(p);
        if (fits) { caption_h_cached[lines] = h + CAPTION_PAD; return caption_h_cached[lines]; }
    }

    /* Unreachable in practice; keep the strip usable. */
    caption_h_cached[lines] = 15 * lines + CAPTION_PAD;
    return caption_h_cached[lines];
}

/* How many lines of the loaded font actually survive a box `h` px tall. Anything laid out
   past this is INVISIBLE, not clipped -- rdpq drops the overflowing lines outright. */
static int text_lines_that_fit(int h) {
    for (int n = TEXT_LINES_MAX; n > 1; n--) {
        if (caption_box_h(n) - CAPTION_PAD <= h) return n;
    }
    return 1;
}

/* Rows of `tile_h`-tall tiles that fit the tile area, mirroring visible_last_row(). */
static int grid_rows_that_fit(int tile_h) {
    int avail = (GRID_Y1 - G_PADY) - TILE_AREA_Y0;
    int n = (avail + G_GAP) / (tile_h + G_GAP);
    return n > 0 ? n : 1;
}

/* Small squares use one line to keep all 15 slots. Large squares can use
   a second line only if the active font still leaves the same number of rows. */
static int caption_lines(void) {
    if (!grid_sq || !grid_large) return 1;
    int base = grid_large ? (LAND_W * 13 / 10) : LAND_W;
    return (grid_rows_that_fit(base + caption_box_h(2))
            >= grid_rows_that_fit(base + caption_box_h(1))) ? 2 : 1;
}

/* Strip height for the active tile shape. */
static int caption_strip_h(void) { return caption_box_h(caption_lines()); }

/* Fit three small rows (including Japanese boxes) within the safe frame.
   No scale change at all when labels are off. Keep the extra title line
   inside the available space; use exactly the same geometry for stamps. */
static int grid_cell_h(int art, int cap) {
    /* Both bundled fonts fit within 145 + 2 x 22 + 2 pixels.
       Bound a future external face before storing the byte-sized cell. */
    int h=art+cap;
    if(h>255)h=255;
    if (!grid_large) {
        int limit=(GRID_Y1-G_PADY-TILE_AREA_Y0-2*G_GAP)/3;
        if (h>limit) h=limit;
    }
    return h;
}

/* Only large boxes change column count by region. Small boxes share a
   column width and bound the height including titles. The blitter preserves
   the source aspect ratio, even for a regional fallback. */
static bool flow_dirty=true,art_idle;
static uint32_t flow_passes,art_passes,slept;
static uint32_t frame_last,frame_slow,frame_total,frame_samples,min_free;
static bool sample_heap;
static void measure_frame(bool active) {
    if(!active) { frame_last=0; return; }
    uint32_t now=get_ticks_ms();
    if(frame_last && frame_samples<1000000) {
        uint32_t dt=now-frame_last;
        if(dt>frame_slow) frame_slow=dt;
        frame_total+=dt; frame_samples++;
        if(sample_heap && !(frame_samples&63)) {
            heap_stats_t hs; sys_get_heap_stats(&hs);
            uint32_t free_bytes=hs.total-hs.used;
            if(!min_free || free_bytes<min_free) min_free=free_bytes;
        }
    }
    frame_last=now;
}
static void compute_flow(void) {
    int left  = GRID_X0 + G_PADX;
    int right = GRID_X1 - G_PADX;
    int avail = right - left;
    int x = left, row = 0, rh = 0;
    /* Measure titles once before assigning cells. */
    int cap = grid_captions_on() ? caption_strip_h() : 0;

    for (int port=0;port<2;port++) {
        int w = grid_large && !grid_sq && port ? PORT_W : LAND_W;
        int h = grid_sq ? LAND_W : (port ? PORT_H : LAND_H);
        if (grid_large) { w = w * 13 / 10; h = h * 13 / 10; }
        grid_sizes[port]=(grid_size_t){w,grid_cell_h(h,cap)};
    }
    /* Pass 1: assign tiles to rows, left-aligned */
    for (int gi = 0; gi < fav_count; gi++) {
        bool port = fav_is_portrait(gi);
        int w=grid_sizes[port].w, h=grid_sizes[port].h;
        if (x > left && (grid_large ? x+w>right : gi%5==0)) { row++; x = left; rh = 0; }
        if (x == left) row_first[row] = gi;
        row_of[gi]=row; grid_pos[gi]=(grid_cell_t){x,port};
        x += grid_large ? w+G_GAP : w+(avail-5*LAND_W)/4;
        if (h > rh) rh = h;
        row_h[row] = grid_large ? rh : (GRID_Y1-G_PADY-TILE_AREA_Y0-2*G_GAP)/3;
    }
    total_rows = (fav_count > 0) ? row + 1 : 0;

    /* Pass 2: center each row — partial rows (JP-only, mixed, last row) get
       equal left/right margins instead of being left-aligned. */
    for (int r = 0; r < total_rows; r++) {
        int last = row_first[r];
        for (int gi = row_first[r]; gi < fav_count && row_of[gi] == r; gi++) last = gi;
        int row_used = grid_pos[last].x + cell_w(last) - left;
        int offset   = (avail - row_used) / 2;
        if (offset > 0) {
            for (int gi = row_first[r]; gi < fav_count && row_of[gi] == r; gi++) {
                grid_pos[gi].x += offset;
            }
        }
    }
}

/* The same geometry runs through input, drawing and prefetch. Invalidate
   on a new array/order, a resolved orientation or a change to the frame. */
static void current_flow(void) {
    static int l,r,t,b,cap;
    int c=grid_captions_on()?caption_strip_h():0;
    if(!flow_dirty && l==GRID_X0 && r==GRID_X1 && t==TILE_AREA_Y0 && b==GRID_Y1 && c==cap) return;
    l=GRID_X0; r=GRID_X1; t=TILE_AREA_Y0; b=GRID_Y1; cap=c;
    flow_dirty=false; art_idle=false;
    flow_passes++;
    compute_flow();
}
/* Gallery dimensions depend only on tile geometry, on either RAM size. */

static int visible_last_row(void) {
    int top    = TILE_AREA_Y0;
    int bottom = GRID_Y1 - G_PADY;
    int y = top, r = scroll_row;
    if (r >= total_rows) return total_rows - 1;
    while (r < total_rows) {
        if (y + row_h[r] > bottom) break;
        y += row_h[r] + G_GAP;
        r++;
    }
    if (r == scroll_row) return scroll_row;   /* always show at least the top row */
    return r - 1;
}

/* Tile in target_row whose horizontal centre is nearest center_x. */
static int nearest_in_row(int target_row, int center_x) {
    if (target_row < 0 || target_row >= total_rows) return -1;
    int best = -1, bestd = 1 << 30;
    for (int gi = row_first[target_row]; gi < fav_count && row_of[gi] == target_row; gi++) {
        int c = grid_pos[gi].x + cell_w(gi) / 2;
        int d = c > center_x ? c - center_x : center_x - c;
        if (d < bestd) { bestd = d; best = gi; }
    }
    return best;
}

static void ensure_visible(void) {
    if (fav_count == 0) { scroll_row = 0; return; }
    if (sel_fav < 0) sel_fav = 0;
    if (sel_fav > fav_count - 1) sel_fav = fav_count - 1;
    int sr = row_of[sel_fav];
    if (sr < scroll_row) scroll_row = sr;
    else while (visible_last_row() < sr && scroll_row < total_rows - 1) scroll_row++;
    if (scroll_row > total_rows - 1) scroll_row = total_rows - 1;
    if (scroll_row < 0) scroll_row = 0;
}

/* ------------------------------------------------------------------ */
static void rebuild_fav_list(menu_t *menu) {
    (void)menu;
    fav_count = 0;
    for (int i = 0; i < grid_items_cap; i++) {
        /* Include ROM *and* DISK favorites (64DD .ndd standalone discs and Link-disc combined
           pairs are type DISK) -- only skip empty slots. The grid pipeline handles disks
           (load_rom_info_into DISK branch, JP orientation, launch routing). */
        if (grid_items[i].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY) {
            fav_indices[fav_count++] = i;
        }
    }
}

static bool fav_meta_dirty = false;   /* favorites.ini has newly cached game_code(s) to persist */

/* Apply a per-game "Presents As" region override to the tile's effective region
   (drives orientation + box-art region). AUTO keeps the ROM's own region. */
/* Metadata lookup honoring the "Use custom files" setting: DB-only (instant) when
   off, full per-game-override probe when on. */
/* Fill metadata from a filename-keyed special edition (game_special.h). */
static bool gm_special_fill(int special, game_meta_t *out) {
    if (special < 0) return false;
    const game_special_t *s = game_special_get(special);
    if (!s) return false;
    memset(out, 0, sizeof(*out));
    out->title       = s->title;
    out->developer   = s->developer;
    out->release_jp  = s->release_jp;
    out->release_us  = s->release_us;
    out->release_eu  = s->release_eu;
    out->description = UI(s->description,s->description_es);
    out->genre = UI(s->genre_en,s->genre_es);
    return true;
}

static bool gm_meta_lookup(menu_t *menu, const char *game_code, int special, game_meta_t *out) {
    if (gm_special_fill(special, out)) return true;   /* special edition beats the code-keyed DB */
    return menu->settings.use_custom_files
        ? game_metadata_get(menu->storage_prefix, game_code, out)
        : game_metadata_db_lookup(game_code, out);
}

static void apply_presents_as(grid_entry_t *e, int presents_as) {
    switch (presents_as) {
        case ROM_PRESENTS_AS_NTSC_J: e->destination_code = (char)MARKET_JAPANESE;       break;
        case ROM_PRESENTS_AS_NTSC:   e->destination_code = (char)MARKET_NORTH_AMERICA;  break;
        case ROM_PRESENTS_AS_PAL:    e->destination_code = (char)MARKET_EUROPEAN_BASIC; break;
        default: break;
    }
}

/* Effective region override for a tile: an explicit per-game choice always wins; otherwise
   the global "Game art" default (Grid settings) applies. Disks are 64DD (Japan-only) art, so
   the global default never repaints them to a US/PAL region. AUTO everywhere -> ROM's region. */
static int effective_presents_as(menu_t *menu, int per_game, bool is_disk) {
    if (per_game) return per_game;
    if (is_disk)  return ROM_PRESENTS_AS_AUTO;
    return menu->settings.image_region_default;
}

/* 64DD ROM conversions all carry the generic header game-code "NDDJ" (the conversion
   format stamps a placeholder, not each disk's real ID), so they can't be told apart by
   code. When we see NDDJ, recover the real 64DD code by matching keywords in the (user's
   descriptive) filename. Returns true if `code` was remapped. Codes match the baked art
   dirs so both metadata (3-char base) and art resolve. */
/* Keyword-match a descriptive 64DD filename to a known DB code, IGNORING any header/disk
   id. Used for (a) ROM conversions whose header is the generic NDDJ and (b) real .ndd disks
   whose system-area id isn't one of our DB codes (the DB was built from the conversion
   codes, so most disk ids miss it). Returns true + fills code[5] on a keyword hit. */
#define GM_ISAL(c)  (((c) >= 'A' && (c) <= 'Z') || ((c) >= 'a' && (c) <= 'z'))
#define GM_ISALN(c) (GM_ISAL(c) || ((c) >= '0' && (c) <= '9'))

static bool match_64dd_filename(path_t *p, char code[5]) {
    if (!p || !path_has_value(p)) return false;
    const char *fn = path_last_get(p);
    if (!fn) return false;

    /* (a) An explicit 4-char NUS/NUD product code after a "NUD-"/"NUS-" tag is the most
       reliable signal and carries the REAL region byte (the keyword table below can't):
       e.g. "NUD-DPGJ-JPN.ndd" -> DPGJ, "NUD-DRDJ01-JPN" -> DRDJ. We never assume it's
       present -- descriptive dumps fall through to the keyword table. (Only the unambiguous
       NUD-/NUS- tag is trusted; a bare "(XXXX)" would false-match "(Demo)" etc.) */
    for (const char *s = fn; *s; s++) {
        char a = s[0], b = (a ? s[1] : 0), d = (b ? s[2] : 0);
        bool tag = ((s == fn || !GM_ISALN((unsigned char)s[-1])) &&
                    (a == 'N' || a == 'n') && (b == 'U' || b == 'u') &&
                    (d == 'D' || d == 'd' || d == 'S' || d == 's') && s[3] == '-');
        if (!tag) continue;
        const char *c = s + 4;                          /* code right after "NUD-"/"NUS-" */
        if (GM_ISAL((unsigned char)c[0]) && GM_ISALN((unsigned char)c[1]) &&
            GM_ISALN((unsigned char)c[2]) && GM_ISAL((unsigned char)c[3])) {
            for (int i = 0; i < 4; i++)
                code[i] = (c[i] >= 'a' && c[i] <= 'z') ? (char)(c[i] - 32) : c[i];
            code[4] = '\0';
            return true;
        }
    }

    /* (b) Keyword table for descriptive filenames. Codes are the JP releases (64DD is
       Japan-only); the 3-char base drives the DB + art (try_dfs_sprite region-fallback
       finds E-region baked art), the region byte [3]='J' gives correct orientation. */
    char low[160]; int n = 0;
    for (const char *s = fn; *s && n < (int)sizeof(low) - 1; s++)
        low[n++] = (*s >= 'A' && *s <= 'Z') ? (char)(*s + 32) : *s;
    low[n] = '\0';
    static const struct { const char *kw; const char *code; } m[] = {
        { "tinkling",      "DKKJ" }, { "liberation", "DKKJ" }, { "kaihou", "DKKJ" },
        { "doshin",        "DKDJ" },
        { "paint",         "DMPJ" }, { "polygon", "DMGJ" }, { "talent", "DMTJ" },
        { "communication", "DMBJ" },
        { "expansion kit", "EFZJ" },
        { "japan pro golf","DPGJ" }, { "pro golf", "DPGJ" },
        { "dezaemon",      "DEZA" }, { "randnet", "DRDJ" },
        { "simcity",       "DSCJ" }, { "sim city", "DSCJ" },
    };
    for (int i = 0; i < (int)(sizeof(m) / sizeof(m[0])); i++) {
        if (strstr(low, m[i].kw)) { memcpy(code, m[i].code, 4); code[4] = '\0'; return true; }
    }
    return false;
}

/* A 64DD ROM conversion carries the generic header code "NDDJ"; recover its real code from
   the (descriptive) filename. (Disks go through match_64dd_filename directly, gated on a DB
   miss -- see load_rom_info_into / gm_fav_sort_key.) */
static bool remap_64dd_code(path_t *p, char code[5]) {
    if (!code || memcmp(code, "NDDJ", 4) != 0) return false;
    return match_64dd_filename(p, code);
}

/* Universal last-resort name: derive a readable title from the FILENAME (basename, drop the
   extension and any " (region)"/" [tag]" suffix). No assumptions about specific games -- it
   just shows whatever the user named the file, so an unidentified ROM is never "Unknown". */
static void fav_name_from_filename(path_t *p, char *out, size_t outsz) {
    out[0] = '\0';
    if (!p || !path_has_value(p)) return;
    const char *fn = path_last_get(p);
    if (!fn) return;
    char buf[96];
    strncpy(buf, fn, sizeof(buf) - 1); buf[sizeof(buf) - 1] = '\0';
    char *dot = strrchr(buf, '.');     if (dot) *dot = '\0';   /* drop extension */
    char *par = strstr(buf, " (");     if (par) *par = '\0';   /* drop " (region/version)" */
    char *brk = strstr(buf, " [");     if (brk) *brk = '\0';
    int len = (int)strlen(buf);
    while (len > 0 && buf[len - 1] == ' ') buf[--len] = '\0';
    strncpy(out, buf, outsz - 1); out[outsz - 1] = '\0';
}

/* Keep the literal filename for file operations and unrecognized titles. */
static void grid_file_label(int fav_i, char *out, size_t outsz) {
    out[0] = '\0';
    if (fav_i < 0 || fav_i >= grid_items_cap) return;
    path_t *p = grid_items[fav_i].primary_path;
    if (!p || !path_has_value(p)) return;
    const char *fn = path_last_get(p);
    if (!fn) return;
    hub_literal(out,(int)outsz,fn);
    char *dot = strrchr(out, '.');
    if (dot) *dot = '\0';
}

/* Only the built-in title index is queried. No per-game storage or description
   lookup is allowed in the gallery, including when captions are enabled. */
static void grid_display_title(int fi,char *out,int size) {
    const grid_entry_t *entry=&fav_entry_cache[fi];
    const bookkeeping_item_t *it=&grid_items[fi];
    const char *code=entry->info_loaded?entry->game_code:it->game_code;
    int special=entry->info_loaded?entry->special:
        it->primary_path?game_special_match(path_last_get(it->primary_path)):-1;
    const game_special_t *sp=game_special_get(special);
    game_meta_t meta;
    if(sp && sp->title) {
        hub_literal(out,size,sp->title);
    } else if(game_metadata_db_lookup(code,&meta) && meta.title && *meta.title) {
        hub_literal(out,size,meta.title);
    } else {
        grid_file_label(fi,out,size);
        /* Keep edition/revision tags on unknown games. Remove only a region
           already shown in the dedicated field. */
        const char *r=shelf_region(code[0]?code[3]:0);
        const char *tag=!strcmp(r,"USA")?" (USA)":!strcmp(r,"JAP")?" (Japan)":
                        !strcmp(r,"EUR")?" (Europe)":NULL;
        char *p=tag?strstr(out,tag):NULL;
        if(p && p!=out) memmove(p,p+strlen(tag),strlen(p+strlen(tag))+1);
    }
}

static void badge_capture(bookkeeping_item_t *it,uint64_t id);
static bool badge_saved(unsigned mark);

static void load_rom_info_into(grid_entry_t *e, int fav_i, menu_t *menu) {
    flow_dirty=true;
    bookkeeping_item_t *bk = &grid_items[fav_i];
    e->grid_view_cached = false;
    e->title_id = 0;
    e->game_code[0] = '\0';
    e->art_status = COVER_OK;
    e->retry_frames = 0;
    e->is_disk = (bk->bookkeeping_type == BOOKKEEPING_TYPE_DISK);
    e->special = -1;
    path_t *p = bk->primary_path;
    if (!p || !path_has_value(p)) return;

    /* Filename-keyed special-edition match (e.g. OoT Master Quest under the OoT code).
       Computed once here while the path is in hand; cached as a 1-byte index so the
       metadata sites don't need the (large) filename. */
    e->special = (int8_t)game_special_match(path_last_get(p));

    /* Reject a cached NON-ALNUM code (an old build may have stored a disk's garbage system
       id). Clearing it forces re-resolution below (DISK branch / header read) so the fast
       path can't keep serving junk like "- ,4". */
    if (bk->game_code[0]) {
        /* A truncated cached ID must take the same header-recovery path. */
        for (int k = 0; k < 4; k++) {
            char c = bk->game_code[k];
            if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) {
                bk->game_code[0] = '\0';
                if (grid_tab == 0) fav_meta_dirty = true;
                break;
            }
        }
    }

    /* Fast path: the ROM code is cached in favorites.ini, so we read NO ROM header.
       Region (orientation + art) comes from the code, the display name from the DB
       (fetched only for no-art tiles), and full text metadata loads on inspect.
       This is what makes a large grid boot near-instant. */
    if (bk->game_code[0]) {
        memcpy(e->game_code, bk->game_code, 4); e->game_code[4] = '\0';
        if (remap_64dd_code(p, e->game_code)) {       /* fix a cached generic NDDJ */
            grid_az.ready=false;
            memcpy(bk->game_code, e->game_code, 5);   /* persist the real code */
            if (grid_tab == 0) fav_meta_dirty = true;
        }
        /* Disks are 64DD = Japan-only -> always JP orientation; ROMs use their region byte. */
        e->destination_code = (bk->bookkeeping_type == BOOKKEEPING_TYPE_DISK)
                              ? (char)MARKET_JAPANESE : e->game_code[3];
        apply_presents_as(e, effective_presents_as(menu, bk->presents_as, e->is_disk));
        e->info_loaded = true;
        return;
    }

    /* A newly resolved title may supersede a filename initial. Rebuild
       lazily on the next jump, never during the art pass itself. */
    if(temp_order || !bk->sort_initial) grid_az.ready=false;

    /* 64DD disk favorites: the code + region come from the disk's system area (id[4]),
       NOT a cartridge header. rom_info_load_quick fails on a .ndd, which is why these
       tiles showed the generic "64DD" art and "Unknown" metadata. Read the disk id and
       cache it like a ROM code (the DB lookup keys on the 3-char base, region from id[3]). */
    if (bk->bookkeeping_type == BOOKKEEPING_TYPE_DISK) {
        /* Identify the disk. The FILENAME is the most reliable source -- an explicit
           NUD-XXXX product code (real region byte) or a keyword -- so try it first; only
           if the name yields nothing do we fall back to the disk's internal system-area id
           (which often isn't a DB code). Name/art resolve downstream from the 3-char base,
           or from the filename if nothing matches (never a blank "Unknown"). */
        e->game_code[0] = '\0';
        if (!match_64dd_filename(p, e->game_code)) {
            disk_info_t di;
            if (disk_info_load(p, &di) != DISK_OK) return;
            memcpy(e->game_code, di.id, 4); e->game_code[4] = '\0';
            /* Some .ndd dumps carry a non-code system id (garbage bytes). A non-alnum code
               yields no DB hit + bogus art; clear it so the tile falls back to the filename
               name and skips art rather than showing "(.480FL(4<"-style junk. */
            for (int k = 0; k < 4; k++) {
                char c = e->game_code[k];
                if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) {
                    e->game_code[0] = '\0'; break;
                }
            }
        }
        e->destination_code = (char)MARKET_JAPANESE;   /* 64DD is Japan-only -> JP orientation,
                                                          regardless of the code's region byte
                                                          (art still uses game_code, e.g. DEZA). */
        apply_presents_as(e, effective_presents_as(menu, bk->presents_as, true));
        e->info_loaded = true;
        memcpy(bk->game_code, e->game_code, 5);   /* cache the resolved code for next boot */
        if (grid_tab == 0) fav_meta_dirty = true;
        return;
    }

    /* Slow path (first time we see this favorite): read the header once, then cache
       the code back to favorites.ini so future boots take the fast path. */
    rom_info_t info;
    if (rom_info_load_quick(p, &info) != ROM_OK) return;
    badge_capture(bk,(uint64_t)info.check_code);
    memcpy(e->game_code, info.game_code, 4); e->game_code[4] = '\0';
    grid_set_title(e, (const char *)info.title);
    e->destination_code = info.destination_code;
    if (remap_64dd_code(p, e->game_code)) {       /* 64DD conversion (NDDJ) -> real code */
        e->destination_code = e->game_code[3];
        e->title_id = 0;                       /* generic header title, use the DB name */
    }
    apply_presents_as(e, effective_presents_as(menu, bk->presents_as, false));
    rom_info_free_meta(&info);
    e->info_loaded = true;

    memcpy(bk->game_code, e->game_code, 5);   /* cache for next boot */
    if (grid_tab == 0) fav_meta_dirty = true;
}

/* Keep the 8 MiB and PNG preflight. Built-in grid sprites on 4 MiB
   always have a native-size decode lane, including under fragmentation. */
static bool art_can_fit(void) {
    void *volatile p = memalign(32, 128 * 1024);
    if (!p) return false;
    free(p);
    return true;
}

static void gm_load_boxart(menu_t *menu, int gi, cover_reuse_t *reuse, bool optional) {
    int fav_i = fav_indices[gi];
    /* Cache both positive and negative per-game INI lookups. Evicting a texture
       must not re-open the same SD file. Explicit edits invalidate this field. */
    grid_entry_t *entry = &fav_entry_cache[fav_i];
    if (!entry->grid_view_cached) {
        int override = rom_config_get_image_view(grid_items[fav_i].primary_path, 0);
        sound_checkpoint();
        entry->grid_view_override =
            (grid_image_valid(override)) ? (int8_t)override : -1;
        entry->grid_view_cached = true;
    }
    int gv_ovr = entry->grid_view_override;
    int gv = (grid_image_valid(gv_ovr)) ? gv_ovr : menu->settings.image_view_grid;
    file_image_type_t img_type = ui_components_boxart_view_to_type(gv);
    /* The presents_as region override only affects box front art; cart, 3D and
       logo art aren't region-specific, so use the base region for them. */
    char eff_gc[5];
    memcpy(eff_gc, fav_entry_cache[fav_i].game_code, 4);
    if (gv == GRID_IMAGE_BOX_FRONT) {
        eff_gc[3] = fav_entry_cache[fav_i].destination_code;
    }
    eff_gc[4] = '\0';
    cover_work_t *work = grid_decoder();
    cover_request_t request = {
        .scratch = !work ? NULL : gi == sel_fav ? &work->focus : &work->next,
        .selected = work && gi == sel_fav,
        .cell_w = cell_w(gi),
        .cell_h = cell_h(gi) - (grid_captions_on() ? caption_strip_h() : 0),
        .reuse = reuse,
        .prefetch = optional,
        .allow_png = !optional && (!work || art_can_fit())
    };
    component_boxart_t *b = ui_components_boxart_init_grid(
        menu->storage_prefix, eff_gc, grid_title(entry),
        path_get(grid_items[fav_i].primary_path),
        img_type, menu->settings.use_custom_files, &request);
    boxart_cache[fav_i] = b;
    entry->art_status = request.result;
    /* Retry I/O after a pause. A denied allocation waits for a new
       viewport or a real eviction, never a periodic decompression loop. */
    bool retry = request.result == COVER_READ;
    entry->retry_frames = retry ? 90 : 0;
    fav_entry_cache[fav_i].art_attempted = !retry;
}

/* New selection and visible gaps always win. Finish both immediate
   neighbours before the next pair, starting in the current direction.
   Only rank the live viewport, so a change of direction cancels old work. */
enum { ART_FOCUS, ART_VISIBLE, ART_AHEAD, ART_BEHIND,
       ART_FAR = ART_AHEAD + 2 * COVER_NATIVE_DEPTH };
_Static_assert(COVER_NATIVE_DEPTH >= COVER_COMPACT_DEPTH, "art priority range");
static struct {
    bool valid, blocked, reclaim, recheck;
    unsigned moving;
    int first, last, row, rows, direction;
} art_window;

static void gm_track_window(int first, int last) {
    if(!art_window.valid) { art_idle=false; art_window.moving=0; }
    else if(art_window.moving) --art_window.moving;
    int row = row_of[sel_fav];
    if (!art_window.valid || art_window.first != first || art_window.last != last ||
        art_window.rows != total_rows) art_window.recheck = true;
    if (!art_window.valid || art_window.rows != total_rows) {
        art_window.direction = 1;
    } else {
        int prev = art_window.row;
        if (row == prev && first == art_window.first && last == art_window.last) return;
        if (row != prev) {
            /* On repeated row changes or a multi-row jump, wait two frames
               before committing a header read or decoding a new texture. */
            int shift=row-prev;
            art_window.moving=(art_window.moving || shift>1 || shift< -1)?9:7;
            if (prev == 0 && row == total_rows-1) art_window.direction = -1;
            else if (row == 0 && prev == total_rows-1) art_window.direction = 1;
            else art_window.direction = row > prev ? 1 : -1;
        }
    }
    art_idle=false;
    art_window.first = first;
    art_window.last = last;
    art_window.row = row;
    art_window.rows = total_rows;
    art_window.blocked = art_window.reclaim = false;
    art_window.valid = true;
}

static int gm_grid_art_priority(int gi, int first, int last, int depth) {
    if (gi == sel_fav) return ART_FOCUS;
    int row = row_of[gi];
    if (row >= first && row <= last) return ART_VISIBLE;
    int down = row - last, up = first - row;
    if (down < 0) down += total_rows;
    if (up < 0) up += total_rows;
    int nearest = down < up ? down : up;
    if (nearest > depth) return ART_FAR;
    /* Short libraries can reach the same row from either end. */
    int ahead = art_window.direction > 0 ? down : up;
    return (ahead == nearest ? ART_AHEAD : ART_BEHIND) + 2 * (nearest - 1);
}

static int gm_grid_art_distance(int gi, int first, int last) {
    int row = row_of[gi];
    int direct = row < first ? first - row : row - last;
    int wrap = row < first ? total_rows - (last - row) : total_rows - (row - first);
    return direct < wrap ? direct : wrap;
}

/* The caller waits before handing an old surface to the renderer. Only the
   4 MiB display copies own plain, 64-byte-aligned pixel buffers. PNG and
   native sprite allocations always go back through their normal destructors. */
static void gm_release_tile(int fi, cover_reuse_t *reuse) {
    art_idle=false;
    component_boxart_t *b = boxart_cache[fi];
    if (reuse && b->source_path && b->image && b->image->buffer) {
        reuse->pixels = b->image->buffer;
        reuse->size = cover_bytes(b->image->width, b->image->height);
        b->image->buffer = NULL;
    }
    ui_components_boxart_free(b);
    boxart_cache[fi] = NULL;
    fav_entry_cache[fi].art_attempted = false;
}

/* Yield offscreen pixels before a browser listing or a full-size detail
   image competes with the cache. Keep the current backdrop intact. */
static void gm_trim_prefetch(void) {
    if (!grid_decoder() || !fav_count || art_can_fit()) return;
    int first = scroll_row, last = visible_last_row();
    bool waited = false;
    for (int gi = 0; gi < fav_count; ++gi) {
        if (gi == sel_fav || (row_of[gi] >= first && row_of[gi] <= last)) continue;
        int fi = fav_indices[gi];
        if (!boxart_cache[fi] || boxart_cache[fi]->loading) continue;
        if (!waited) { rspq_wait(); waited = true; }
        gm_release_tile(fi, NULL);
        art_window.valid = false;
    }
}

/* Yield offscreen tiles only under memory pressure when opening audio. */
void view_grid_make_music_room(void) {
    if (!ss_active && !lib_scan_working && total_rows && sel_fav >= 0 && sel_fav < fav_count)
        gm_trim_prefetch();
}

static void maybe_background_load(menu_t *menu) {
    if (ss_active || lib_scan_working || menu->mode != menu->next_mode ||
        grid_more_active || show_history || show_metadata || fav_working ||
        show_confirm_remove || show_confirm_sort || show_confirm_clear ||
        show_confirm_autosort || fav_count <= 0 || !total_rows ||
        sel_fav < 0 || sel_fav >= fav_count) return;

    const int first = scroll_row;
    const int last = visible_last_row();
    const bool compact = grid_decoder() != NULL;
    const int art_cap = compact ? COVER_GRID_LIMIT : COVER_NATIVE_LIMIT;
    const int depth = compact ? COVER_COMPACT_DEPTH : COVER_NATIVE_DEPTH;
    gm_track_window(first, last);
    if(!show_inspect && art_window.moving>=8 && sel_enter_t<0.5f) return;
    if (compact) {
        if (sel_enter_t < 0.3f && !show_inspect) return;
        component_boxart_t *selected = boxart_cache[fav_indices[sel_fav]];
        if (ui_components_boxart_prepare_focus(selected, grid_decoder())) return;
    }

    /* The modal only consumes the selected artwork. When it is present
       leave the gallery's idle/recheck bookkeeping intact for B. Missing
       covers still go through the normal bounded admission/eviction pass. */
    if(show_inspect) {
        int fi=fav_indices[sel_fav];
        if(boxart_cache[fi] || (fav_entry_cache[fi].art_attempted &&
           !fav_entry_cache[fi].retry_frames && fav_entry_cache[fi].art_status!=COVER_DEFER &&
           !(art_window.recheck && fav_entry_cache[fi].art_status==COVER_RAM))) return;
    }
    /* Let a held direction outrun speculation. Headers, art, and native
       focus preparation share a single unit of work per presented frame. */
    bool speculate = !art_window.blocked && !show_inspect && !move_mode &&
                     !splash_active && sel_enter_t >= 0.95f && sound_allow_prefetch();
    static int idle_selection;
    if(art_idle && !art_window.recheck && !fav_meta_dirty && idle_selection==sel_fav && !move_mode && !show_inspect) {
        slept++;
        return;
    }
    art_idle=false;
    art_passes++;
    bool retry=false;
    const uint32_t frame = ++grid_art_clock;
    int need = -1, priority = speculate ? ART_FAR : ART_AHEAD;
    int info = -1, info_p = ART_AHEAD;
    int victim = -1, victim_p = ART_VISIBLE, distance = -1;
    uint32_t oldest = 0;
    int loaded = 0, missing = -1;
    bool png_busy = false;

    for (int gi = 0; gi < fav_count; ++gi) {
        int fi = fav_indices[gi];
        int p = gm_grid_art_priority(gi, first, last, depth);
        if (!fav_entry_cache[fi].info_loaded && p < info_p) {
            info = fi;
            info_p = p;
        }
        component_boxart_t *b = boxart_cache[fi];
        /* A changed viewport can have released memory. Give failed cells
           one new opportunity, never one per idle frame. */
        if (art_window.recheck) {
            if (b && compact && p == ART_VISIBLE && b->source_path && b->image &&
                !b->image->buffer && !b->loading) {
                gm_release_tile(fi, NULL);
                b = NULL;
            }
            if (!b && fav_entry_cache[fi].art_status == COVER_RAM)
                fav_entry_cache[fi].art_attempted = false;
        }
        if (!b) {
            if (fav_entry_cache[fi].retry_frames) {
                retry=true;
                --fav_entry_cache[fi].retry_frames;
            } else if (p < priority && (!fav_entry_cache[fi].art_attempted ||
                       (p <= ART_VISIBLE && fav_entry_cache[fi].art_status == COVER_DEFER))) {
                need = gi;
                priority = p;
            }
            continue;
        }
        if (b->loading) { ++loaded; png_busy = true; continue; }
        if (compact && b->source_path && b->image && !b->image->buffer) {
            /* Keep the selected original in its focus lane. If an offscreen
               donor exists, restore its display copy before other gaps. */
            if (p > ART_VISIBLE) gm_release_tile(fi, NULL);
            else if (p == ART_FOCUS || missing < 0) missing = gi;
            continue;
        }
        ++loaded;
        if (p <= ART_VISIBLE) {
            fav_entry_cache[fi].art_last_visible = frame;
            continue;
        }
        int d = gm_grid_art_distance(gi, first, last);
        uint32_t seen = fav_entry_cache[fi].art_last_visible;
        uint32_t age = seen ? frame - seen : UINT32_MAX;
        if (p > victim_p || (p == victim_p && (d > distance ||
                (d == distance && age > oldest)))) {
            victim = fi;
            victim_p = p;
            distance = d;
            oldest = age;
        }
    }
    art_window.recheck = false;
    if (show_inspect && priority != ART_FOCUS) return;
    if (info >= 0) {
        sound_checkpoint();
        load_rom_info_into(&fav_entry_cache[info], info, menu);
        fav_entry_cache[info].info_loaded = true;
        return;
    }
    if (png_busy) return;

    /* If RAM ran low, only retry a display copy when we can supply an
       offscreen buffer. Never change page geometry or steal a visible tile. */
    bool recover = missing >= 0 && victim >= 0 && priority != ART_FOCUS;
    if (recover) {
        need = missing;
        priority = missing == sel_fav ? ART_FOCUS : ART_VISIBLE;
    } else if (missing >= 0 && priority > ART_VISIBLE) {
        need = -1;
    }
    if (need >= 0) {
        int fi = fav_indices[need];
        /* The extra rows are expendable. Never touch a ROM header or evict
           a picture for them when even the contiguous 128 KiB probe fails.
           Wait for movement instead of repeating a failed probe every frame. */
        const bool extra = priority > ART_BEHIND;
        if (extra && (!art_can_fit() || (loaded >= art_cap && victim_p <= priority))) {
            art_window.blocked = true;
            return;
        }
        if (!fav_entry_cache[fi].info_loaded) {
            load_rom_info_into(&fav_entry_cache[fi], fi, menu);
            fav_entry_cache[fi].info_loaded = true;
            return; /* next frame may reflow after learning a game's region */
        }
        if (!fav_entry_cache[fi].game_code[0]) {
            fav_entry_cache[fi].art_status = COVER_CODE;
            fav_entry_cache[fi].art_attempted = true;
            return;
        }
        bool optional = priority > ART_VISIBLE;
        bool full = loaded >= art_cap || (!compact && !extra && !art_can_fit());
        /* Recycle distant display buffers on 4 MiB. Keep recent native
           images on 8 MiB until the slot or contiguous-memory limit. */
        bool recycle = full || recover || (compact && victim_p == ART_FAR)
                       || (optional && art_window.reclaim);
        bool can_replace = victim >= 0 && victim_p > priority;
        if (!full || can_replace) {
            cover_reuse_t reuse = {0};
            if (recycle && can_replace) {
                rspq_wait();
                sound_checkpoint();
                gm_release_tile(victim, compact ? &reuse : NULL);
                if (recover) gm_release_tile(fi, NULL);
                /* A single freed native sprite might not restore the 128 KiB
                   contiguous guard. Recheck it before any further allocation. */
                if (!compact && !art_can_fit()) return;
            }
            art_window.reclaim = false;
            gm_load_boxart(menu, need, &reuse, optional);
            free(reuse.pixels);
            component_boxart_t *b = boxart_cache[fi];
            if (optional && ((b && b->source_path && b->image && !b->image->buffer) ||
                             (!b && fav_entry_cache[fi].art_status == COVER_RAM))) {
                if (b) gm_release_tile(fi, NULL);
                if (!recycle && can_replace) art_window.reclaim = true;
                else art_window.blocked = true;
            }
            return;
        }
        if (optional) art_window.blocked = true;
    }

    /* A library owns its cached IDs in RAM. Writing favorites here would
       rewrite an unrelated file for every newly identified shelf. */
    if (fav_meta_dirty && grid_tab == 0 && !move_mode) {
        bookkeeping_save_favorites(&menu->bookkeeping);
        fav_meta_dirty = false;
    }
    if((speculate || art_window.blocked) && !retry && !png_busy && missing<0 && !fav_meta_dirty && !move_mode) {
        art_idle=true;
        idle_selection=sel_fav;
    }
}

/* A drag only permutes visible indices. Paths, cached covers and the order
   read by background saves remain attached to their original slots. Moving
   the same index back undoes any number of steps, even across mixed rows. */
static void preview_move(int to) {
    int from = sel_fav;
    int slot = fav_indices[from];
    if (to < from)
        memmove(fav_indices + to + 1, fav_indices + to, (from - to) * sizeof(*fav_indices));
    else if (to > from)
        memmove(fav_indices + from, fav_indices + from + 1, (to - from) * sizeof(*fav_indices));
    fav_indices[to] = slot;
    sel_fav = to;
}

/* Swap two entries by their global index in fav_indices[].
   Updates bookkeeping + all caches so the order is always consistent. */
static void swap_global_favs(menu_t *menu, int gi_a, int gi_b) {
    /* Belt-and-braces: move mode is Favorites-only (hidden on a library tab -- see
       process()'s move_mode gating), but never write through grid_items unless it's
       really the real favorites array. */
    if (grid_items != menu->bookkeeping.favorite_items) return;
    int fa = fav_indices[gi_a];
    int fb = fav_indices[gi_b];

    bookkeeping_item_t tmp_bk = grid_items[fa];
    grid_items[fa] = grid_items[fb];
    grid_items[fb] = tmp_bk;

    grid_entry_t tmp_e = fav_entry_cache[fa];
    fav_entry_cache[fa] = fav_entry_cache[fb];
    fav_entry_cache[fb] = tmp_e;

    component_boxart_t *tmp_b = boxart_cache[fa];
    boxart_cache[fa] = boxart_cache[fb];
    boxart_cache[fb] = tmp_b;

}

/* Reorder the selected favorite to position `to` via sequential adjacent swaps,
   so the games in between shift one step (iOS-home-screen style). */
static void move_to(menu_t *menu, int to) {
    if (grid_items != menu->bookkeeping.favorite_items) return;
    int from = sel_fav;
    int step = (to > from) ? 1 : -1;
    for (int j = from; j != to; j += step) swap_global_favs(menu, j, j + step);
    sel_fav = to;
}

/* After bookkeeping_favorite_remove(fav_i) the bookkeeping array is compacted
   (items shift down to fill the gap). Mirror that same shift on our caches so
   fav_entry_cache[i] and boxart_cache[i] stay in sync with bookkeeping[i]. */
static void cache_compact_after_remove(int fav_i) {
    ui_components_boxart_free(boxart_cache[fav_i]);
    for (int i = fav_i; i < FAVORITES_COUNT - 1; i++) {
        fav_entry_cache[i]           = fav_entry_cache[i + 1];
        boxart_cache[i]              = boxart_cache[i + 1];
    }
    memset(&fav_entry_cache[FAVORITES_COUNT - 1], 0, sizeof(grid_entry_t));
    fav_entry_cache[FAVORITES_COUNT - 1].special = -1;   /* 0 would false-match the first special edition */
    boxart_cache[FAVORITES_COUNT - 1]           = NULL;
}

/* Use the per-item initial stored with the sort key. Duplicating the same
   2,048 letters in a second array risks stale jumps after a slot moves. */
static bool az_letter_ready;
/* C-left/right uses the same section order as Favorites. A recursive FAT
   scan need not be sorted. Group only the visible indices, preserving the
   original order within a section and all slot-based art and path references.
   Libraries occupy at most half the index vector. The spare half is scratch
   only while rebuilding this view, never while displaying a frame. */
static bool library_letters(void) {
    _Static_assert(2*LIBRARY_ITEMS_MAX<=FAVORITES_COUNT,"library index scratch");
    if(grid_tab<=0 || !fav_count || fav_count>LIBRARY_ITEMS_MAX) return false;
    uint16_t next[37]={0};
    bool ordered=true;
    int last=-1;
    for(int gi=0;gi<fav_count;gi++) {
        bookkeeping_item_t *it=&grid_items[fav_indices[gi]];
        if(!it->primary_path) return false;
        if(!it->sort_initial) it->sort_initial=first_initial(path_last_get(it->primary_path));
        int order=az_order(it->sort_initial);
        if(order<last) ordered=false;
        next[order]++;
        last=order;
    }
    if(!ordered) {
        for(int i=0,total=0;i<37;i++) {
            int n=next[i]; next[i]=total; total+=n;
        }
        for(int i=0;i<fav_count;i++) {
            int id=fav_indices[i];
            int group=az_order(grid_items[id].sort_initial);
            fav_indices[LIBRARY_ITEMS_MAX+next[group]++]=id;
        }
        memcpy(fav_indices,fav_indices+LIBRARY_ITEMS_MAX,fav_count*sizeof(*fav_indices));
    }
    return true;
}

static bool letter_mode(const menu_t *menu) {
    (void)menu;
    /* Manual favorites and history keep their order. C jumps by initial
       even when adjacent tiles happen to start with unrelated letters. */
    return fav_count>0 && (grid_tab<=0 || library_az);
}

/* True when the favorites need a (re)sort: any has no cached initial (freshly added) or the
   cached initials aren't in non-decreasing A-Z order. Uses ONLY the persisted initials, so
   it's cheap (no ROM-header reads) -- this is what lets a boot skip the sort when nothing
   changed, instead of re-deriving every name (and re-reading non-DB headers) each launch. */
static bool fav_needs_resort(menu_t *menu) {
    int prev = -1;
    for (int gi = 0; gi < fav_count; gi++) {
        char si = grid_items[fav_indices[gi]].sort_initial;
        if (!si) return true;                 /* a favorite with no cached initial -> just added */
        int o = az_order(si);
        if (o < prev) return true;            /* out of order */
        prev = o;
    }
    return false;
}

static void refresh_grid(menu_t *menu);   /* fwd decl (defined below; grid_switch_to needs it) */

/* Point grid_items/grid_items_cap at whichever tab is active. Clamps grid_tab back to
   Favorites if it's gone stale (e.g. the active library was just unpinned) -- but the
   placeholder (no libraries pinned, grid_tab == 1) is a permanent, intentional state, not a
   stale one, so it must not fall through to Favorites. */
static void grid_repoint_items(menu_t *menu) {
    if(grid_tab==HISTORY_TAB_ID) {
        if(menu->settings.folders.history) {
            grid_items=menu->bookkeeping.history_items;
            grid_items_cap=HISTORY_COUNT;
            return;
        }
        grid_tab=0;
    }
    if (grid_tab > 0) {
        if (!library_count() && grid_tab == 1) {
            grid_items     = NULL;   /* placeholder tab: no gallery, cap = 0 keeps it unreachable */
            grid_items_cap = 0;
            return;
        }
        library_t *lib = library_get(grid_tab - 1);
        if (lib) {
            /* lib->items is NULL until the first scan; grid_items_cap = 0 in that case
               keeps every grid_items[...] access unreachable until it's populated. */
            grid_items     = lib->items;
            grid_items_cap = lib->items ? lib->count : 0;
            return;
        }
        grid_tab = 0;   /* genuinely stale (e.g. mid-list unpin) -- fall through to Favorites */
    }
    grid_items     = menu->bookkeeping.favorite_items;
    grid_items_cap = FAVORITES_COUNT;
}

/* A cache identity must follow the actual games, not the current screen.
   Hash the path/order, disk pairing and per-game region plus art settings.
   Do not hash game_code: lazy discovery must not invalidate an otherwise
   unchanged cache. All of these values are already in RAM. */
static uint32_t grid_cache_signature(menu_t *menu, const bookkeeping_item_t *items, int cap) {
    uint32_t sig = 2166136261u;
    sig ^= (uint32_t)cap; sig *= 16777619u;
    for (int k = 0; k < cap; k++) {
        const bookkeeping_item_t *f = &items[k];
        sig ^= (uint32_t)f->bookkeeping_type; sig *= 16777619u;
        if (f->bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) continue;
        const path_t *paths[] = { f->primary_path, f->secondary_path };
        for (int j = 0; j < 2; j++) {
            if (paths[j]) {
                for (const char *p = path_get((path_t *)paths[j]); *p; p++) {
                    sig ^= (uint8_t)*p; sig *= 16777619u;
                }
            }
            sig ^= 0xffu; sig *= 16777619u;
        }
        sig ^= (uint32_t)f->presents_as; sig *= 16777619u;
    }
    sig ^= (uint32_t)menu->settings.image_view_grid; sig *= 16777619u;
    sig ^= (uint32_t)menu->settings.grid_square_tiles; sig *= 16777619u;
    sig ^= (uint32_t)menu->settings.grid_large_tiles; sig *= 16777619u;
    sig ^= (uint32_t)menu->settings.image_region_default; sig *= 16777619u;
    sig ^= (uint32_t)menu->settings.use_custom_files; sig *= 16777619u;
    return sig;
}

static uint32_t grid_favorites_signature(menu_t *menu) {
    return grid_cache_signature(menu, menu->bookkeeping.favorite_items, FAVORITES_COUNT);
}

static bool grid_is_placeholder(void) {
    return !library_count() && grid_tab == 1;
}

static void grid_note_signature(menu_t *menu) {
    last_grid_sig = favorites_cache_parked && grid_is_placeholder()
        ? grid_favorites_signature(menu)
        : grid_cache_signature(menu, grid_items, grid_items_cap);
    grid_sig_valid = true;
}

static struct { int from,to; uint32_t signature; bool valid; } last_move;
/* Restore the slot map before applying the move to the real list. If the
   atomic write fails, keep the preview available for retry or cancellation. */
static bool place_move(menu_t *menu) {
    int to = sel_fav;
    if (to == move_origin) return true;
    preview_move(move_origin);
    move_to(menu, to);
    if (!bookkeeping_save_favorites(&menu->bookkeeping)) {
        move_to(menu, move_origin);
        preview_move(to);
        return false;
    }
    fav_meta_dirty = false;
    /* A slot can now refer to another game, even at the same list size. */
    inspect_fav_i_cached = inspect_logo_fav = -1;
    az_letter_ready = false;
    grid_az.ready=false;
    grid_note_signature(menu);
    last_move.from=move_origin;
    last_move.to=to;
    last_move.valid=true;
    last_move.signature=last_grid_sig;
    flow_dirty=true;
    return true;
}

/* Real libraries use different slot indices, so a change of actual owner
   still flushes the cache. Wait for queued texture reads before freeing RAM. */
static void grid_flush_caches(void) {
    flow_dirty=true; art_idle=false;
    art_window.valid = false;
    for (int i = 0; i < FAVORITES_COUNT; i++) {
        if (boxart_cache[i]) { rspq_wait(); break; }
    }
    for (int i = 0; i < FAVORITES_COUNT; i++) {
        if (boxart_cache[i]) {
            ui_components_boxart_free(boxart_cache[i]);
            boxart_cache[i] = NULL;
        }
    }
    memset(fav_entry_cache, 0, sizeof(fav_entry_cache));
    favorites_cache_parked = false;
    grid_sig_valid = false;
}

/* Switch tabs (dir = +1 for R/tab_next, -1 for L/tab_prev).
   Preserve Favorites while the other tab is only the empty + Library page;
   do not duplicate any buffers or share slot-indexed art with real libraries. */
static void grid_switch_to(menu_t *menu, int destination) {
    int lib_n = library_count();
    const folder_tabs_t *tabs=&menu->settings.folders;
    if(destination>=folder_first(lib_n)) {
        view_browser_open_folder_tab(menu,folder_tab_slot(tabs,lib_n,destination));
        return;
    }
    if(grid_tab>0 && grid_tab<=lib_n) {
        lib_pos[grid_tab-1].selected=sel_fav;
        lib_pos[grid_tab-1].scroll=scroll_row;
    }
    sound_checkpoint();
    bool was_favorites = (grid_tab == 0);
    bool was_placeholder = grid_is_placeholder();

    if (was_favorites) {
        favorites_saved_sel = sel_fav;
        favorites_saved_scroll = scroll_row;
        favorites_saved_sig = grid_sig_valid && grid_items==menu->bookkeeping.favorite_items
            ? last_grid_sig : grid_favorites_signature(menu);
        favorites_position_valid = true;
    }

    grid_tab=destination;
    bool to_placeholder = grid_is_placeholder();
    bool restore_position = grid_tab == 0 && favorites_position_valid &&
        favorites_saved_sig == grid_favorites_signature(menu);
    bool resume_parked = was_placeholder && restore_position && favorites_cache_parked;

    if (was_favorites && to_placeholder) {
        /* Only cancel an in-progress SD PNG decode so another view can use
           the shared decoder. All completed images and INI results survive. */
        for (int i = 0; i < FAVORITES_COUNT; i++) {
            if (boxart_cache[i] && boxart_cache[i]->loading) {
                ui_components_boxart_free(boxart_cache[i]);
                boxart_cache[i] = NULL;
                fav_entry_cache[i].art_attempted = false;
            }
        }
        favorites_cache_parked = true;
    } else if (resume_parked) {
        favorites_cache_parked = false;
    } else {
        grid_flush_caches();
    }

    sound_checkpoint();
    if (grid_tab > 0 && grid_tab <= lib_n) {
        library_t *lib = library_get(grid_tab - 1);
        if (lib && !lib->scanned) {
            /* Draw the progress box first, then scan on the next frame. */
            lib_scan_working = true;
            lib_scan_tab = grid_tab;
            return;
        }
    }

    sel_fav = restore_position ? favorites_saved_sel : 0;
    scroll_row = restore_position ? favorites_saved_scroll : 0;
    if(grid_tab>0 && grid_tab<=lib_n) {
        sel_fav=lib_pos[grid_tab-1].selected;
        scroll_row=lib_pos[grid_tab-1].scroll;
    }
    refresh_grid(menu);
    if(!grid_tab && menu->settings.always_sort_az && fav_count>1 && !az_letter_ready) {
        fav_working=true;
        fav_working_phase=0;
    }
    if (restore_position) {
        last_grid_sig=favorites_saved_sig;
        grid_sig_valid=true;
    } else grid_note_signature(menu);
}

static void refresh_grid(menu_t *menu) {
    flow_dirty=true; art_idle=false;
    memset(library_mark,0,sizeof(library_mark));
    /* Slots may now refer to other files after a sort, edit or library change. */
    inspect_fav_i_cached = -1;
    inspect_logo_fav = -1;
    grid_repoint_items(menu);
    rebuild_fav_list(menu);
    grid_az.ready=false;
    library_az=library_letters();
    az_letter_ready=!grid_tab && fav_count>1 && !fav_needs_resort(menu);
    jump_letter=0;
    page_slot=-1;
    if (sel_fav > fav_count - 1) sel_fav = fav_count - 1;
    if (sel_fav < 0) sel_fav = 0;
    compute_flow();
    ensure_visible();
}

/* ------------------------------------------------------------------ */
/* Optional captions and the selected footer use the same title. */
static void draw_tile_caption(int fav_i, int x0, int y, int w, int h, int lines) {
    char cap[64];
    grid_display_title(fav_i,cap,sizeof(cap));
    if (!cap[0]) return;

    /* WRAP_ELLIPSES cannot wrap: rdpq draws the "..." and then abandons the rest of the
       paragraph (rdpq_paragraph.c, WRAP_ELLIPSES -> skip_current_line -> return). So a
       multi-line caption has to be WRAP_WORD, which truncates SILENTLY instead. That's
       tolerable only because the full name is always on screen in the footer strip. */
    rdpq_text_printn(
        &(rdpq_textparms_t){
            .width   = w,
            .height  = h,
            .align   = ALIGN_CENTER,
            .valign  = VALIGN_CENTER,
            .wrap    = (lines > 1) ? WRAP_WORD : WRAP_ELLIPSES,
        },
        FNT_DEFAULT,
        x0, y,
        cap, strlen(cap)
    );
}

/* Keep the whole animated frame, including its theme rim, inside the
   gallery. Near an edge the tile grows toward the inside of the screen. */
static int zoom_origin(int start, int span, int lo, int hi) {
    lo += CELL_GLOW_OUTER;
    hi -= CELL_GLOW_OUTER + span;
    return start < lo ? lo : start > hi ? hi : start;
}

/* anim_f 0.0=not selected, 1.0=fully selected — scales size and glow.
   The cell already matches the cover's orientation, so the theme rim hugs
   the art instead of a loose square. */
static void draw_badges(int x1,int y0,bool star,bool saved) {
    if(saved) {
        int edge=x1-(star?21:0);
        ui_components_box_draw(edge-21,y0,edge,y0+20,RGBA32(7,12,24,255));
        shelf_icon(GL_SAVE,edge-18,y0+2,RGBA32(90,217,255,255));
    }
    if(star) {
        ui_components_box_draw(x1-21,y0,x1,y0+20,RGBA32(7,12,24,255));
        shelf_icon(GL_STAR,x1-18,y0+2,RGBA32(255,215,58,255));
    }
}

static void draw_tile(int gi, int cx, int cy, int cw, int ch, grid_zoom_t zoom, float anim_f, bool is_move_sel) {
    int fav_i = fav_indices[gi];
    component_boxart_t *b = boxart_cache[fav_i];

    static const uint8_t growth[GRID_ZOOM_COUNT] = {8, 20, 32, 40};
    int grow = (int)(growth[grid_zoom_checked(zoom)] * anim_f);
    bool show_caption = grid_captions_on();
    int cap_h = show_caption ? caption_strip_h() : 0;
    int w = cw, h = ch, x0 = cx, y0 = cy;
    if (anim_f > 0.01f) {
        cover_rect_t frame = ui_components_zoom_frame(b, cw, ch - cap_h, grow);
        w = frame.w;
        h = frame.h + cap_h;
        int bob = is_move_sel ? ((move_tick & 8) ? -4 : -2) : 0;
        x0 = zoom_origin(cx - (w-cw)/2, w, GRID_X0, GRID_X1);
        y0 = zoom_origin(cy - (h-ch)/2 + bob, h, GRID_Y0, GRID_Y1);
    }
    int x1 = x0 + w, y1 = y0 + h;

    /* The theme paints the complete outline. Avoid drawing a second, hidden rim. */
    shelf_tile(x0,y0,w,h,anim_f>0.01f,is_move_sel);

    int inner_w = x1 - x0;
    int inner_h = y1 - y0;

    /* Duplicate-art disambiguation: ROM hacks correctly match their base game's art (same
       game code), so several hacks can render as identical tiles -- a filename caption tells
       them apart. compute_flow() already budgeted for the caption. Note the hover enlarge inflates inner_h but not cap_h, so
       the selection's extra pixels go to the art and the strip stays a constant height. */
    int cap_lines = caption_lines();
    int art_h = inner_h - cap_h;
    if (art_h < 1) art_h = 1;

    if (ui_components_boxart_blit(b, x0, y0, inner_w, art_h, gi == sel_fav)) {
        if (show_caption) {
            draw_tile_caption(fav_i, x0, y0 + art_h, inner_w, cap_h, cap_lines);
        }
    } else {
        /* No art: the filename identifies hacks that share a base game ID. */
        int cap_h_local   = cap_h;
        int cap_lines_local = cap_lines;
        if (!show_caption) {
            /* Captions are off (Favorites opt-out) but an unlabelled grey cart is
               unidentifiable, so force one. compute_flow() reserved no room for it, so carve
               it out of this tile's own art band -- everything stays inside the tile's rect,
               leaving the grid layout byte-identical for the tiles that do have art. One
               line even in Square mode: two would eat too much of a 104px placeholder. */
            cap_lines_local = 1;
            cap_h_local     = caption_box_h(1);
        }
        int art_h_local = inner_h - cap_h_local;
        if (art_h_local < 1) art_h_local = 1;

        if (fav_entry_cache[fav_i].is_disk) {
            ui_components_disc_placeholder_draw(x0, y0, x1, y0 + art_h_local);
        } else {
            ui_components_cart_placeholder_draw(x0, y0, x1, y0 + art_h_local);
        }

        draw_tile_caption(fav_i, x0, y0 + art_h_local, inner_w, cap_h_local, cap_lines_local);
    }
    bool star=grid_tab && fav_i<LIBRARY_ITEMS_MAX &&
            ((library_mark[fav_i>>2]>>((fav_i&3)*2))&3)==2;
    draw_badges(x1,y0,star,badge_saved(grid_items[fav_i].save_mark));
}

/* The file label distinguishes revisions and hacks sharing one game ID. */
static void draw_selected_name_footer(void) {
    if (fav_count <= 0 || sel_fav < 0 || sel_fav >= fav_count) return;

    char name[128];
    int fi = fav_indices[sel_fav];
    const grid_entry_t *entry = &fav_entry_cache[fi];
    grid_display_title(fi,name,sizeof(name));
    if (grid_decoder() && !boxart_cache[fi] && entry->art_status != COVER_OK) {
        const char *why = entry->art_status == COVER_RAM ? "RAM" :
                          entry->art_status == COVER_READ ? UI("READ", "LECTURA") :
                          entry->art_status == COVER_CODE ? "ID" :
                          entry->art_status == COVER_FORMAT ? UI("FORMAT", "FORMATO") : UI("MISS", "FALTA");
        char label[128];
        snprintf(label, sizeof(label), "[ART %s %.4s] %.96s", why,
                 entry->game_code[0] ? entry->game_code : "----", name);
        strcpy(name, label);
    }
    for(char *p=name;*p;p++) if(*p=='$' || *p=='^') *p=' ';
    const char *id=entry->info_loaded?entry->game_code:grid_items[fi].game_code;
    shelf_footer(NULL,shelf_region(id[0]?id[3]:0),sel_fav+1,fav_count);
    title_line(grid_work.draw.next.bytes,name,VISIBLE_AREA_X0+85,SHELF_BOTTOM+14,
               VISIBLE_AREA_WIDTH-188,STL_YELLOW,sel_fav,true);
}

/* The grid itself displays filenames. Only Inspect, Metadata and letter
   jumps need a title. Use their existing DB lookups and derive a fallback
   here rather than storing another 64 bytes in each of 2,048 slots. */
static void game_display_name(int fav_i, char *out, size_t out_size) {
    const grid_entry_t *e = &fav_entry_cache[fav_i];
    const char *src = grid_title(e);
    if (!src[0]) src = grid_items[fav_i].sort_name;
    snprintf(out, out_size, "%.20s", src);
    size_t n = strlen(out);
    while (n && out[n-1] == ' ') out[--n] = '\0';
    if (!n) fav_name_from_filename(grid_items[fav_i].primary_path, out, out_size);
    if (!out[0]) snprintf(out, out_size, UI("Unknown", "Desconocido"));
    sanitize_display_name(out);
    char *paren = strstr(out, " (");
    if (paren) *paren = '\0';
}

/* The inspect popup shows its OWN cover, resolved from the Inspect view setting
   (per-game override, else settings.image_view_inspect) — NOT the grid tile's cover.
   One slot, loaded on open and freed on close. */
static component_boxart_t *insp_boxart     = NULL;
static int                 insp_boxart_fav = -1;

static void gm_free_inspect_boxart(void) {
    if (insp_boxart) {
        rspq_wait();
        ui_components_boxart_free(insp_boxart);
        insp_boxart = NULL;
    }
    insp_boxart_fav = -1;
}

static void gm_load_inspect_boxart(menu_t *menu, int fav_i) {
    /* Cache misses too. Reopening the panel or changing Game Look retries. */
    if (insp_boxart_fav == fav_i) return;
    gm_free_inspect_boxart();
    insp_boxart_fav = fav_i;
    /* A low-memory Inspect still draws the native focused original. */
    int iv_ovr = rom_config_get_image_view(grid_items[fav_i].primary_path, 1);
    sound_checkpoint();
    int iv = (grid_image_valid(iv_ovr)) ? iv_ovr : (int)menu->settings.image_view_inspect;
    file_image_type_t img_type = ui_components_boxart_view_to_type(iv);
    /* presents_as region only matters for box front; other types aren't region-specific. */
    char eff_gc[5];
    memcpy(eff_gc, fav_entry_cache[fav_i].game_code, 4);
    if (iv == GRID_IMAGE_BOX_FRONT) {
        eff_gc[3] = fav_entry_cache[fav_i].destination_code;
    }
    eff_gc[4] = '\0';
    if (boxart_cache[fav_i] && boxart_cache[fav_i]->type == img_type &&
        !menu->settings.use_custom_files && boxart_cache[fav_i]->image &&
        !boxart_cache[fav_i]->loading) return;
    gm_trim_prefetch();
    bool room = art_can_fit();
    /* A baked front fits in under 50 KiB. If the contiguous 128 KiB PNG
       probe fails, isolate a 40 KiB reserve and try only the bounded DFS
       loader. An allocation failure leaves the existing grid art intact. */
    void *guard = room ? NULL : malloc(40 * 1024);
    if (!room && !guard) return;
    cover_request_t request = { .allow_png = room };
    insp_boxart = ui_components_boxart_init_grid(
        menu->storage_prefix, eff_gc,
        grid_title(&fav_entry_cache[fav_i]),
        path_get(grid_items[fav_i].primary_path),
        img_type, menu->settings.use_custom_files, &request);
    free(guard);
}

#if defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
/* Build literal, single-line spans in the idle lane. A title/field
   containing '$' or '^' must never be treated as font/style markup. */
static int inspect_line(const char *text, int x, int y, int w, int h,
                         int style, int align, bool heading) {
    if (!text || !*text || w<=0 || h<=0) return x;
    rdpq_paragraph_t *p = (rdpq_paragraph_t *)(void *)grid_work.draw.next.bytes;
    p->flags=0;
    p->capacity=512;
    size_t n=strcspn(text,"\r\n");
    if (n>255) n=255;
    /* A handful of catalog titles/studio names need tighter tracking. */
    int tracking=((heading && n>=59) || (style==STL_YELLOW && !heading && n>=24) || (style==STL_DEFAULT && (n>=26 || (n>=10 && w<=112))) ||
                  (w<=195 && n>=15)) ? -1 : 0;
    rdpq_paragraph_builder_begin(&(rdpq_textparms_t){
        .style_id=style, .width=w, .height=h, .align=align,
        .valign=VALIGN_CENTER, .wrap=WRAP_ELLIPSES, .char_spacing=tracking
    }, FNT_DEFAULT,p);
    rdpq_paragraph_builder_span(text,n);
    p=rdpq_paragraph_builder_end();
    if (p->nchars && !(heading && inspect_enlarged(p,x,y,w,h)))
        rdpq_paragraph_render(p,x,y);
    /* Reuse the rendered extent. In particular custom faces have different
       advances, and a second measurement would duplicate shaping work. */
    if(!p->nchars) return x;
    return x+(int)(align==ALIGN_RIGHT?p->bbox.x0:p->bbox.x1);
}

static bool inspect_name_field(const char *s) {
    return !strcasecmp(s,"name") || !strcasecmp(s,"title") || !strcasecmp(s,"nombre") ||
           !strcasecmp(s,"título") || !strcasecmp(s,"titulo") || !strcmp(s,"TÍTULO");
}

/* Explicit user titles and filename-keyed editions take precedence here. */
static const char *inspect_title(int fav_i, char fallback[128]) {
    if (inspect_has_custom) {
        for (int i=0;i<inspect_custom.field_count;++i) {
            const rom_custom_field_t *v=&inspect_custom.fields[i];
            if (v->value[0] && inspect_name_field(v->label)) return v->value;
        }
    }
    if (inspect_has_meta && inspect_meta.title && inspect_meta.title[0])
        return inspect_meta.title;
    fav_name_from_filename(grid_items[fav_i].primary_path,fallback,128);
    if (!fallback[0]) game_display_name(fav_i,fallback,128);
    return fallback;
}

typedef struct { const char *label, *value; } inspect_field_t;

/* A custom set of fields belongs to the user. If it replaces the normal
   metadata, place the status below the synopsis instead of hiding a field. */
static bool inspect_fields(const grid_entry_t *e, int x, int y, int w, int h, const char *blur) {
    const game_meta_t *m=&inspect_meta;
    const inspect_region_t region=inspect_region(e->game_code[3],m);
    char date[11], size[24], market[24];
    const char *destination=region.market;
    if(destination && *destination && region.video && *region.video) {
        snprintf(market,sizeof(market),"%s / %s",destination,region.video);
        destination=market;
    }
    inspect_size(inspect_bytes,size);
    const char *build=game_build_label(inspect_build);
    if (inspect_build==GAME_BUILD_PROTO) build=UI("Prototype","Prototipo");
    const char *platform=inspect_platform==GAME_PLATFORM_ALECK64 ? "Aleck64" :
                         inspect_platform==GAME_PLATFORM_IQUE ? "iQue" : e->is_disk ? "64DD" : NULL;
    inspect_field_t fields[6]={
        {UI("Developer","Desarrollo"),m->developer},
        {UI("Genre","Género"),m->genre},
        {UI("Region","Región"),destination},
        {"ROM",size},
        {UI("Release","Lanzamiento"),inspect_date(region.date,date)},
        {UI("De-Blur available","De-Blur disponible"),blur}
    };
    if (platform) fields[3]=(inspect_field_t){UI("Platform","Plataforma"),platform};
    if (build) fields[1]=(inspect_field_t){UI("Edition","Edición"),build};
    int count=6, rows=3;
    bool custom=false;
    if (inspect_has_custom && inspect_custom.field_count) {
        int n=0;
        for (int i=0;i<inspect_custom.field_count && n<6;++i) {
            const rom_custom_field_t *v=&inspect_custom.fields[i];
            if (inspect_name_field(v->label) && v->value[0]) continue;
            fields[n++]=(inspect_field_t){v->label,v->value};
        }
        if (n) { custom=true; count=n; rows=(n+1)/2; }
    }
    int fit=text_lines_that_fit(h);
    if (fit>rows) fit=rows;
    int row_h=h/fit;
    int split=custom ? w/2 : INSPECT_FIELD_SPLIT;
    for (int i=0;i<count;++i) {
        int row=i%rows;
        if (row>=fit || (!custom && i==5 && !blur)) continue;
        bool right=i>=rows;
        /* Region is short. Use this row's spare room for the full yellow label. */
        int extra=(!custom && row==2 && blur)?64:0;
        int divider=split-extra;
        int xx=right ? x+divider+6 : x;
        int ww=(right ? w-divider : divider)-6;
        int key=custom ? 108 : right ? INSPECT_KEY_RIGHT+extra : INSPECT_KEY_LEFT;
        /* Short ROM label leaves room for the longest studio names. */
        if (!custom && !platform && i==0) ww+=105;
        const char *v=fields[i].value;
        inspect_line(fields[i].label,xx,y+row*row_h,key-5,row_h,(!custom && i==5)?STL_YELLOW:STL_BLUE,
                     right && !custom ? ALIGN_RIGHT : ALIGN_LEFT,false);
        inspect_line(v && *v ? v : "-",xx+key,y+row*row_h,ww-key,row_h,STL_DEFAULT,ALIGN_LEFT,false);
    }
    return custom && blur;
}

/* Lay out literal text in the transient half of grid_work. It is idle during
   drawing, unlike the focused original. The RDP consumes font textures, not
   the paragraph, so background loads can reuse this space after the draw.
   Literal spans also keep '$' and '^' from being interpreted as markup.
   Return the bottom of the visible text for the memory hint below it. */
static int draw_inspect_description(const char *desc, int x, int y, int w, int h) {
    inspect_desc_top=y;
    inspect_desc_last=0;
    enum { CAPACITY = 2048 };  /* DB < 1024 bytes, custom descriptions < 512 */
    _Static_assert(sizeof(rdpq_paragraph_t) + (CAPACITY + 1) * sizeof(rdpq_paragraph_char_t)
                   <= sizeof(grid_work.draw.next.bytes), "Inspect layout must fit in the idle lane");
    rdpq_paragraph_t *p = (rdpq_paragraph_t *)(void *)grid_work.draw.next.bytes;
    p->flags = 0;
    p->capacity = CAPACITY;
    /* Glyph positions are signed 12-bit values. Bound pathological custom
       text (e.g. hundreds of blank lines) before the builder reaches 2048. */
    rdpq_paragraph_builder_begin(&(rdpq_textparms_t){
        .width = w, .height = 2040, .wrap = WRAP_WORD,
    }, FNT_DEFAULT, p);
    const char *end = desc + strnlen(desc, CAPACITY - 1);
    while (desc < end) {
        const char *nl = memchr(desc, '\n', end - desc);
        if (!nl) nl = end;
        if (nl > desc) rdpq_paragraph_builder_span(desc, nl - desc);
        if (nl == end) break;
        rdpq_paragraph_builder_newline();
        desc = nl + 1;
    }
    p = rdpq_paragraph_builder_end();
    if (!p->nchars) { desc_scroll = 0; return y; }

    /* Use the actual word wrapping and the current font's line spacing.
       Show only complete lines and keep the last line reachable. */
    int pitch = caption_box_h(2) - caption_box_h(1);
    if (pitch < 1) pitch = 1;
    int height = (int)(p->bbox.y1 - p->bbox.y0);
    int last = height > h ? (height - h + pitch - 1) / pitch : 0;
    if (desc_scroll > last) desc_scroll = last;
    int visible = height - last * pitch;
    /* Balance the heading and the hint around short descriptions. Keep
       the original clip and scrollbar bounds for full-height text. */
    int slack=h-visible;
    inspect_desc_top=y+slack/2+(slack>=10?5:0);
    inspect_desc_last=last;
    int offset = desc_scroll * pitch;
    if (last) {
        /* libdragon groups glyphs by atlas, so filter by baseline rather
           than assuming contiguous lines. Keep the existing draw order. */
        int count = 0;
        for (int i = 0; i < p->nchars; ++i) {
            rdpq_paragraph_char_t c = p->chars[i];
            int baseline = c.y - offset - (int)p->bbox.y0;
            if (baseline < 0 || baseline >= visible) continue;
            c.y -= offset;
            p->chars[count++] = c;
        }
        p->nchars = count;
        p->chars[count].sort_key = 0;
        p->bbox.y1 = p->bbox.y0 + visible;
        /* The track is in the right margin, outside the description column. */
        int thumb = h * visible / height;
        if (thumb < 12) thumb = 12;
        int top = y + (h - thumb) * desc_scroll / last;
        ui_components_box_draw(x+w+3, y, x+w+6, y+h, RGBA32(55, 59, 77, 255));
        ui_components_box_draw(x+w+3, top, x+w+6, top+thumb, RGBA32(130, 212, 255, 255));
    }
    rdpq_set_scissor(x, y, x + w, y + h);
    rdpq_paragraph_render(p, x, inspect_desc_top - p->bbox.y0);
    rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    return inspect_desc_top+visible;
}

#include "../inspect_paks.h"
static inspect_paks_t inspect_paks;
static unsigned char inspect_players;
#include "inspect_states.inc"
#include "save_badges.inc"
#if defined(__mips__)
#pragma GCC pop_options
#endif
static bool inspect_blur;
#if defined(__mips__)
__attribute__((noinline,optimize("Os")))
#endif
static void draw_inspect(menu_t *menu) {
    if (fav_count == 0 || sel_fav < 0 || sel_fav >= fav_count) return;
    int fav_i = fav_indices[sel_fav];

    /* Make sure this game's ROM info is loaded before we read it — otherwise the
       inspect would show "Unknown" if opened before the background load reached it. */
    if (!fav_entry_cache[fav_i].info_loaded) {
        load_rom_info_into(&fav_entry_cache[fav_i], fav_i, menu);
        fav_entry_cache[fav_i].info_loaded = true;
        inspect_fav_i_cached = -1;   /* force the metadata lookup below to re-run */
    }

    if (fav_i != inspect_fav_i_cached || inspect_spanish != ui_spanish) {
        inspect_spanish=ui_spanish;
        inspect_bytes=0;
        inspect_paks=(inspect_paks_t){0};
        inspect_players=0;
        inspect_desc_last=0;
        card_clear();
        card_profile=SHARP_MISSING;
        inspect_blur=false;
        uint64_t player_check=0;
        char player_market=0;
        memset(&inspect_meta,0,sizeof(inspect_meta));
        inspect_fav_i_cached = fav_i;
        desc_scroll = 0;
        bookkeeping_item_t *item = &grid_items[fav_i];
        if (item->primary_path && path_has_value(item->primary_path)) {
            inspect_has_custom = rom_custom_load(
                menu->storage_prefix,
                path_get(item->primary_path),
                &inspect_custom
            );
            /* Inspect is a deliberate action, so verify the cached game code against
               the actual ROM here — self-heals a stale cache (e.g. a ROM file swapped
               at the same path) by refreshing the code, tile and art. ROMs ONLY: a .ndd
               disk read through the cartridge header path returns garbage that differs from
               the real disk code (e.g. EFZJ), which would clobber it and break the metadata
               lookup -> "Unknown". Disk codes come from disk_info.id / the filename, not here. */
            rom_info_t hi={0};
            if (item->bookkeeping_type != BOOKKEEPING_TYPE_DISK &&
                rom_info_load_quick_sized(item->primary_path, &hi, &inspect_bytes) == ROM_OK) {
                badge_capture(item,(uint64_t)hi.check_code);
                /* Apply the 64DD-conversion remap to the freshly-read code BEFORE comparing,
                   or a conversion (header NDDJ) always looks "changed" vs the remapped cache
                   (e.g. DKDJ) -- which clobbered the remap and broke the metadata lookup. */
                char hc[5]; memcpy(hc, hi.game_code, 4); hc[4] = '\0';
                if (!remap_64dd_code(item->primary_path, hc)) {
                    player_check=(uint64_t)hi.check_code;
                    player_market=hc[3];
                    /* Reuse the verified header, never the region chosen for artwork. */
                    card_setup(menu,item->primary_path,&hi,inspect_bytes);
                    inspect_blur=card_profile!=SHARP_MISSING;
                }
                inspect_paks=(inspect_paks_t){
                    .known=hi.features.known,
                    .rumble=hi.features.rumble_pak,
                    .memory=hi.features.controller_pak,
                    .expansion=hi.features.expansion_pak
                };
                grid_set_title(&fav_entry_cache[fav_i], (const char *)hi.title);
                rom_info_free_meta(&hi);
                if (memcmp(hc, item->game_code, 4) != 0) {
                    memcpy(item->game_code, hc, 4); item->game_code[4] = '\0';
                    memcpy(fav_entry_cache[fav_i].game_code, hc, 4);
                    fav_entry_cache[fav_i].game_code[4] = '\0';
                    fav_entry_cache[fav_i].info_loaded = false;
                    inspect_cancel(&inspect_intro);
                    gm_invalidate_one_art(fav_i, false);
                    if(!grid_tab) bookkeeping_save_favorites(&menu->bookkeeping);
                }
                rom_info_free_meta(&hi);
            }
        } else {
            inspect_has_custom = false;
        }
        grid_entry_t *ec = &fav_entry_cache[fav_i];
        inspect_has_meta = gm_meta_lookup(menu, ec->game_code, ec->special, &inspect_meta);
        /* Flag non-N64 hardware variants (may not run on a stock N64 / SC64). Filename first;
           a 'Z'-media game code (Seta Aleck64) is a reliable secondary signal. */
        inspect_platform = game_platform_classify(
            path_last_get(grid_items[fav_i].primary_path));
        if (inspect_platform == GAME_PLATFORM_N64 && ec->game_code[0] == 'Z')
            inspect_platform = GAME_PLATFORM_ALECK64;
        /* Demo / proto / beta builds: flagged from the filename so a missing cover
           reads as expected (these rarely have their own art). */
        inspect_build = game_build_classify(
            path_last_get(grid_items[fav_i].primary_path));
        if (inspect_has_meta) {
            if (inspect_platform!=GAME_PLATFORM_N64 || inspect_build!=GAME_BUILD_RETAIL ||
                ec->special>=0 || ec->game_code[3]!=player_market) player_check=0;
            inspect_players=game_metadata_resolve_card(&inspect_meta,player_market,player_check);
        }
    }
    grid_entry_t *e = &fav_entry_cache[fav_i];

    /* Full-width card above the button guide. */
    int dlg_x0 = INSPECT_CENTER_X - INSPECT_W / 2;
    int dlg_y0 = INSPECT_CENTER_Y - INSPECT_H / 2;
    int dlg_x1 = dlg_x0 + INSPECT_W;
    int dlg_y1 = dlg_y0 + INSPECT_H;

    /* Breathing brightness: triangle wave drives a subtle pulse */
    uint8_t bv = inspect_pulse < 128 ? inspect_pulse : (uint8_t)(255 - inspect_pulse);
    uint8_t bright_outer = (uint8_t)(22 + bv / 8);   /* 22–38 */
    uint8_t bright_inner = (uint8_t)(95 + bv / 2);   /* 95–159 */

    draw_glow_layer(dlg_x0, dlg_y0, dlg_x1, dlg_y1, GLOW_OUTER, inspect_hue, bright_outer);
    draw_glow_layer(dlg_x0, dlg_y0, dlg_x1, dlg_y1, GLOW_INNER, inspect_hue, bright_inner);

    /* Dialog fill */
    ui_components_box_draw(dlg_x0, dlg_y0, dlg_x1, dlg_y1,
                           RGBA32(0x0C, 0x0C, 0x14, 0xFF));

    /* Keep one art rectangle for the gallery cover and the configured detail. */
    int art_x = dlg_x0 + INSPECT_PAD;
    int art_y = dlg_y0 + INSPECT_HEAD_H;

    /* Both RAM sizes stage detail artwork after presenting the frame. */
    component_boxart_t *detail = insp_boxart_fav == fav_i ? insp_boxart : NULL;
    component_boxart_t *tile = boxart_cache[fav_i];
    /* Do not change the prefetch, load or free schedule. Only choose which
       resident surface to draw. Missing or late custom PNGs never blank a tile. */
    bool grid_ready = tile && !tile->loading && tile->image &&
                      (tile->image->buffer || tile->source_path);
    bool detail_ready = detail && !detail->loading && detail->image && detail->image->buffer;
    bool use_grid = inspect_use_grid(&inspect_intro,fav_i,grid_ready,detail_ready,
                                     TICKS_READ(),TICKS_PER_SECOND/2u);
    component_boxart_t *b = use_grid ? tile : detail ? detail : tile;
    if (ui_components_boxart_blit(b, art_x, art_y, INSPECT_BOXART_W, INSPECT_BOXART_H, true) ||
        (use_grid && detail_ready && ui_components_boxart_blit(detail,art_x,art_y,
                                                    INSPECT_BOXART_W,INSPECT_BOXART_H,true))) {
        /* Already drawn from a resident original. */
    } else if (b && b->loading) {
        ui_components_box_draw(art_x, art_y,
                               art_x + INSPECT_BOXART_W, art_y + INSPECT_BOXART_H,
                               BOXART_LOADING_COLOR);
    } else if (fav_i >= 0 && fav_i < FAVORITES_COUNT && fav_entry_cache[fav_i].is_disk) {
        /* No art, 64DD disk -> grey 64DD-disc placeholder. */
        ui_components_disc_placeholder_draw(art_x, art_y,
                               art_x + INSPECT_BOXART_W, art_y + INSPECT_BOXART_H);
    } else {
        /* No art for this game: show the grey N64 cartridge placeholder. */
        ui_components_cart_placeholder_draw(art_x, art_y,
                               art_x + INSPECT_BOXART_W, art_y + INSPECT_BOXART_H);
    }

    int art_h=INSPECT_BOXART_H;
    int right_x=art_x+INSPECT_LEFT_W+INSPECT_PAD+2;
    int right_w=dlg_x1-INSPECT_PAD-right_x;
    int right_y=art_y;
    int right_h=art_h-INSPECT_RAM_H;
    int desc_bottom=right_y+right_h;
    int hdiv_y=art_y+art_h+2;
    char fallback[128];
    if(menu->settings.show_fps) shelf_rate(dlg_x1-INSPECT_PAD-78,dlg_y0+14);
    inspect_line(inspect_title(fav_i,fallback),art_x,dlg_y0,INSPECT_W-2*INSPECT_PAD-(menu->settings.show_fps?86:0),
                 INSPECT_HEAD_H,STL_YELLOW,ALIGN_CENTER,true);
    ui_components_box_draw(art_x,hdiv_y,dlg_x1-INSPECT_PAD,hdiv_y+1,RGBA32(54,73,96,255));
    int content_w=INSPECT_W-2*INSPECT_PAD;
    int bottom=dlg_y1-INSPECT_INFO_H-2;
    const char *blur=!inspect_blur?NULL:
        card_profile==SHARP_4M?UI("Off (4 MB)","Desact. 4 MB"):
        card_profile==SHARP_MANUAL?UI("Off (manual)","No (manual)"):
        card_mode==SHARP_MAXIMUM?UI("AA + Dither","AA + Tramado"):
        card_mode==SHARP_ENHANCED?UI("Enabled","Activado"):UI("Disabled","Desactivado");
    if (inspect_fields(e,art_x,hdiv_y+3,content_w,bottom-hdiv_y-3,blur)) {
        char status[48];
        snprintf(status,sizeof(status),UI("De-Blur available  %s","De-Blur disponible  %s"),blur);
        right_h-=INSPECT_RAM_H;
        desc_bottom=right_y+right_h;
        inspect_line(status,right_x,desc_bottom+INSPECT_RAM_H,right_w,INSPECT_RAM_H,STL_YELLOW,ALIGN_CENTER,false);
    }
    ui_components_box_draw(art_x,bottom,art_x+content_w,bottom+1,RGBA32(54,73,96,255));
    inspect_pak_row(inspect_paks,art_x,bottom+13,content_w,inspect_players);
    path_t *source=grid_items[fav_i].primary_path;
    inspect_file_row(art_x,bottom+37,content_w,source?path_last_get(source):NULL,fav_i);

    /* ---- Right column: scrollable description (top band) ---- */

    const char *desc =
          (inspect_has_custom && inspect_custom.has_description) ? inspect_custom.description
        : (inspect_has_meta && inspect_meta.description && inspect_meta.description[0]) ? inspect_meta.description
        : NULL;

    /* No description -> use the description area to warn about non-N64 hardware variants. */
    if (!desc && inspect_platform == GAME_PLATFORM_ALECK64)
        desc = UI(
           "Aleck64 arcade-board title (Seta's N64-based arcade hardware). "
               "It may not run on a standard Nintendo 64 or the SC64 flashcart.",
           "Juego de la placa arcade Aleck64 de Seta, basada en la N64. "
               "Es posible que no funcione en una Nintendo 64 o con el SC64.");
    else if (!desc && inspect_platform == GAME_PLATFORM_IQUE)
        desc = UI(
           "iQue Player release (China) - a China-only N64 variant with encrypted, "
               "integrated cartridges. It may not run on a standard Nintendo 64 or the SC64 flashcart.",
           "Versión para iQue Player, una variante china de N64 con juegos "
               "cifrados e integrados. Es posible que no funcione en una Nintendo 64 o con el SC64.");

    if (!desc || !desc[0]) {
        inspect_desc_last = desc_scroll = 0;
        /* No description at all: show the game's logo centred in the box if one is
           baked in, otherwise a short notice. Cached per inspected game. */
        if (inspect_logo_fav != fav_i) {
            if (inspect_logo) { rspq_wait(); sprite_free(inspect_logo); inspect_logo = NULL; }
            char lp[64];
            snprintf(lp, sizeof(lp), "rom:/boxart/%c%c%c%c/logo.sprite",
                     e->game_code[0], e->game_code[1], e->game_code[2], e->game_code[3]);
            inspect_logo = ui_components_try_sprite(lp);
            inspect_logo_fav = fav_i;
        }
        if (inspect_logo) {
            surface_t s = sprite_get_pixels(inspect_logo);
            float sx = (float)right_w / s.width, sy = (float)right_h / s.height;
            float scale = sx < sy ? sx : sy;
            if (scale > 1.0f) scale = 1.0f;
            int dw = (int)(s.width * scale), dh = (int)(s.height * scale);
            int lx = right_x + (right_w - dw) / 2, ly = right_y + (right_h - dh) / 2;
            desc_bottom=ly+dh;
            rdpq_mode_push();
                rdpq_set_mode_standard();
                rdpq_mode_filter(FILTER_BILINEAR);
                rdpq_mode_alphacompare(128);   /* logos: crop the soft AA fringe (cleaner edge) */
                rdpq_tex_blit(&s, lx, ly, &(rdpq_blitparms_t){ .scale_x = scale, .scale_y = scale });
            rdpq_mode_pop();
        } else {
            rdpq_text_print(
                &(rdpq_textparms_t){ .width = right_w, .align = ALIGN_CENTER },
                FNT_DEFAULT, right_x, right_y + right_h / 2, UI("No description available.", "Sin descripción disponible.")
            );
            desc_bottom=right_y+right_h/2+caption_box_h(1)/2;
        }
    } else {
        desc_bottom=draw_inspect_description(desc,right_x,right_y+INSPECT_SYN_H,
                                             right_w,right_h-INSPECT_SYN_H);
        int heading_y=inspect_desc_top-INSPECT_SYN_H;
        inspect_line(UI("Synopsis","Sinopsis"),right_x,heading_y,right_w/2,INSPECT_SYN_H,
                     STL_BLUE,ALIGN_LEFT,false);
        if (inspect_desc_last) {
            char progress[32];
            snprintf(progress,sizeof(progress),"C ▼  %d/%d",desc_scroll+1,inspect_desc_last+1);
            inspect_line(progress,right_x+right_w/2,heading_y,right_w/2,INSPECT_SYN_H,
                         STL_GRAY,ALIGN_RIGHT,false);
        }
    }

    inspect_ram_hint(inspect_paks,right_x,right_y+right_h,right_w,desc_bottom);
    const char *guide=inspect_controls(card_profile>=0,cards && cards->count,inspect_desc_last>0);
    ui_components_actions_bar_buttons_draw(UI("A: Launch", "A: Jugar"),UI("B: Back","B: Volver"),
        guide?NULL:UI("S: Launch","S: Jugar"),guide,temp_order||surprise?UI("Z: End","Z: Salir"):UI("Z: Menu","Z: Menú"));
}

/* Destructive-action confirmation drawn on top of the inspect dialog.
   START confirms the removal, B cancels (see process()). */
#if defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
static void draw_confirm_remove(menu_t *menu) {
    (void)menu;
    char name_buf[128];
    strcpy(name_buf, UI("this game", "este juego"));
    if (fav_count > 0 && sel_fav >= 0 && sel_fav < fav_count) {
        /* Prefer custom JSON name field if available */
        bool used_custom = false;
        if (inspect_has_custom && inspect_fav_i_cached == fav_indices[sel_fav]) {
            for (int fi = 0; fi < inspect_custom.field_count; fi++) {
                const char *lbl = inspect_custom.fields[fi].label;
                if (lbl[0] == 'N' || lbl[0] == 'n' || lbl[0] == 'T' || lbl[0] == 't') {
                    /* label starts with N/n (Name) or T/t (Title) */
                    strncpy(name_buf, inspect_custom.fields[fi].value, sizeof(name_buf) - 1);
                    name_buf[sizeof(name_buf) - 1] = '\0';
                    used_custom = true;
                    break;
                }
            }
        }
        if (!used_custom) {
            /* Name the FILE, not the metadata-DB title -- confirming a destructive action
               against "Super Mario 64" when you're actually removing a hack of it is exactly
               the wrong time to show the base game's name. */
            grid_file_label(fav_indices[sel_fav], name_buf, sizeof(name_buf));
            if (!name_buf[0]) strcpy(name_buf, UI("this game", "este juego"));
        }
    }
    const char *name = name_buf;

    int x0 = INSPECT_CENTER_X - CONFIRM_W / 2;
    int y0 = INSPECT_CENTER_Y - CONFIRM_H / 2;
    int x1 = x0 + CONFIRM_W;
    int y1 = y0 + CONFIRM_H;

    /* Animated rainbow rim (matches the inspect dialog), brighter to draw the eye */
    uint8_t bv = inspect_pulse < 128 ? inspect_pulse : (uint8_t)(255 - inspect_pulse);
    draw_glow_layer(x0, y0, x1, y1, GLOW_OUTER, inspect_hue, (uint8_t)(40 + bv / 4));
    draw_glow_layer(x0, y0, x1, y1, GLOW_INNER, inspect_hue, (uint8_t)(150 + bv / 3));

    /* Panel: dark with a red tint to signal a destructive action */
    ui_components_box_draw(x0, y0, x1, y1, RGBA32(0x1C, 0x0E, 0x0E, 0xFF));

    /* Render all three lines as one block with VALIGN_CENTER so rdpq accounts for
       the font's actual ascender/descender when centering within the box. */
    rdpq_text_printf(
        &(rdpq_textparms_t){
            .width  = CONFIRM_W - 16,
            .height = CONFIRM_H - 16,
            .align  = ALIGN_CENTER,
            .valign = VALIGN_CENTER,
            .wrap   = WRAP_ELLIPSES,
        },
        FNT_DEFAULT, x0 + 8, y0 + 8,
        UI("Remove from Favorites?\n%s\nSTART: Remove     B: Cancel", "¿Quitar de favoritos?\n%s\nSTART: Quitar     B: Cancelar"),
        name
    );
}

static void launch_favorite(menu_t *menu, int fav_i, bool direct) {
    /* On a library tab, fav_i indexes the library's item array, not favorites -- load_rom.c
       and load_disk.c both resolve load_favorite_id against menu->bookkeeping.favorite_items,
       so that index would be meaningless (or point at an unrelated favorite) there. Instead
       hand the loader the path directly via rom_path/library_disk_path and leave
       load_favorite_id at -1, with load_return_mode/from_grid standing in for what
       load_favorite_id normally tells leave_view()/launch_origin_mode about where to return. */
    bool from_library = (grid_tab != 0);
    bookkeeping_item_t *bk = &grid_items[fav_i];

    menu->load.load_history_id  = -1;
    menu->load.load_favorite_id = from_library ? -1 : fav_i;
    if (from_library) {
        menu->load.load_return_mode = MENU_MODE_GAMES_GRID;
        menu->load.from_grid        = true;
    }

    /* 64DD disk favorites go to the DISK loader, which reads the disk and its linked base
       ROM (the favorite's secondary path) via load_favorite_id -- the ROM loader can't boot
       a .ndd. From there A launches the disk (Z = combined disk+ROM for games like the
       F-Zero X Expansion Kit). */
    if (fav_i >= 0 && fav_i < grid_items_cap && bk->bookkeeping_type == BOOKKEEPING_TYPE_DISK) {
        /* An E-prefix 64DD code is an EXPANSION disk (e.g. EFZJ = F-Zero X Expansion Kit):
           it needs its base cartridge. If this favorite isn't linked to a ROM yet, divert to
           the cart picker instead of booting standalone (which would just black-screen). */
        if(grid_tab==HISTORY_TAB_ID) {
            /* The disk loader knows how to restore a linked cartridge from
               the history record. A library path alone would lose the pair. */
            menu->load.load_history_id=fav_i;
            menu->next_mode=MENU_MODE_LOAD_DISK;
            return;
        }
        bool expansion = (bk->game_code[0] == 'E');
        /* A disclink override (manual /menu/n64ever/disclink_{jp,us}.ini, keyed by game code)
           counts as linked -- load_disk resolves the actual base from it, so don't divert to
           the picker. */
        bool linked    = (bk->secondary_path && path_has_value(bk->secondary_path))
                      || disclink_has(menu->storage_prefix, bk->game_code);
        if (expansion && !linked) {
            /* Auto-link: derive the base cart family (expansion 'E' -> cart 'N') and scan
               favorites for it, region-aware. A unique hit links silently via disclink and boots;
               otherwise hand off to the file browser in link-pick mode to choose the base ROM. */
            char base0 = 'N', base1 = bk->game_code[1], base2 = bk->game_code[2];
            char region = bk->game_code[3];
            int hit = -1, exact = -1, fam = 0;
            for (int k = 0; k < FAVORITES_COUNT; k++) {
                bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
                if (f->bookkeeping_type != BOOKKEEPING_TYPE_ROM) continue;
                if (!f->primary_path || !path_has_value(f->primary_path)) continue;
                if (f->game_code[0] == base0 && f->game_code[1] == base1 && f->game_code[2] == base2) {
                    fam++;
                    if (hit < 0) hit = k;
                    if (f->game_code[3] == region) { exact = k; break; }   /* exact-region wins */
                }
            }
            int base = (exact >= 0) ? exact : (fam == 1 ? hit : -1);
            if (base >= 0) {
                disclink_store(menu->storage_prefix, bk->game_code,
                               path_get(menu->bookkeeping.favorite_items[base].primary_path));
                if (from_library) {
                    if (menu->load.library_disk_path) path_free(menu->load.library_disk_path);
                    menu->load.library_disk_path = path_clone(bk->primary_path);
                }
                menu->next_mode = MENU_MODE_LOAD_DISK;   /* now linked -> boots combined */
                return;
            }
            /* No clear favorite base -> pick it in the file browser (link-pick mode). Its
               resume path (finish_link_pick) is keyed by a real favorites index, and always
               leaves the disc as a tracked favorite once linked anyway -- so from a library
               tab, find-or-add this disk to favorites first rather than teach link-pick a
               second, library-flavored resume path. */
            if (from_library) {
                int real_fi = -1;
                for (int k = 0; k < FAVORITES_COUNT; k++) {
                    bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
                    if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && f->primary_path &&
                        path_are_match(bk->primary_path, f->primary_path)) { real_fi = k; break; }
                }
                if (real_fi < 0) {
                    bookkeeping_favorite_add(&menu->bookkeeping, bk->primary_path, bk->secondary_path,
                                              BOOKKEEPING_TYPE_DISK);
                    real_fi = 0;   /* insert_top places the new entry at index 0 */
                }
                fav_i = real_fi;
                bk    = &menu->bookkeeping.favorite_items[fav_i];
            }
            char dname[64];
            fav_name_from_filename(bk->primary_path, dname, sizeof dname);
            view_browser_request_link_pick(dname, bk->game_code, fav_i);
            menu->next_mode = MENU_MODE_BROWSER;
            return;
        }
        if (from_library) {
            if (menu->load.library_disk_path) path_free(menu->load.library_disk_path);
            menu->load.library_disk_path = path_clone(bk->primary_path);
        }
        menu->next_mode = MENU_MODE_LOAD_DISK;
        return;
    }

    if (from_library) {
        /* NOT rom_path directly: menu->browser.entry is never reset to NULL on leaving the
           browser (and pinning a folder requires having visited it at least once), so
           view_load_rom_init's browser.entry branch would silently overwrite rom_path with a
           stale browser path before this one was ever read. library_rom_path is checked (and
           consumed) there BEFORE the browser.entry fallback -- see menu_state.h. */
        if (menu->load.library_rom_path) path_free(menu->load.library_rom_path);
        menu->load.library_rom_path = path_clone(bk->primary_path);
    }
    /* Only the ROM loader should schedule the file transfer. It consumes
       the selected state during init, before turning launch_rom into rom_file. */
    menu->load_pending.launch_rom = direct;
    menu->next_mode = MENU_MODE_LOAD_ROM;
}

/* ====================================================================
   Grid More menu helpers and action implementations
   ==================================================================== */

static void gm_rebuild_history(menu_t *menu) {
    int n = 0;
    for (int i = 0; i < HISTORY_COUNT && n < GM_HIST_MAX; i++) {
        bookkeeping_item_t *item = &menu->bookkeeping.history_items[i];
        if (item->bookkeeping_type == BOOKKEEPING_TYPE_EMPTY || !item->primary_path) continue;
        const char *name = path_last_get(item->primary_path);
        if (!name || !name[0]) continue;
        int len = (int)strlen(name);
        if (len > 4 && name[len - 4] == '.') {
            snprintf(gm_hist_lbuf[n], sizeof(gm_hist_lbuf[n]), "%.*s", len - 4, name);
        } else {
            strncpy(gm_hist_lbuf[n], name, sizeof(gm_hist_lbuf[n]) - 1);
            gm_hist_lbuf[n][sizeof(gm_hist_lbuf[n]) - 1] = '\0';
        }

        hist_idx[n] = i;   /* bookkeeping index for the modal popup */
        n++;
    }
    hist_n = n;   /* real history count for the modal (0 = empty) */

}

/* Find the favorites-array index of grid_more_target (or -1 if not a favorite). Always
   searches the REAL favorites, regardless of which tab is active -- used only for the
   favorites.ini presents_as cache, which has no equivalent on a (read-only) library tab. */
static int gm_target_fav_index(menu_t *menu) {
    if (!grid_more_target) return -1;
    for (int k = 0; k < FAVORITES_COUNT; k++) {
        bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
        if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && f->primary_path &&
            path_are_match(grid_more_target, f->primary_path)) {
            return k;
        }
    }
    return -1;
}

/* Find grid_more_target's index in the ACTIVE tab's items (grid_items), or -1. Unlike
   gm_target_fav_index(), this is the right index for invalidating the tile caches
   (fav_entry_cache/boxart_cache are keyed by position in whichever array is active) --
   using the favorites-index there instead would flush the wrong tile's cache whenever the
   targeted ROM is a favorite but the active tab is a library. */
static int gm_target_grid_index(menu_t *menu) {
    (void)menu;
    if (!grid_more_target) return -1;
    for (int k = 0; k < grid_items_cap; k++) {
        if (grid_items[k].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && grid_items[k].primary_path &&
            path_are_match(grid_more_target, grid_items[k].primary_path)) {
            return k;
        }
    }
    return -1;
}

/* Drop one game's cached info+cover so it re-fetches at once (region/per-game view
   changes affect both the destination_code orientation and the art). */
static void gm_invalidate_one_art(int fav_i, bool keep_info) {
    flow_dirty=true; art_idle=false;
    if (fav_i < 0 || fav_i >= FAVORITES_COUNT) return;
    if (boxart_cache[fav_i]) rspq_wait();
    ui_components_boxart_free(boxart_cache[fav_i]);
    fav_entry_cache[fav_i].art_status = COVER_OK;
    fav_entry_cache[fav_i].retry_frames = 0;
    boxart_cache[fav_i] = NULL;
    fav_entry_cache[fav_i].art_attempted = false;
    fav_entry_cache[fav_i].grid_view_cached = false;
    /* keep_info: a Game-Look view-TYPE change doesn't alter the game code/metadata, so don't force
       a full reload -- that re-reads the disk (disk_info_load, slow SD I/O) for DD games on every
       cycle. Callers that DO change the code/region clear info_loaded themselves. */
    if (!keep_info) fav_entry_cache[fav_i].info_loaded = false;
}

static hub_context_t grid_actions(void) {
    hub_context_t ctx={
        .title=UI("Game","Juego"), .count=1, .entries={
            {UI("Play","Jugar"),UI("You can also press START in the gallery.","También puedes pulsar START en la galería."),HC_PLAY,false},
        }
    };
    if(!grid_hub.empty_library) {
        ctx.entries[ctx.count++]=(hub_action_t){grid_hub.fav ? UI("Remove from favorites","Quitar de favoritos"):UI("Add to favorites","Añadir a favoritos"),
            UI("The game remains on your SD card.","Tu juego se conserva en la tarjeta."),HC_FAV,false};
        if(!grid_hub.disk)
            ctx.entries[ctx.count++]=(hub_action_t){SX_LABEL,SX_HINT,HC_SESSION,true};
        ctx.entries[ctx.count++]=(hub_action_t){UI("Game artwork","Carátulas del juego"),UI("Only change artwork for this game.","Cambia las imágenes solo para este juego."),HC_LOOK,true};
        ctx.entries[ctx.count++]=(hub_action_t){UI("Game options","Opciones del juego"),UI("Save type, cheats and game data.","Guardado, trucos y datos de la ROM."),HC_MORE,true};
    }
    if(grid_hub.empty_library) {
        ctx=(hub_context_t){.title=UI("Library","Biblioteca"),.count=2,.entries={
            {UI("Open in Files","Abrir en Archivos"),grid_hub.missing_folder ?
                UI("Folder missing. Rescan or unpin.","Falta la carpeta. Revisa o desfija.") :
                UI("Open the pinned folder.","Abre la carpeta fijada."),grid_hub.missing_folder?HC_NONE:HC_OPEN_LIB,false},
            {UI("Rescan library","Revisar biblioteca"),UI("Search this folder again.","Busca juegos de nuevo en esta carpeta."),HC_SCAN,false}
        }};
    }
    if(grid_hub.library[0]) ctx.entries[ctx.count++]=(hub_action_t){
        UI("Rename tab","Renombrar pestaña"),
        UI("Only the title changes. L clears it.","Solo cambia el título. L lo vacía."),HC_RENAME_TAB,true};
    if(grid_hub.library[0]) ctx.entries[ctx.count++]=(hub_action_t){
        UI("Unpin library","Desfijar biblioteca"),
        UI("Remove only this tab.","Quita solo la pestaña."),HC_UNPIN,true};
    return ctx;
}

static void gm_close(void) {
    grid_more_active=false;
    grid_more_from_inspect=false;
    if(grid_more_target) { path_free(grid_more_target); grid_more_target=NULL; }
}

static void gm_open(menu_t *menu, bool from_inspect) {
    if(sel_fav<0 || sel_fav>=fav_count) return;
    int fi=fav_indices[sel_fav];
    bookkeeping_item_t *it=&grid_items[fi];
    if(!it->primary_path) return;
    gm_close();
    grid_more_target=path_clone(it->primary_path);
    if(!grid_more_target) return;
    grid_more_active=true;
    grid_more_from_inspect=from_inspect;
    grid_entry_t *e=&fav_entry_cache[fi];
    if(!e->info_loaded) {
        sound_checkpoint();
        load_rom_info_into(e,fi,menu);
        e->info_loaded=true;
    }
    game_meta_t meta={0};
    char title[128], caption[64]="";
    game_display_name(fi,title,sizeof(title));
    if(e->game_code[0] && gm_meta_lookup(menu,e->game_code,e->special,&meta)) {
        const char *date=e->destination_code=='J'?meta.release_jp:e->destination_code=='P'?meta.release_eu:meta.release_us;
        if(!date || !*date) date=meta.release_us;
        if(meta.developer) snprintf(caption,sizeof(caption),"%.28s%s%.4s",meta.developer,date&&*date?" / ":"",date?date:"");
    }
    hub_begin(&grid_hub,false,meta.title&&*meta.title?meta.title:title,caption,e->game_code);
    library_t *lib=library_get(grid_tab-1);
    if(lib) hub_literal(grid_hub.library,sizeof(grid_hub.library),*library_title(lib) ? library_title(lib) : UI("Library","Biblioteca"));
    grid_hub.disk=it->bookkeeping_type==BOOKKEEPING_TYPE_DISK;
    grid_hub.fav=gm_target_fav_index(menu)>=0;
}

static void gm_remember(void) {
    if(gm_reopen_path) path_free(gm_reopen_path);
    gm_reopen_path=grid_more_target;
    grid_more_target=NULL;
    gm_reopen_pending=gm_reopen_path!=NULL;
    gm_close();
    show_inspect=false;
}
void view_grid_invalidate_settings(void) {
    grid_sig_valid=false;
    inspect_fav_i_cached=-1;
    insp_boxart_fav=-1;
}
/* Called while Files owns the menu. A library may have just freed its
   item array. Never render its old slots underneath another view. */
void view_grid_pin_change(int index,bool removed) {
    grid_sig_valid=false;
    if(removed) {
        for(int i=index;i<LIBRARIES_MAX-1;i++) lib_pos[i]=lib_pos[i+1];
        memset(lib_pos+LIBRARIES_MAX-1,0,sizeof(*lib_pos));
        if(grid_tab==index+1) grid_tab=0;
        else if(grid_tab>index+1) grid_tab--;
    } /* The first real folder takes the guide’s slot. */
}
void view_grid_from_browser(int destination) {
    requested_tab=TAB_KEEP;
    requested_grid_action=destination;
    gm_reopen_pending=false;
    if(gm_reopen_path) { path_free(gm_reopen_path); gm_reopen_path=NULL; }
}
void view_grid_from_tab(int id) {
    view_grid_from_browser(HC_NONE);
    requested_tab=id;
}
cover_work_t *view_grid_preview_work(void) {
    return &grid_work.draw;
}

static void gm_hist_launch(menu_t *menu, void *arg) {
    int i = (int)(intptr_t)arg;
    if (i < 0 || i >= HISTORY_COUNT) return;
    bookkeeping_item_t *item = &menu->bookkeeping.history_items[i];
    if (!item->primary_path) return;
    gm_close();
    show_inspect = false;
    menu->load.load_history_id  = i;
    menu->load.load_favorite_id = -1;
    menu->load.load_return_mode = MENU_MODE_GAMES_GRID;
    menu->load.from_grid        = true;
    menu->load_pending.launch_rom = true;
    sound_play_effect(SFX_LAUNCH);
    menu->next_mode = MENU_MODE_LOAD_ROM;
}

/* Open the History modal (Files-style popup). Closes the menu list but keeps the
   target so B reopens the More menu. */
static void gm_open_history(menu_t *menu, void *arg) {
    (void)arg;
    gm_rebuild_history(menu);
    hist_sel = 0; hist_scroll = 0;
    show_history = true;
    grid_more_active = false;
    grid_more_from_inspect = false;
    sound_play_effect(SFX_SETTING);
}

/* Is the history item's ROM currently in the favorites list? */
static bool gm_hist_is_fav(menu_t *menu, int display_row) {
    if (display_row < 0 || display_row >= hist_n) return false;
    path_t *p = menu->bookkeeping.history_items[hist_idx[display_row]].primary_path;
    if (!p) return false;
    for (int k = 0; k < FAVORITES_COUNT; k++) {
        bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
        if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && f->primary_path &&
            path_are_match(p, f->primary_path)) return true;
    }
    return false;
}

/* Drop all cached covers so maybe_background_load re-fetches them with the current
   grid image-view setting — the grid updates live, before the submenu even closes. */
#if defined(__mips__)
#pragma GCC pop_options
#endif
static void gm_invalidate_all_art(void) {
    flow_dirty=true;
    art_window.valid = false;
    rspq_wait();
    for (int i = 0; i < FAVORITES_COUNT; i++) {
        fav_entry_cache[i].art_status = COVER_OK;
        fav_entry_cache[i].retry_frames = 0;
        ui_components_boxart_free(boxart_cache[i]);
        boxart_cache[i] = NULL;
        fav_entry_cache[i].art_attempted = false;
        fav_entry_cache[i].grid_view_cached = false;
    }
}

/* Drop every per-favorite cache (art + info) so the grid fully re-derives from the
   current bookkeeping order. Used after a sort or a clear, where indices shift. */
static void gm_reset_all_caches(menu_t *menu) {
    gm_invalidate_all_art();
    for (int i = 0; i < FAVORITES_COUNT; i++) {
        fav_entry_cache[i].info_loaded = false;
        fav_entry_cache[i].game_code[0] = '\0';
    }
    sel_fav = 0;
    scroll_row = 0;
    refresh_grid(menu);
}

/* ---- Favorites submenu: Sort A-Z + Clear all ---- */

#if defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
static char gm_lc(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c; }
static int gm_name_casecmp(const char *a, const char *b) {
    while (*a && *b) {
        char ca = gm_lc(*a), cb = gm_lc(*b);
        if (ca != cb) return (unsigned char)ca - (unsigned char)cb;
        a++; b++;
    }
    return (unsigned char)gm_lc(*a) - (unsigned char)gm_lc(*b);
}

/* Slot indices (0..2047), rows and display coordinates fit in 16 bits. */
_Static_assert(FAVORITES_COUNT < 32768, "grid index width");

static int gm_sort_cmp(const void *a, const void *b) {
    const gm_sort_ent_t *x = a, *y = b;
    if (x->empty != y->empty) return x->empty - y->empty;   /* empty slots sort last */
    /* Normal "0A-Z" order: a numeric initial (0-9) sorts BEFORE letters; symbols last.
       (first_initial returns an uppercased letter, a digit, or '#'.) */
    char cx = first_initial(x->key), cy = first_initial(y->key);
    int gx = (cx >= '0' && cx <= '9') ? 0 : ((cx >= 'A' && cx <= 'Z') ? 1 : 2);
    int gy = (cy >= '0' && cy <= '9') ? 0 : ((cy >= 'A' && cy <= 'Z') ? 1 : 2);
    if (gx != gy) return gx - gy;
    return gm_name_casecmp(x->key, y->key);
}

/* Resolve a favorite's display name for sorting: DB name (by cached code, caching
   the code if missing), else the ROM header title. */
static void gm_fav_sort_key(menu_t *menu, bookkeeping_item_t *it, char *out, size_t outsz) {
    out[0] = '\0';
    if (!it->primary_path || !path_has_value(it->primary_path)) return;
    /* Cached name for a non-DB game -> no ROM-header re-read on this (or any later) sort. */
    if (it->sort_name[0]) {
        strncpy(out, it->sort_name, outsz - 1); out[outsz - 1] = '\0';
        return;
    }
    if (!it->game_code[0]) {
        if (it->bookkeeping_type == BOOKKEEPING_TYPE_DISK) {
            /* Filename first (explicit code / keyword), else the internal disk id. */
            if (!match_64dd_filename(it->primary_path, it->game_code)) {
                disk_info_t di;
                if (disk_info_load(it->primary_path, &di) == DISK_OK) {
                    memcpy(it->game_code, di.id, 4); it->game_code[4] = '\0';
                }
            }
        } else {
            rom_info_t hi;
            if (rom_info_load_quick(it->primary_path, &hi) == ROM_OK) {
                if(!badges.dir)badge_capture(it,(uint64_t)hi.check_code);
                memcpy(it->game_code, hi.game_code, 4); it->game_code[4] = '\0';
                rom_info_free_meta(&hi);
            }
        }
    }
    remap_64dd_code(it->primary_path, it->game_code);   /* 64DD conversion NDDJ -> real code */
    if (it->game_code[0]) {
        game_meta_t m;
        int sp = game_special_match(path_last_get(it->primary_path));
        if (gm_meta_lookup(menu, it->game_code, sp, &m) && m.title && m.title[0]) {
            strncpy(out, m.title, outsz - 1); out[outsz - 1] = '\0';
            return;
        }
    }
    rom_info_t hi;
    if (rom_info_load_quick(it->primary_path, &hi) == ROM_OK) {
        if(!badges.dir)badge_capture(it,(uint64_t)hi.check_code);
        char t[21]; memcpy(t, hi.title, 20); t[20] = '\0';
        for (int k = 19; k >= 0 && t[k] == ' '; k--) t[k] = '\0';
        strncpy(out, t, outsz - 1); out[outsz - 1] = '\0';
        rom_info_free_meta(&hi);
    }
    if (!out[0]) {                       /* no DB entry + no header title -> use the filename */
        fav_name_from_filename(it->primary_path, out, outsz);
    }
    if (out[0]) {                        /* cache so future re-sorts skip the SD read */
        strncpy(it->sort_name, out, sizeof(it->sort_name) - 1);
        it->sort_name[sizeof(it->sort_name) - 1] = '\0';
    }
}

/* Sort the favorites list alphabetically by display name (case-insensitive),
   empty slots last, then persist. Blocking — run behind the "Working..." box. */
static void gm_run_sort_az(menu_t *menu) {
    /* Belt-and-braces: this always sorts the REAL favorites, never a library tab's
       items, regardless of what UI gating did or didn't prevent reaching here. */
    if (grid_items != menu->bookkeeping.favorite_items) return;
    bookkeeping_t *bk = &menu->bookkeeping;
    /* The sort reuses the native work lanes. Drain queued texture reads,
       and discard the focus key even if the user later cancels the sort. */
    if (grid_decoder()) {
        rspq_wait();
        ui_components_boxart_forget_focus();
    }
    gm_sort_ent_t *gm_sort_ents = grid_work.sort;
    for (int i = 0; i < FAVORITES_COUNT; i++) {
        /* Abort: B held during this (blocking, SD-read-heavy) key derivation bails BEFORE the
           reorder below, so the favorites list is left exactly as it was -- a clean cancel. */
        if ((i & 15) == 0) {
            joypad_poll();
            if (joypad_get_buttons_held(JOYPAD_PORT_1).b) return;
        }
        bookkeeping_item_t *it = &bk->favorite_items[i];
        gm_sort_ents[i].idx   = i;
        gm_sort_ents[i].empty = (it->bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) ? 1 : 0;
        gm_sort_ents[i].key[0] = '\0';
        if (!gm_sort_ents[i].empty) {
            gm_fav_sort_key(menu, it, gm_sort_ents[i].key, sizeof(gm_sort_ents[i].key));
        }
    }
    qsort(gm_sort_ents, FAVORITES_COUNT, sizeof(gm_sort_ent_t), gm_sort_cmp);
    /* Apply the destination->source permutation in cycles. One temporary
       item replaces a permanent second copy of the entire favorites array.
       Mark each visited index as fixed, keeping the sorted keys intact. */
    for (int i = 0; i < FAVORITES_COUNT; ++i) {
        if (gm_sort_ents[i].idx == i) continue;
        bookkeeping_item_t saved = bk->favorite_items[i];
        int dst = i;
        while (gm_sort_ents[dst].idx != i) {
            int src = gm_sort_ents[dst].idx;
            bk->favorite_items[dst] = bk->favorite_items[src];
            gm_sort_ents[dst].idx = dst;
            dst = src;
        }
        bk->favorite_items[dst] = saved;
        gm_sort_ents[dst].idx = dst;
    }
    /* The permutation changes indices only. All sorted keys are still live. */
    for (int i=0; i<FAVORITES_COUNT && !gm_sort_ents[i].empty; ++i)
        bk->favorite_items[i].sort_initial=first_initial(gm_sort_ents[i].key);
    grid_az.ready=false;
    az_letter_ready=true;
    bookkeeping_save_favorites(bk);
}

static void gm_rescan_library(menu_t *menu, void *arg) {
    (void)arg;
    if (grid_tab == 0 || grid_is_placeholder()) return;
    library_t *lib = library_get(grid_tab - 1);
    if (!lib) return;
    gm_close();
    grid_flush_caches();
    lib_scan_tab = grid_tab;
    lib_scan_working = true;
    grid_items=NULL;
    grid_items_cap=fav_count=total_rows=0;
    library_free_items(lib);
    sound_play_effect(SFX_SETTING);
}

/* ====================================================================
   "Game Metadata" register — interrogates, for the selected game, which art
   files actually resolve and from where (baked ROM DFS / SD / custom). Doubles
   as the on-device diagnostic for missing art.
   ==================================================================== */

/* DFS sprite basenames, matched to boxart.c dfs_type_name(). */
static const char *gm_md_type_label[5] = { "Box front", "3D box", "Cart", "3D cart", "Logo" };
static const char *const gm_md_type_es[5] = { "Portada", "Caja 3D", "Cartucho", "Cartucho 3D", "Logo" };
static const char *gm_md_dfs_name[5]   = { "front", "box3d", "cart", "cart3d", "logo" };

/* Does rom:/boxart/<CODE>/<name>.sprite exist? (This is the exact check
   try_dfs_sprite gates on — so the panel reveals whether baked art is reachable.) */
static bool gm_md_rom_exists(const char *code, const char *name) {
    /* Mirror try_dfs_sprite's region fallback: exact region first, then alternates. */
    static const char regions[] = { 'E', 'P', 'J', 'U', 'A', 'X', 'F', 'D', 'I', 'S' };
    char p[64];
    char order[1 + sizeof(regions)]; int no = 0;
    order[no++] = code[3];
    for (size_t i = 0; i < sizeof(regions); i++) if (regions[i] != code[3]) order[no++] = regions[i];
    for (int i = 0; i < no; i++) {
        snprintf(p, sizeof(p), "rom:/boxart/%c%c%c%c/%s.sprite", code[0], code[1], code[2], order[i], name);
        FILE *f = fopen(p, "rb");
        if (f) { fclose(f); return true; }
    }
    return false;
}

/* Does a per-game custom override PNG exist on SD? */
static bool gm_md_custom_exists(menu_t *menu, int type) {
    if (!grid_more_target) return false;
    static const char *suf[5] = { "-front", "-3dbox", "-cart", "-3dcart", "-logo" };
    const char *full = path_get(grid_more_target);
    const char *colon = strchr(full, ':');
    char prefix[16] = "sd:";
    if (colon) { size_t n = (size_t)(colon - full + 1); if (n < sizeof(prefix)) { memcpy(prefix, full, n); prefix[n] = '\0'; } }
    const char *slash = strrchr(full, '/');
    char stem[128]; strncpy(stem, slash ? slash + 1 : full, sizeof(stem) - 1); stem[sizeof(stem) - 1] = '\0';
    char *dot = strrchr(stem, '.'); if (dot) *dot = '\0';
    char cp[256];
    snprintf(cp, sizeof(cp), "%s/menu/n64ever/gameconfigs/%s%s.png", prefix, stem, suf[type]);
    FILE *f = fopen(cp, "rb");
    if (f) { fclose(f); return true; }
    /* Legacy location */
    snprintf(cp, sizeof(cp), "%s/menu/custom/gameconfigs/%s%s.png", prefix, stem, suf[type]);
    f = fopen(cp, "rb");
    if (f) { fclose(f); return true; }
    return false;
}

/* Text-metadata presence, probed once when the panel opens (avoids per-frame I/O). */
static bool md_txt_rom = false;   /* embedded / external .meta text on the ROM */
static bool md_txt_db  = false;   /* SD metadata database entry */
static bool md_txt_cus = false;   /* custom JSON / gameconfigs text */

static bool gm_str_present(const char *s) {
    return s && s[0] && strcmp(s, UI("Not specified", "Sin especificar")) != 0;
}

static void gm_show_metadata(menu_t *menu, void *arg) {
    (void)arg;
    /* Keep grid_more_target alive for the panel's custom-art probe, but close the
       menu list itself. (gm_close frees the target, so don't call it here.) */
    grid_more_active       = false;
    grid_more_from_inspect = false;
    show_metadata          = true;

    /* Probe text-metadata sources once, now. */
    md_txt_rom = md_txt_db = md_txt_cus = false;
    if (sel_fav >= 0 && sel_fav < fav_count) {
        grid_entry_t *e = &fav_entry_cache[fav_indices[sel_fav]];
        md_txt_rom = gm_str_present(grid_title(e));
        game_meta_t m;
        md_txt_db = (e->special >= 0) || game_metadata_get(menu->storage_prefix, e->game_code, &m);
        if (grid_more_target) {
            rom_custom_t c;
            md_txt_cus = rom_custom_load(menu->storage_prefix, path_get(grid_more_target), &c)
                      && (c.field_count > 0 || c.has_description);
        }
    }
    sound_play_effect(SFX_SETTING);
}

static void draw_metadata_panel(menu_t *menu) {
    if (fav_count == 0 || sel_fav < 0 || sel_fav >= fav_count) { show_metadata = false; return; }
    grid_entry_t *e = &fav_entry_cache[fav_indices[sel_fav]];

    int W = 460, H = 366;
    ui_components_dialog_draw(W, H);
    int x0 = DISPLAY_CENTER_X - W / 2;
    int y0 = DISPLAY_CENTER_Y - H / 2;
    int pad = 16;

    char name_buf[64];
    game_display_name(fav_indices[sel_fav], name_buf, sizeof(name_buf));

    rdpq_text_printf(
        &(rdpq_textparms_t){ .style_id = STL_DEFAULT, .width = W - pad * 2, .align = ALIGN_LEFT, .wrap = WRAP_ELLIPSES },
        FNT_DEFAULT, x0 + pad, y0 + pad + 4,
        "%.40s", name_buf);
    rdpq_text_printf(
        &(rdpq_textparms_t){ .style_id = STL_GRAY, .width = W - pad * 2, .align = ALIGN_LEFT },
        FNT_DEFAULT, x0 + pad, y0 + pad + 26,
        UI("code %c%c%c%c   region %s", "código %c%c%c%c   región %s"),
        e->game_code[0], e->game_code[1], e->game_code[2], e->game_code[3],
        e->destination_code ? region_label(e->destination_code) : "?");

    /* ---- Art (per type: baked ROM / custom override) ---- */
    int row_y = y0 + pad + 48;
    for (int t = 0; t < 5; t++) {
        bool rom = gm_md_rom_exists(e->game_code, gm_md_dfs_name[t]);
        bool cus = gm_md_custom_exists(menu, t);
        rdpq_text_printf(
            &(rdpq_textparms_t){ .style_id = STL_DEFAULT, .width = 160, .align = ALIGN_LEFT },
            FNT_DEFAULT, x0 + pad, row_y, "%s", UI(gm_md_type_label[t], gm_md_type_es[t]));
        rdpq_text_printf(
            &(rdpq_textparms_t){ .style_id = rom ? STL_GREEN : STL_GRAY, .width = 110, .align = ALIGN_LEFT },
            FNT_DEFAULT, x0 + pad + 170, row_y, rom ? UI("ROM: yes", "ROM: sí") : "ROM: --");
        rdpq_text_printf(
            &(rdpq_textparms_t){ .style_id = cus ? STL_GREEN : STL_GRAY, .width = 110, .align = ALIGN_LEFT },
            FNT_DEFAULT, x0 + pad + 290, row_y, cus ? UI("Custom: yes", "Propia: sí") : UI("Custom: --", "Propia: --"));
        row_y += 26;
    }

    /* ---- Text metadata sources ---- */
    row_y += 6;
    ui_components_box_draw(x0 + pad, row_y, x0 + W - pad, row_y + 1, RGBA32(0x44, 0x44, 0x44, 0xFF));
    row_y += 22;   /* clear gap so the separator doesn't run through the first row */
    struct { const char *label; bool present; } txt[3] = {
        { UI("ROM text (embedded)", "Texto de la ROM"), md_txt_rom },
        { UI("Database (SD)", "Base de datos (SD)"),       md_txt_db  },
        { UI("Custom text", "Texto propio"),         md_txt_cus },
    };
    for (int t = 0; t < 3; t++) {
        rdpq_text_printf(
            &(rdpq_textparms_t){ .style_id = STL_DEFAULT, .width = 230, .align = ALIGN_LEFT },
            FNT_DEFAULT, x0 + pad, row_y, "%s", txt[t].label);
        rdpq_text_print(
            &(rdpq_textparms_t){ .style_id = txt[t].present ? STL_GREEN : STL_GRAY, .width = 110, .align = ALIGN_LEFT },
            FNT_DEFAULT, x0 + pad + 250, row_y, txt[t].present ? "yes" : "--");
        row_y += 26;
    }

    rdpq_text_print(
        &(rdpq_textparms_t){ .style_id = STL_GRAY, .width = W - pad * 2, .align = ALIGN_CENTER },
        FNT_DEFAULT, x0 + pad, y0 + H - pad, UI("B: Back", "B: Volver"));
}

/* History modal: a left-weighted list popup (like Files) with launch + fav star. */
#define HISTP_W   (DISPLAY_WIDTH * 2 / 3)
#define HISTP_LH  22
#define HISTP_PAD 14
static void draw_history_panel(menu_t *menu) {
    if (hist_sel < 0) hist_sel = 0;
    if (hist_n > 0 && hist_sel >= hist_n) hist_sel = hist_n - 1;
    if (hist_scroll > hist_sel) hist_scroll = hist_sel;
    if (hist_scroll < hist_sel - GM_HIST_VIS + 1) hist_scroll = hist_sel - GM_HIST_VIS + 1;
    if (hist_scroll < 0) hist_scroll = 0;

    int box_h = GM_HIST_VIS * HISTP_LH + HISTP_PAD * 2;
    ui_components_dialog_draw(HISTP_W, box_h);
    int x0 = DISPLAY_CENTER_X - HISTP_W / 2;
    int y0 = DISPLAY_CENTER_Y - box_h / 2;
    int rx = x0 + HISTP_PAD, rw = HISTP_W - HISTP_PAD * 2;

    if (hist_n <= 0) {
        rdpq_text_print(&(rdpq_textparms_t){ .style_id = STL_GRAY, .width = rw, .align = ALIGN_LEFT },
            FNT_DEFAULT, rx, y0 + HISTP_PAD + HISTP_LH - 4, UI("No history", "Sin historial"));
    } else {
        int sel_row = hist_sel - hist_scroll;
        if (sel_row >= 0 && sel_row < GM_HIST_VIS) {
            int hl_y = y0 + HISTP_PAD + sel_row * HISTP_LH;
            ui_components_box_draw(x0 + 1, hl_y, x0 + HISTP_W - 1, hl_y + HISTP_LH, CONTEXT_MENU_HIGHLIGHT_COLOR);
        }
        for (int i = 0; i < GM_HIST_VIS; i++) {
            int ri = hist_scroll + i;
            if (ri >= hist_n) break;
            int row_top = y0 + HISTP_PAD + i * HISTP_LH;
            rdpq_text_printf(
                &(rdpq_textparms_t){ .style_id = STL_DEFAULT, .width = rw - 16, .height = HISTP_LH,
                                     .align = ALIGN_LEFT, .valign = VALIGN_CENTER, .wrap = WRAP_ELLIPSES },
                FNT_DEFAULT, rx, row_top, "%s", gm_hist_lbuf[ri]);
            if (gm_hist_is_fav(menu, ri)) {
                rdpq_text_print(
                    &(rdpq_textparms_t){ .style_id = STL_YELLOW, .width = rw, .height = HISTP_LH,
                                         .align = ALIGN_RIGHT, .valign = VALIGN_CENTER },
                    FNT_DEFAULT, rx, row_top, "*");
            }
        }
    }
    rdpq_text_print(
        &(rdpq_textparms_t){ .style_id = STL_DEFAULT, .width = HISTP_W, .align = ALIGN_CENTER },
        FNT_DEFAULT, x0, y0 + box_h + 16, UI("A: Launch   B: Fav (hold)", "A: Jugar   B: Fav. (mant.)"));
}

/* ------------------------------------------------------------------ */
/* ---------------- Screensaver helpers ---------------- */

static ss_input_t ss_read_input(void) {
    ss_input_t in = ss_input_empty();
    joypad_buttons_t lr = {0};
    lr.l = 1;
    lr.r = 1;
    JOYPAD_PORT_FOREACH(port) {
        if (!joypad_is_connected(port)) continue;
        joypad_buttons_t current = joypad_get_buttons(port);
        joypad_buttons_t pressed = joypad_get_buttons_pressed(port);
        bool directional = joypad_get_direction(port, JOYPAD_2D_ANY) != JOYPAD_8WAY_NONE;
        ss_input_add(&in, port, current.raw, pressed.raw, directional, lr.raw);
    }
    return in;
}

bool view_grid_input_active(void) {
    return ss_read_input().any;
}

/* Do not enter over an active dialog, a move or a scan/sort. */
static int picker;
#if defined(__mips__)
#pragma GCC pop_options
#endif
static bool ss_plain_grid(void) {
    return !picker && !surprise && !temp_order && !splash_active && !fav_working && !lib_scan_working &&
           !show_inspect && !show_history && !show_metadata && !grid_more_active &&
           !show_confirm_remove && !show_confirm_sort && !show_confirm_clear &&
           !show_confirm_autosort && !move_mode;
}
bool view_grid_paging(void) {
    return !ss_active && fav_count>0 && ss_plain_grid();
}

/* A compact catalog of exact, existing integrated sprites is generated by
   Makefile from the baked artwork files. No directory probing or SD fallback. */
static int ss_code_key(const char *code) {
    int key = 0;
    for (int i = 0; i < 3; i++) {
        unsigned char c = (unsigned char)code[i];
        if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
        int v = c >= '0' && c <= '9' ? c - '0' :
                c >= 'A' && c <= 'Z' ? c - 'A' + 10 : -1;
        if (v < 0) return -1;
        key = key * 36 + v;
    }
    return key;
}

static bool ss_load_index(menu_t *menu) {
    if (ss_index_unavailable) return false;
    FILE *f = fopen(SS_INDEX_PATH, "rb");
    if (!f) { ss_index_unavailable = true; return false; }
    char magic[4];
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    long bytes = ftell(f);
    if (bytes < 4 || (bytes - 4) % 5 || (bytes - 4) / 5 > SS_INDEX_LIMIT ||
        fseek(f, 0, SEEK_SET) != 0 || fread(magic, 1, 4, f) != 4 ||
        memcmp(magic, "SS01", 4) != 0) {
        fclose(f); ss_index_unavailable = true; return false;
    }
    int count = (int)((bytes - 4) / 5);
    if (!count) { fclose(f); ss_index_unavailable = true; return false; }
    ss_art_entry_t *index = malloc((size_t)count * sizeof(*index));
    if (!index) { fclose(f); return false; }
    bool ok = fread(index, sizeof(*index), (size_t)count, f) == (size_t)count;
    fclose(f);
    if (!ok) { free(index); return false; }

    /* Optional favorites-only filter uses the cached ROM code, never a ROM
       header/INI read. 36^3 possible base codes need only 5832 bytes. */
    unsigned char *favorite_codes = NULL;
    bool restrict_favorites = false;
    if (menu->settings.screensaver_favorites_only) {
        for (int i = 0; i < FAVORITES_COUNT; i++) {
            if (menu->bookkeeping.favorite_items[i].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY) {
                restrict_favorites = true; break;
            }
        }
        if (restrict_favorites) {
            favorite_codes = calloc((36 * 36 * 36 + 7) / 8, 1);
            if (!favorite_codes) { free(index); return false; }
            for (int i = 0; i < FAVORITES_COUNT; i++) {
                const bookkeeping_item_t *it = &menu->bookkeeping.favorite_items[i];
                if (it->bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) continue;
                int k = ss_code_key(it->game_code);
                if (k >= 0) favorite_codes[k >> 3] |= (unsigned char)(1u << (k & 7));
            }
        }
    }

    int kept = 0;
    for (int i = 0; i < count; i++) {
        int key = ss_code_key(index[i].code);
        if (key < 0 || ss_code_key(index[i].code + 1) < 0) continue;
        if (index[i].type != SS_BOX && index[i].type != SS_CART) continue;
        if (favorite_codes && !(favorite_codes[key >> 3] & (1u << (key & 7)))) continue;
        index[kept++] = index[i];
    }
    free(favorite_codes);
    if (!kept) { free(index); return false; }

    /* Partition the filtered catalog in place. If a favorite has no 3D
       cart or box it cannot leak a front, back, logo or unrelated game. */
    int boxes = 0;
    for (int i = 0; i < kept; i++) {
        if (index[i].type == SS_BOX) {
            ss_art_entry_t temp = index[boxes];
            index[boxes++] = index[i];
            index[i] = temp;
        }
    }
    ss_art_entry_t *small = realloc(index, (size_t)kept * sizeof(*index));
    ss_index = small ? small : index;
    ss_index_count = kept;
    ss_box_count = boxes;
    return true;
}

/* The grid is idle during the marquee. After the RDP has finished its
   previous reads, the gallery's two native decode lanes alone guarantee
   a box and a cart, even if the remaining heap is fragmented. Add more
   pictures column by column while preserving room for UI and file I/O. */
static void ss_prepare_tiles(int budget) {
    rspq_wait();
    ui_components_boxart_forget_focus();
    int available[2] = {ss_box_count, ss_index_count - ss_box_count};
    int used[SS_ROWS] = {0};
    void *guard = malloc(grid_decoder() ? 48 * 1024 : 128 * 1024);
    bool extra = guard != NULL;
    for (int c = 0; c < SS_COLS; c++) {
        for (int r = 0; r < SS_ROWS; r++) {
            int group = r == 1;
            if (!available[group] || ss_pool_count >= budget) continue;
            cover_scratch_t *storage = NULL;
            if (ss_pool_count == 0) storage = &grid_work.draw.next;
            else if (ss_pool_count == 1) storage = &grid_work.draw.focus;
            else if (extra) {
                storage = memalign(64, sizeof(*storage));
                if (!storage) extra = false;
            }
            if (!storage) continue;
            ss_picture_t *pic = &ss_pool[ss_pool_count++];
            pic->storage = storage;
            pic->kind = group ? SS_CART : SS_BOX;
            ss_cells[r][used[r]++] = pic;
            available[group]--;
        }
    }
    free(guard);
    for (int r = 0; r < SS_ROWS; r++) {
        ss_off[r] = (float)r * SS_CELL_W / SS_ROWS;
        /* Short favorites lists or low RAM: fill only with this format.
           If the filter removed a whole type its row stays empty. */
        int source = (!used[r] && r == 2) ? 0 : r;
        if (!used[source]) continue;
        for (int c = used[r]; c < SS_COLS; c++)
            ss_cells[r][c] = ss_cells[source][c % used[source]];
    }
}

/* Pick a different game if possible, then a different regional sprite.
   A bounded scan also handles a catalog with a single eligible favorite. */
static const ss_art_entry_t *ss_pick(char kind) {
    int first = kind == SS_CART ? ss_box_count : 0;
    int count = kind == SS_CART ? ss_index_count - ss_box_count : ss_box_count;
    if (!count) return NULL;
    ss_rng = ss_rng * 1103515245u + 12345u;
    int start = (int)((ss_rng >> 9) % (uint32_t)count);
    const ss_art_entry_t *alternate = NULL;
    for (int i = 0; i < count; i++) {
        const ss_art_entry_t *choice = &ss_index[first + (start + i) % count];
        bool seen = false, exact = false;
        for (int k = 0; k < ss_pool_count; k++) {
            const ss_art_entry_t *old = ss_pool[k].art;
            if (!old || old->type != kind) continue;
            if (old == choice) { exact = true; break; }
            if (memcmp(old->code, choice->code, 3) == 0) seen = true;
        }
        if (exact) continue;
        if (!seen) return choice;
        if (!alternate) alternate = choice;
    }
    return alternate;
}

static void ss_free_resources(void) {
    if (ss_pool_count) rspq_wait();
    for (int i = 0; i < ss_pool_count; i++) {
        cover_scratch_t *storage = ss_pool[i].storage;
        if (storage != &grid_work.draw.next && storage != &grid_work.draw.focus)
            free(storage);
        ss_pool[i] = (ss_picture_t){0};
    }
    memset(ss_cells, 0, sizeof(ss_cells));
    ss_pool_count = 0;
    free(ss_index);
    ss_index = NULL;
    ss_index_count = ss_box_count = 0;
    ss_next_load_ms = 0;
    ss_manual_port = -1;
}

/* Enforce the separate marquee budget when entering it. Preserve the current
   page where possible; parked Favorites must be considered even when the
   + Library view has fav_count == 0. Cancel pending gallery PNG reads. */
static int ss_reclaim_gallery(int shared_cap, int tile_slots) {
    bool keep[FAVORITES_COUNT] = {0};
    int selected = -1;
    if (favorites_cache_parked) {
        uint32_t recent = 0;
        for (int i = 0; i < FAVORITES_COUNT; i++)
            if (boxart_cache[i] && fav_entry_cache[i].art_last_visible > recent)
                recent = fav_entry_cache[i].art_last_visible;
        for (int i = 0; i < FAVORITES_COUNT; i++)
            keep[i] = recent && fav_entry_cache[i].art_last_visible == recent;
    } else {
        int first = scroll_row, last = visible_last_row();
        if (sel_fav >= 0 && sel_fav < fav_count) selected = fav_indices[sel_fav];
        for (int gi = 0; gi < fav_count; gi++)
            if (row_of[gi] >= first && row_of[gi] <= last) keep[fav_indices[gi]] = true;
    }

    /* Previous frame may still be reading any of these textures. */
    rspq_wait();
    gm_free_inspect_boxart();
    int retained = 0;
    for (int i = 0; i < FAVORITES_COUNT; i++) {
        if (!boxart_cache[i]) continue;
        if (grid_decoder() || !keep[i] || boxart_cache[i]->loading || !boxart_cache[i]->image) {
            ui_components_boxart_free(boxart_cache[i]);
            boxart_cache[i] = NULL;
            fav_entry_cache[i].art_attempted = false;
        } else retained++;
    }
    /* Make room for the marquee inside the combined 24/48 picture cap. */
    while (retained > shared_cap - tile_slots ||
           (retained > 1 && !grid_decoder() && !art_can_fit())) {
        int victim = -1;
        for (int i = 0; i < FAVORITES_COUNT; i++) {
            if (!boxart_cache[i] || i == selected) continue;
            if (victim < 0 || fav_entry_cache[i].art_last_visible <
                              fav_entry_cache[victim].art_last_visible) victim = i;
        }
        if (victim < 0) break;
        ui_components_boxart_free(boxart_cache[victim]);
        boxart_cache[victim] = NULL;
        fav_entry_cache[victim].art_attempted = false;
        retained--;
    }
    return retained;
}

static bool ss_activate(menu_t *menu, int manual_port) {
    if (ss_active) return true;
    ss_free_resources();  /* never discard pointers without releasing them */
    /* No integrated images (e.g. LITE) => no automatic/manual saver, and
       the Menu Information screen simply has a static background. */
    if (grid_decoder() && !ss_index_unavailable) {
        /* The marquee uses full original sprites. Reclaim screen copies
           before the index, retaining the per-game IDs and INI decisions. */
        view_grid_release_boxart();
    }
    if (!ss_load_index(menu)) return false;

    int shared_cap = grid_decoder() ? COVER_SLOT_COUNT : 48;
    int retained = ss_reclaim_gallery(shared_cap, SS_MAX_TILES);
    ss_prepare_tiles(shared_cap - retained);
    if (!ss_pool_count) { ss_free_resources(); return false; }
    ss_saved_sel = sel_fav;
    ss_saved_scroll = scroll_row;
    ss_rng ^= ((uint32_t)get_ticks() | 1u);
    ss_last_ms=(uint32_t)get_ticks_ms();
    ss_manual_port = manual_port;
    ss_active = true;
    ss_timer_reset(&ss_timer);
    debugf("[SCREENSAVER] %d 3D boxes, %d 3D carts, %d retained covers, %d native buffers\n",
           ss_box_count, ss_index_count - ss_box_count, retained, ss_pool_count);
    return true;
}

static void ss_deactivate(void) {
    ss_free_resources();
    if (ss_saved_sel >= 0 && ss_saved_sel < fav_count) sel_fav = ss_saved_sel;
    scroll_row = ss_saved_scroll;
    if (total_rows > 0 && scroll_row > total_rows - 1) scroll_row = total_rows - 1;
    if (scroll_row < 0) scroll_row = 0;
    ss_active = false;
    ss_timer_reset(&ss_timer);
    ss_saved_sel = -1;
    ensure_visible();
}

/* Rotate references, never the owning buffers. Recycle at most one
   off-screen original per frame. A shared picture may still be visible
   elsewhere, so leave it intact and just move the reference. */
static void ss_step(menu_t *menu) {
    (void)menu;
    uint64_t now=get_ticks_ms();
    uint32_t elapsed=(uint32_t)now-ss_last_ms;
    ss_last_ms=(uint32_t)now;
    float advance=(elapsed>100u?100u:elapsed)*SS_PX_PER_MS;
    ss_picture_t *replace = NULL;
    for (int r = 0; r < SS_ROWS; r++) {
        ss_off[r] += advance;
        if (ss_off[r] < SS_CELL_W) continue;
        ss_off[r] -= SS_CELL_W;
        ss_picture_t **row = ss_cells[r];
        int out = r == 1 ? SS_COLS - 1 : 0;
        ss_picture_t *old = row[out];
        if (r == 1) memmove(row + 1, row, (SS_COLS - 1) * sizeof(*row));
        else memmove(row, row + 1, (SS_COLS - 1) * sizeof(*row));
        row[SS_COLS - 1 - out] = old;
        if (!old || replace) continue;
        int refs = 0;
        for (int y = 0; y < SS_ROWS; y++)
            for (int x = 0; x < SS_COLS; x++) refs += ss_cells[y][x] == old;
        if (refs == 1) replace = old;
        else {
            /* When every picture is shared, rotating the same six aliases
               forever would prevent any new game from entering the row.
               Repeat the penultimate picture at the off-screen edge so the
               last copy of an older one can leave on a later rotation. */
            row[SS_COLS - 1 - out] = row[r == 1 ? 2 : SS_COLS - 3];
        }
    }

    if (now < ss_next_load_ms) return;
    for (int i = 0; i < ss_pool_count; i++) {
        if (!ss_pool[i].art) { replace = &ss_pool[i]; break; }
    }
    if (!replace || !sound_before_art()) return;
    const ss_art_entry_t *art = ss_pick(replace->kind);
    if (!art) return; /* All eligible originals are already on screen. */
    if (replace->art) rspq_wait();
    file_image_type_t type = art->type == SS_CART ? IMAGE_GAMEPAK_3D : IMAGE_BOXART_3D;
    bool ok = ui_components_boxart_load_baked(art->code, type, replace->storage, &replace->image);
    replace->art = ok ? art : NULL;
    ss_next_load_ms = ok ? 0 : get_ticks_ms() + SS_RETRY_MS;
}

/* The fallback is always resident. Looking up headers for an off-screen
   initial would stall the first jump on a large set of uncached favorites. */
static char az_initial(menu_t *menu, int gi) {
    (void)menu;
    int fi=fav_indices[gi];
    const bookkeeping_item_t *it=&grid_items[fi];
    if(temp_order) {
        char label[48];
        grid_display_title(fi,label,sizeof(label));
        return first_initial(label);
    }
    if(it->sort_initial)return it->sort_initial;
    game_meta_t m;
    if(it->game_code[0] && game_metadata_db_lookup(it->game_code,&m) && m.title && *m.title)
        return first_initial(m.title);
    return first_initial(it->primary_path?path_last_get(it->primary_path):NULL);
}

static int az_jump(menu_t *menu,int dir) {
    if(!grid_az.ready) {
        grid_az=(az_index_t){0};
        for(int i=0;i<fav_count;i++){
            az_record(&grid_az,az_initial(menu,i),i);
            if((i&63)==63)sound_checkpoint();
        }
        grid_az.ready=true;
    }
    return az_target(&grid_az,az_initial(menu,sel_fav),sel_fav,dir);
}

/* The previous page can contain a different number of rows in Large mode. */
static int page_above(int top) {
    int h=GRID_Y1-G_PADY-TILE_AREA_Y0;
    int i=top;
    while(i>0 && row_h[i-1]<=h) {
        h-=row_h[--i]+G_GAP;
    }
    return i;
}

/* Move the viewport as a unit. Retain the requested horizontal centre and
   row offset across a short final page, so reversing the jump restores both. */
static void page_jump(int dir) {
    if(page_slot!=sel_fav || page_top!=scroll_row) {
        page_offset=row_of[sel_fav]-scroll_row;
        page_center=grid_pos[sel_fav].x+cell_w(sel_fav)/2;
    }
    int last=visible_last_row(),target;
    if(dir>0 && last+1<total_rows) {
        scroll_row=last+1;
        last=visible_last_row();
        target=scroll_row+page_offset;
        if(target>last) target=last;
    } else if(dir<0 && scroll_row>0) {
        scroll_row=page_above(scroll_row);
        last=visible_last_row();
        target=scroll_row+page_offset;
        if(target>last) target=last;
    } else {
        target=dir>0?last:0;
        if(row_of[sel_fav]==target) return;
        page_offset=target-scroll_row;
    }
    int t=nearest_in_row(target,page_center);
    if(t>=0) sel_fav=t;
    page_slot=sel_fav;
    page_top=scroll_row;
}

static void jump_group(menu_t *menu,int dir) {
    page_slot=-1;
    int t=letter_mode(menu)?az_jump(menu,dir):(dir>0?fav_count-1:0);
    if(t==sel_fav) return;
    sel_fav=t;
    int last_top=page_above(total_rows);
    scroll_row=row_of[t]<last_top?row_of[t]:last_top;
    ensure_visible();
    if(letter_mode(menu)) {
        jump_letter=az_initial(menu,t);
        jump_tick=get_ticks_ms();
        jump_selection=t;
    }
}

static void draw_letter_jump(void) {
    if(!jump_letter) return;
    if(sel_fav!=jump_selection || (uint32_t)(get_ticks_ms()-jump_tick)>=1000u) {
        jump_letter=0;
        return;
    }
    char text[32];
    snprintf(text,sizeof(text),"%c · %d/%d",jump_letter,sel_fav+1,fav_count);
    int x=DISPLAY_CENTER_X-77,y=(SHELF_TOP+SHELF_BOTTOM)/2;
    ui_components_box_draw(x,y-17,x+154,y+17,shelf->focus);
    ui_components_box_draw(x+2,y-15,x+152,y+15,shelf->panel);
    shelf_label(x+3,y,148,ALIGN_CENTER,STL_YELLOW,text);
}

/* Greeting opt-in /Favorites import — state shared by process()/draw(); the scan/step/
   finish/popup helpers are defined further down (after draw()). Replaces the old
   every-boot auto-scan: enumeration only runs when the user presses START on the greeting. */
static bool     gs_can_scan   = false;  /* importable folder present -> greeting offers START to import */
static char     gs_folder[16] = "";     /* "Favorites" / "Favourites" (label) */
static bool     gs_pending    = false;  /* user chose to import */
static bool     gs_working    = false;  /* popup is up */
static bool     gs_scanned    = false;  /* enumeration done */
static path_t **gs_roms       = NULL;   /* enumerated ROM paths */
static int      gs_total      = 0;
static int      gs_done       = 0;
static void gs_scan(menu_t *menu);
static void gs_step(menu_t *menu, int chunk);
static void gs_finish(menu_t *menu);
static void gs_popup_draw(void);

/* Swallow the entire press, including auto-repeat and the release frame. */
static bool consume_intro_input(menu_t *menu) {
    if (!menu->intro_wait_release) return false;
    menu->intro_wait_release = view_grid_input_active();
    ss_timer_reset(&ss_timer);
    return true;
}

static void process_empty_grid(menu_t *menu) {
    /* The /Favorites-folder greeting/import is Favorites-only -- a library tab has no
       equivalent "well-known folder" to offer, it's just empty until pinned ROMs show up. */
    if (grid_tab == 0) {
        /* Greeting "Scan SD:/Favorites" import — incremental so the popup animates.
           Frame 1: show the box. Frame 2: enumerate. Then a few ROMs per frame. */
        if (gs_pending) {
            if (!gs_working) { gs_working = true; return; }   /* draw the box first */
            if (!gs_scanned) { gs_scan(menu); return; }        /* draw 0% before mutating */
            gs_step(menu, 8);
            if (gs_done >= gs_total) gs_finish(menu);
            return;
        }
        /* Keep Z predictable even if an import directory exists.
           START is the only explicit bulk import. Never write on a read error. */
        if (!bookkeeping_favorites_unavailable()) {
            if (menu->actions.enter) {
                settings_toggle_language(&menu->settings);

                sound_play_effect(SFX_SETTING);
                return;
            }
            if (gs_can_scan && !gs_scanned && menu->actions.settings) {
                gs_pending = true;
                sound_play_effect(SFX_SETTING);
                return;
            }
        }
    }
    library_t *lib=library_get(grid_tab-1);
    if (menu->actions.options && lib) {
        gm_close();
        hub_begin(&grid_hub,false,library_title(lib),NULL,NULL);
        hub_literal(grid_hub.library,sizeof(grid_hub.library),*library_title(lib) ? library_title(lib) : UI("Library","Biblioteca"));
        grid_hub.empty_library=true;
        grid_hub.missing_folder=!directory_exists(path_get(lib->path));
        if(grid_hub.missing_folder) grid_hub.row[H_GAME]=1;
        grid_more_active=true;
        sound_play_effect(SFX_ENTER);
        return;
    }
    if (menu->actions.options || (grid_is_placeholder() && menu->actions.enter)) {
        view_browser_open_tab(menu);
        sound_play_effect(SFX_CURSOR);
    }
}

/* The browser can request the same grid actions without taking a pointer
 * into its file list across a view transition. */
#if defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
#include "refresh.inc"
static void grid_collection_action(menu_t *menu,int cmd) {
    if(cmd==HC_REFRESH) { refresh_begin(menu); return; }
    if(cmd==HC_HISTORY) { history_from_sd=true; gm_open_history(menu,NULL); return; }
    bool lib=cmd==HC_LIBRARY || cmd==HC_SCAN;
    int to=lib ? (grid_tab>0 && !grid_is_placeholder()?grid_tab:1) : 0;
    if(cmd==HC_ADD_TAB) to=library_count()?library_count():1;
    if(grid_tab!=to) grid_switch_to(menu,to);
    if(cmd==HC_SCAN && !lib_scan_working) gm_rescan_library(menu,NULL);
    if(cmd==HC_AUTO) {
        menu->settings.always_sort_az=!menu->settings.always_sort_az;
        settings_save(&menu->settings);
        if(!menu->settings.always_sort_az) return;
    }
    if(cmd==HC_SORT || cmd==HC_AUTO) {
        if(fav_count>1 && grid_items==menu->bookkeeping.favorite_items) {
            fav_working=true;
            fav_working_phase=0;
        }
    }
}

#if defined(__mips__)
#pragma GCC pop_options
#endif
#include "discovery.inc"

#if defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
static void grid_panel_input(menu_t *menu) {
    hub_context_t ctx=grid_actions();
    hub_cmd_t command=hub_input(&grid_hub,menu,&ctx,grid_more_target);
    /* Clearing History frees the paths that back this gallery. Drop the
       context and cached indices before using a stale selection. */
    if(grid_tab==HISTORY_TAB_ID && (!menu->settings.folders.history ||
           (fav_count && menu->bookkeeping.history_items[0].bookkeeping_type==BOOKKEEPING_TYPE_EMPTY))) {
        hub_leave(&grid_hub,menu); gm_close(); show_inspect=false;
        grid_switch_to(menu,menu->settings.folders.history?HISTORY_TAB_ID:0);
        return;
    }
    if(command==HC_NONE) return;
    int fi=gm_target_grid_index(menu);
    switch(command) {
    case HC_NONE: return;
    case HC_FIND: case HC_DICE: case HC_TEMP: case HC_UNDO: case HC_AUDIT: case HC_STATS:
        picker_begin(menu,command);
        return;
    case HC_CLOSE:
        hub_leave(&grid_hub,menu); gm_close(); return;
    case HC_OPEN_LIB: {
        library_t *lib=library_get(grid_tab-1);
        if(!lib || !directory_exists(path_get(lib->path))) {
            grid_hub.missing_folder=true;
            return;
        }
        path_t *folder=path_clone(lib->path);
        if(!folder) return;
        hub_leave(&grid_hub,menu);
        gm_close();
        view_browser_open_path(menu,folder);
        return;
    }
    case HC_RENAME_TAB:
        hub_leave(&grid_hub,menu);
        gm_close();
        view_edit_library_title(menu,grid_tab-1);
        return;
    case HC_UNPIN: {
        int index=grid_tab-1;
        if(!library_get(index)) return;
        hub_leave(&grid_hub,menu);
        gm_close();
        show_inspect=false;
        inspect_cancel(&inspect_intro);
        /* Detach the active grid and its caches before releasing library items. */
        grid_switch_to(menu,0);
        if(library_remove(index)) view_grid_pin_change(index,true);
        else {
            menu->error_return_mode=MENU_MODE_GAMES_GRID;
            menu_show_error(menu,UI("Could not save library tabs.","No se pudieron guardar las bibliotecas."));
        }
        return;
    }
    case HC_LOCAL: {
        int f=gm_target_fav_index(menu);
        if(f>=0 && menu->bookkeeping.favorite_items[f].presents_as!=grid_hub.region) {
            menu->bookkeeping.favorite_items[f].presents_as=grid_hub.region;
            bookkeeping_save_favorites(&menu->bookkeeping);
        }
        if(fi>=0) {
            grid_items[fi].presents_as=grid_hub.region;
            gm_invalidate_one_art(fi,false);
        }
        inspect_fav_i_cached=-1; insp_boxart_fav=-1;
        break;
    }
    case HC_LAYOUT:
        grid_sq=menu->settings.grid_square_tiles;
        grid_large=menu->settings.grid_large_tiles;
        grid_caption_favs=menu->settings.grid_show_captions_favorites;
        gv_is_box=is_box_view(menu->settings.image_view_grid);
        gm_invalidate_all_art();
        for(int i=0;i<FAVORITES_COUNT;i++) fav_entry_cache[i].info_loaded=false;
        /* fall through */
    case HC_UI:
        flow_dirty=true;
        inspect_fav_i_cached=-1; insp_boxart_fav=-1;
        memset(caption_h_cached,0,sizeof(caption_h_cached));
        break;
    case HC_FAV: {
        memset(library_mark,0,sizeof(library_mark));
        int f=gm_target_fav_index(menu);
        if(grid_tab) {
            if(fi<0 || !bookkeeping_library_toggle(&menu->bookkeeping,&grid_items[fi],f)) {
                menu_show_error(menu,UI("Check Favorites and available space.","Comprueba Favoritos y el espacio disponible."));
                break;
            }
        } else if(f>=0) {
            cache_compact_after_remove(f);
            bookkeeping_favorite_remove(&menu->bookkeeping,f);
        } else if(fi>=0) {
            bookkeeping_item_t *it=&grid_items[fi];
            bookkeeping_favorite_add(&menu->bookkeeping,it->primary_path,it->secondary_path,it->bookkeeping_type);
        }
        rumble_favorite();
        if(!grid_tab) {
            gm_close(); show_inspect=false; refresh_grid(menu);
            grid_note_signature(menu);
        } else grid_hub.fav=gm_target_fav_index(menu)>=0;
        break;
    }
    case HC_CLEAR:
        memset(library_mark,0,sizeof(library_mark));
        gm_close(); show_inspect=false;
        gm_reset_all_caches(menu); grid_note_signature(menu);
        break;
    case HC_META: if(fi>=0) gm_show_metadata(menu,NULL); break;
    case HC_SAVE: case HC_TV: case HC_CHEATS: case HC_SESSION:
    case HC_PLAY: case HC_ROM:
        if(fi<0 || sel_fav<0 || sel_fav>=fav_count || fav_indices[sel_fav]!=fi) {
            gm_close(); show_inspect=false; sound_play_effect(SFX_ERROR); return;
        }
        if(command!=HC_PLAY) {
            view_load_rom_option(command);
            gm_remember();
            menu->load.load_return_mode=MENU_MODE_GAMES_GRID;
            menu->load.from_grid=true;
        } else { gm_close(); show_inspect=false; }
        sound_play_effect(command==HC_PLAY?SFX_LAUNCH:SFX_SETTING);
        launch_favorite(menu,fi,command==HC_PLAY);
        break;
    case HC_HISTORY: history_from_sd=false; gm_open_history(menu,NULL); break;
    case HC_BROWSER:
        gm_remember(); view_browser_open_popup(menu); sound_play_effect(SFX_ENTER); break;
    case HC_EXTERNAL:
        gm_remember(); menu->load.load_return_mode=MENU_MODE_GAMES_GRID;
        menu->next_mode=grid_hub.mode; sound_play_effect(SFX_SETTING); break;
    case HC_REFRESH:
        hub_leave(&grid_hub,menu);
        grid_collection_action(menu,command);
        sound_play_effect(SFX_ENTER);
        break;
    case HC_LIBRARY: case HC_FAVORITES: case HC_SCAN: case HC_AUTO: case HC_SORT:
        gm_close(); show_inspect=false;
        grid_collection_action(menu,command);
        sound_play_effect(SFX_ENTER); break;
    default: break;
    }
}

#if defined(__mips__)
#pragma GCC pop_options
#endif
static bool grid_game_exists(menu_t *menu,path_t *path) {
    file_presence_t state=path_has_value(path)?file_presence(path_get(path)):FILE_PRESENCE_UNKNOWN;
    if(state==FILE_PRESENCE_PRESENT) return true;
    menu->error_return_mode=MENU_MODE_GAMES_GRID;
    menu_show_error(menu,state==FILE_PRESENCE_ABSENT?GAME_ABSENT_HINT:
        UI("Cannot read game. Check SD card.","No se puede leer el juego. Revisa la SD."));
    return false;
}

static void process(menu_t *menu) {
    if(view_library_editor_active()) {
        view_library_editor_input(menu);
        ss_timer_reset(&ss_timer);
        return;
    }
    current_flow();
    if(picker) { picker_process(menu); ss_timer_reset(&ss_timer); return; }
    if(show_inspect && cards && cards->open) {
        ss_timer_reset(&ss_timer);
        bool held=false,a=false,start=false,cancel=false;
        JOYPAD_PORT_FOREACH(port) {
            joypad_buttons_t b=joypad_get_buttons(port);
            held|=b.c_left;a|=b.a;start|=b.start;cancel|=b.b || b.z;
        }
        /* Release both buttons on every controller before accepting a new
           press. Cancellation wins even if A masked B in actions_update. */
        if(cards->confirm) {
            if(cancel || menu->actions.back || menu->actions.options) {
                cards->confirm=false;
                sound_play_effect(SFX_GRID_BACK);
            } else if(!a && !start && !held && !menu->actions.enter && !menu->actions.settings) {
                cards->armed=true;
            } else if(cards->armed && !held && !(a && start) && (menu->actions.enter!=menu->actions.settings)) {
                cards->confirm=false;
                if(sel_fav<0 || sel_fav>=fav_count || inspect_fav_i_cached!=fav_indices[sel_fav] ||
                   !card_delete_selected()) {
                    cards->error=true;
                    sound_play_effect(SFX_ERROR);
                } else {
                    if(!cards->count) {
                        badge_selected(grid_items+inspect_fav_i_cached);
                        card_clear();
                    }
                    sound_play_effect(SFX_SETTING);
                }
            }
            return;
        }
        /* Swallow the release too. A/START must never act from zoom. */
        bool zoom=held && cards->preview && !cards->error;
        if(zoom || cards->zooming) {
            cards->zooming=zoom;
            return;
        }
        if((a && start) || (cancel && (menu->actions.enter || menu->actions.settings)))return;
        if(menu->actions.back || menu->actions.options) {
            cards->open=cards->activate=false;
            /* Always reopen on a loadable row, even after viewing help. */
            if(cards->row>=cards->total || !cards->slots[cards->row].len) {
                cards->row=0;
                while(cards->row+1<cards->total && !cards->slots[cards->row].len) ++cards->row;
            }
            sound_play_effect(SFX_GRID_BACK);
        } else if(menu->actions.settings) {
            if(!cards->scanning && !cards->error && cards->row<cards->total &&
               cards->slots[cards->row].len && !menu->actions.enter) {
                cards->armed=false;
                cards->confirm=true;
                sound_play_effect(SFX_SETTING);
            }
        } else if(menu->actions.enter && !cards->error) {
            if(cards->row>=cards->total) {
                /* No read, launch or allocation from a grey row. */
                if(cards->row>=cards->total+2 || cards->scanning || cards->incomplete)return;
                if(cards->count==cards->total) {
                    cards->activate=cards->queued!=cards->total;
                    cards->row=0;
                } else {
                    cards->row=0;
                    while(cards->row+1<cards->total && cards->slots[cards->row].len) ++cards->row;
                }
                card_preview();
                sound_play_effect(SFX_CURSOR);
                return;
            }
            resume_request_t r=cards->slots[cards->row];
            if(!r.len)return;
            if(sel_fav<0 || sel_fav>=fav_count || inspect_fav_i_cached!=fav_indices[sel_fav]) {
                cards->error=true;
                sound_play_effect(SFX_ERROR);
                return;
            }
            if(!grid_game_exists(menu,grid_items[inspect_fav_i_cached].primary_path)) return;
            if(!card_read(r.slot,&r,false)) {
                cards->error=true;
                sound_play_effect(SFX_ERROR);
                return;
            }
            if(cards->activate && cards->count==cards->total)r.expand_from=cards->total;
            menu->load_pending.resume=r;
            show_inspect=false;
            inspect_cancel(&inspect_intro);
            sound_play_effect(SFX_LAUNCH);
            launch_favorite(menu,inspect_fav_i_cached,true);
        } else if(!menu->actions.go_fast && (menu->actions.go_up || menu->actions.go_down ||
                  menu->actions.go_left || menu->actions.go_right)) {
            int move=menu->actions.go_up?-1:menu->actions.go_down?1:menu->actions.go_left?-6:6;
            int n=resume_rows(cards->slots,cards->total,!cards->scanning && !cards->incomplete);
            int to=(int)cards->row+move;
            if(move==6 || move==-6) {
                if(n<=6)return;
                cards->row=to<0?0:to>=n?n-1:to;
            } else cards->row=to<0?n-1:to>=n?0:to;
            card_preview();
            sound_play_effect(SFX_CURSOR);
        }
        return;
    }
    if(!show_inspect && !grid_more_active && (temp_order || surprise)) {
        if(menu->actions.back || (temp_order && menu->actions.options)) {
            normal_order(menu); sound_play_effect(SFX_EXIT); return;
        }
        if(surprise && menu->actions.options) { roll_game(); return; }
        if(menu->actions.tab_next || menu->actions.tab_prev) normal_order(menu);
        else if(surprise && (menu->actions.go_left || menu->actions.go_right ||
                            menu->actions.go_up || menu->actions.go_down)) surprise=false;
    }
    if(show_inspect && (temp_order || surprise) && menu->actions.options) {
        show_inspect=false; inspect_cancel(&inspect_intro); normal_order(menu); return;
    }
    if (consume_intro_input(menu)) return;
    /* A newly resolved Japanese cover may have changed a row's height. */
    if (!ss_active && fav_count > 0) ensure_visible();

    /* Inspect closed since last frame -> release its dedicated cover (reclaim memory). */
    if (!show_inspect || grid_more_active) inspect_cancel(&inspect_intro);
    if (!show_inspect && (insp_boxart || insp_boxart_fav >= 0)) {
        gm_free_inspect_boxart();
    }

    /* Deferred History fav/unfav: re-flow the grid ONCE, only after all overlays are closed,
       so toggling favorites in the History panel doesn't churn the grid live behind it. */
    if (gm_fav_dirty && !grid_more_active && !show_history && !show_inspect) {
        refresh_grid(menu);
        gm_fav_dirty = false;
    }

    if (splash_active) {
        /* Any button skips the splash — never let the user get stuck on it. */
        if (menu->actions.enter || menu->actions.back ||
            menu->actions.settings || menu->actions.options) {
            splash_active = false;
            splash_shown  = true;
        }
        return;
    }

    /* -------- Screensaver: real controller activity, not auto-repeat -------- */
    {
        ss_input_t input = ss_read_input();
        /* Honor navigation already emitted by actions_update as well as the
           four raw pads. No direction may coincide with either trigger. */
        if (menu->actions.go_up || menu->actions.go_down ||
            menu->actions.go_left || menu->actions.go_right || menu->actions.go_fast) {
            input.any = input.other = true;
        }

        bool enabled = menu->settings.screensaver_mode != SCREENSAVER_OFF;
        bool eligible = ss_plain_grid() && !gs_pending && !gs_working;
        if (ss_active) {
            bool wake = ss_should_wake(&input, &ss_manual_port);
            if (wake || !enabled) {
                ss_deactivate();
                if (wake) { sound_play_effect(SFX_GRID_BACK); return; }
            } else {
                ss_step(menu);
                return;
            }
        } else {
            int port = ss_exact_chord(&input);
            bool triggered = ss_timer_step(&ss_timer, &input, enabled && eligible,
                                           TICKS_READ(), TICKS_PER_SECOND / 1000u,
                                           ss_idle_timeout_ms(menu));
            if (enabled && eligible && port >= 0) {
                menu->actions.lz_context = false;
                menu->actions.tab_next = false;
                menu->actions.tab_prev = false;
            }
            if (triggered && ss_activate(menu, port)) return;
        }
    }

    /* -------- GAME METADATA register panel (modal) -------- */
    if (show_metadata) {
        if (menu->actions.back || menu->actions.enter || menu->actions.options) {
            show_metadata = false;
            if(menu->actions.options) gm_close();
            grid_hub.favorite_count=-1;
            grid_more_active=grid_more_target!=NULL;

            sound_play_effect(SFX_EXIT);
        }
        return;
    }

    /* -------- HISTORY modal (Files-style popup) -------- */
    if (show_history) {
        if (hist_n > 0 && !menu->actions.options) {
            if (menu->actions.go_up)        { hist_sel = (hist_sel <= 0) ? hist_n - 1 : hist_sel - 1; sound_play_effect(SFX_GRID_MOVE); }
            else if (menu->actions.go_down) { hist_sel = (hist_sel >= hist_n - 1) ? 0 : hist_sel + 1; sound_play_effect(SFX_GRID_MOVE); }
            if (menu->actions.enter) {
                show_history = false; hist_b_hold = 0;
                gm_hist_launch(menu, (void *)(intptr_t)hist_idx[hist_sel]);
                return;
            }
            joypad_buttons_t bh = {0};
            JOYPAD_PORT_FOREACH(port) { bh = joypad_get_buttons_held(port); if (bh.raw) break; }
            if (bh.b) {
                hist_b_hold++;
                if (hist_b_hold == 20) {   /* hold B: toggle favorite of this ROM */
                    path_t *p = menu->bookkeeping.history_items[hist_idx[hist_sel]].primary_path;
                    if (p) {
                        int fi = -1;
                        for (int k = 0; k < FAVORITES_COUNT; k++) {
                            bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
                            if (f->bookkeeping_type != BOOKKEEPING_TYPE_EMPTY && f->primary_path && path_are_match(p, f->primary_path)) { fi = k; break; }
                        }
                        if (fi >= 0) { if(!grid_tab) cache_compact_after_remove(fi); bookkeeping_favorite_remove(&menu->bookkeeping, fi); }
                        else         { bookkeeping_favorite_add(&menu->bookkeeping, p, NULL, BOOKKEEPING_TYPE_ROM); }
                        /* add/remove already persist; just DEFER the grid re-flow (don't churn the
                           grid live behind the panel) -- it settles once when the overlays close. */
                        gm_fav_dirty = true;
                        rumble_favorite();
                        sound_play_effect(SFX_SETTING);
                    }
                    hist_b_hold = 9999;
                }
                return;
            }
            bool leave=hist_b_hold>0 && hist_b_hold<20;
            hist_b_hold=0;
            if(!leave) return;
        } else if(!menu->actions.options && !menu->actions.back && !menu->actions.enter) return;

        hist_b_hold=0; show_history=false;
        if(gm_fav_dirty) {
            gm_fav_dirty=false;
            memset(library_mark,0,sizeof(library_mark));
            gm_reset_all_caches(menu);
            grid_note_signature(menu);
            int target=gm_target_grid_index(menu);
            for(int i=0;i<fav_count;i++) if(fav_indices[i]==target) sel_fav=i;
            if(target<0) { gm_close(); show_inspect=false; }
        }
        if(history_from_sd) {
            history_from_sd=false;
            view_browser_history_return(menu,!menu->actions.options);
        } else {
            if(menu->actions.options) gm_close();
            grid_hub.favorite_count=-1;
            grid_more_active=grid_more_target!=NULL;
            grid_hub.fav=gm_target_fav_index(menu)>=0;
        }
        sound_play_effect(SFX_EXIT);
        return;
    }

    if (fav_working) {
        if(!fav_working_phase++) return;
        gm_run_sort_az(menu);
        gm_reset_all_caches(menu);
        grid_note_signature(menu);
        fav_working=false;
        sound_play_effect(SFX_ENTER);
        return;
    }
    if(grid_more_active) { grid_panel_input(menu); return; }

    /* The old cache was drained once when leaving the previous owner.
       Yield every slice to the mixer and the display. */
    if (lib_scan_working) {
        if(rf.phase) { refresh_step(menu); return; }
        library_t *lib = library_get(lib_scan_tab - 1);
        if (lib && !library_scan_step(lib)) return;
        lib_scan_working = false;
        sound_checkpoint();
        sel_fav = 0;
        scroll_row = 0;
        refresh_grid(menu);
        grid_note_signature(menu);
        if(lib && lib->partial) {
            picker_note(lib->partial==LIB_SCAN_LIMIT?
                UI("1024 game limit. Split this library.","Límite de 1024 juegos. Divide la biblioteca."):
                lib->partial==LIB_SCAN_MEMORY?
                UI("Incomplete library. Not enough memory.","Biblioteca parcial. Falta memoria."):
                UI("SD read error. Use Rescan library.","Error de SD. Usa Revisar biblioteca."));
        }
        return;
    }

    /* Finish a requested import before a tab switch can orphan it. */
    if (gs_pending && grid_tab == 0) { process_empty_grid(menu); return; }

    /* -------- Tab switching: Favorites <-> pinned libraries <-> Files --------
       Suppressed while inspect/move-mode/a confirm popup owns input (those are all
       gated behind show_inspect or move_mode below), and while the More menu or any
       modal above is open (already returned by this point). */
    if (!show_inspect && !move_mode && (menu->actions.tab_next || menu->actions.tab_prev)) {
        view_tab_begin(grid_tab);
        return;
    }

    /* -------- INSPECT POPUP (modal) -------- */
    if (show_inspect) {
        if (fav_count == 0) { inspect_cancel(&inspect_intro); show_inspect = false; return; }
        if (menu->actions.back || menu->actions.enter || menu->actions.settings || menu->actions.options)
            inspect_cancel(&inspect_intro);

        /* B: close inspect popup */
        if (menu->actions.back) {
            show_inspect = false;
            sound_play_effect(SFX_GRID_BACK);
            return;
        }

        if (menu->actions.enter || menu->actions.settings) {
            int fav_i = fav_indices[sel_fav];
            path_t *rom_p = grid_items[fav_i].primary_path;
            if (grid_game_exists(menu,rom_p)) {
                show_inspect = false;
                sound_play_effect(SFX_LAUNCH);
                launch_favorite(menu, fav_i, true);
            }
        } else if (menu->actions.options) {
            /* R in inspect: open More menu as overlay (keep inspect visible behind) */
            sound_play_effect(SFX_SETTING);
            gm_open(menu, true);
        } else if (menu->actions.go_fast) {
            if(sel_fav<0 || sel_fav>=fav_count || inspect_fav_i_cached!=fav_indices[sel_fav]) return;
            JOYPAD_PORT_FOREACH (port) {
                joypad_buttons_t c=joypad_get_buttons_pressed(port);
                if(c.c_up && cards && cards->count) {
                    inspect_cancel(&inspect_intro);
                    cards->open=true;
                    card_preview();
                    sound_play_effect(SFX_ENTER);
                } else if(c.c_down && inspect_desc_last) {
                    desc_scroll=desc_scroll>=inspect_desc_last?0:desc_scroll+1;
                    sound_play_effect(SFX_CURSOR);
                } else if((c.c_left!=c.c_right) && card_profile>=0) {
                    int next=(card_mode+(c.c_left?2:1))%3;
                    if(rom_sharp_save(grid_items[inspect_fav_i_cached].primary_path,card_profile,next)==ROM_OK) {
                        card_mode=next;
                        sound_play_effect(SFX_SETTING);
                    } else sound_play_effect(SFX_ERROR);
                } else continue;
                break;
            }
        } else {
            int before = sel_fav;
            int cx = grid_pos[sel_fav].x + cell_w(sel_fav) / 2;
            if (menu->actions.go_up)         { int r = row_of[sel_fav] - 1; if (r < 0) r = total_rows - 1; int t = nearest_in_row(r, cx); if (t >= 0) sel_fav = t; }
            else if (menu->actions.go_down)  { int r = row_of[sel_fav] + 1; if (r >= total_rows) r = 0; int t = nearest_in_row(r, cx); if (t >= 0) sel_fav = t; }
            else if (menu->actions.go_left)  { if (sel_fav > 0 && row_of[sel_fav - 1] == row_of[sel_fav]) sel_fav--; }
            else if (menu->actions.go_right) { if (sel_fav + 1 < fav_count && row_of[sel_fav + 1] == row_of[sel_fav]) sel_fav++; }
            if (sel_fav != before) { inspect_cancel(&inspect_intro); desc_scroll = 0; ensure_visible(); sound_play_effect(SFX_GRID_MOVE); }
        }
        return;
    }

    if(!menu->actions.go_fast && (menu->actions.go_up || menu->actions.go_down ||
       menu->actions.go_left || menu->actions.go_right || menu->actions.back)) page_slot=-1;
    if(menu->actions.back || menu->actions.enter || menu->actions.options ||
       menu->actions.go_up || menu->actions.go_down ||
       (!menu->actions.go_fast && (menu->actions.go_left || menu->actions.go_right))) jump_letter=0;

    /* -------- EMPTY LIST -------- */
    if (fav_count == 0) {
        process_empty_grid(menu);
        return;
    }

    /* -------- MOVE MODE: B cancels, A or START places -------- */
    if (move_mode) {
        if (menu->actions.back) {
            preview_move(move_origin);
            scroll_row = move_scroll;
            compute_flow();
            ensure_visible();
            prev_sel_fav = sel_fav;
            sel_enter_t = 1.0f;
            move_mode = false;
            move_r_held = 0;
            sound_play_effect(SFX_GRID_BACK);
            return;
        }

        /* Hold R to remove the selected favorite (smartphone-style delete). */
        joypad_buttons_t mh = {0};
        JOYPAD_PORT_FOREACH(port) { mh = joypad_get_buttons_held(port); if (mh.raw) break; }
        if (mh.r) {
            move_r_held++;
            if (move_r_held == UNFAV_HOLD_FRAMES) {
                int fav_i = fav_indices[sel_fav];
                cache_compact_after_remove(fav_i);
                bookkeeping_favorite_remove(&menu->bookkeeping, fav_i);
                rumble_favorite();
                refresh_grid(menu);
                grid_note_signature(menu);
                /* R removed the lifted item. The next one has its own origin. */
                move_mode = fav_count > 0;
                move_origin = sel_fav;
                move_scroll = scroll_row;
                sound_play_effect(SFX_SETTING);
            }
            return;
        } else {
            move_r_held = 0;
        }

        int cx = grid_pos[sel_fav].x + cell_w(sel_fav) / 2;
        if (menu->actions.enter || menu->actions.settings) {
            if (!place_move(menu)) {
                sound_play_effect(SFX_ERROR);
                menu_show_error(menu,UI("Order not saved. Check SD card.","Orden sin guardar. Comprueba la SD."));
                return;
            }
            move_mode = false;
            sound_play_effect(SFX_ENTER);
        } else if (menu->actions.go_right) {
            if (sel_fav + 1 < fav_count) { preview_move(sel_fav + 1); compute_flow(); ensure_visible(); sound_play_effect(SFX_GRID_MOVE); }
        } else if (menu->actions.go_left) {
            if (sel_fav > 0) { preview_move(sel_fav - 1); compute_flow(); ensure_visible(); sound_play_effect(SFX_GRID_MOVE); }
        } else if (menu->actions.go_down) {
            int t = nearest_in_row(row_of[sel_fav] + 1, cx);
            if (t >= 0) { preview_move(t); compute_flow(); ensure_visible(); sound_play_effect(SFX_GRID_MOVE); }
        } else if (menu->actions.go_up) {
            int t = nearest_in_row(row_of[sel_fav] - 1, cx);
            if (t >= 0) { preview_move(t); compute_flow(); ensure_visible(); sound_play_effect(SFX_GRID_MOVE); }
        }
        return;
    }

    /* actions.back is a pressed edge. A held B cannot immediately drop a
       lifted box, nor toggle a library favorite a second time. */
    if(menu->actions.back) {
        if(!grid_tab && !menu->settings.always_sort_az) {
            move_mode=true;
            move_origin=sel_fav;
            move_scroll=scroll_row;
            move_tick=move_r_held=0;
            sel_enter_t=1.0f;
            prev_sel_fav=sel_fav;
            sound_play_effect(SFX_SETTING);
        } else if(grid_tab) {
            int fi=fav_indices[sel_fav];
            bookkeeping_item_t *item=&grid_items[fi];
            int pos=favorite_slot(menu,item->primary_path);
            sound_checkpoint();
            bool saved=bookkeeping_library_toggle(&menu->bookkeeping,item,pos);
            sound_checkpoint();
            if(!saved) {
                sound_play_effect(SFX_ERROR);
                menu_show_error(menu,UI("Check Favorites and available space.","Comprueba Favoritos y el espacio disponible."));
                return;
            }
            memset(library_mark,0,sizeof(library_mark));
            rumble_favorite();
            sound_play_effect(pos>=0?SFX_EXIT:SFX_ENTER);
        }
        return;
    }

    /* -------- NORMAL NAVIGATION -------- */
    if (menu->actions.settings) {
        sound_play_effect(SFX_LAUNCH);
        launch_favorite(menu, fav_indices[sel_fav], true);
    } else if (menu->actions.enter) {
        show_inspect          = true;
        inspect_begin(&inspect_intro,fav_indices[sel_fav]);
        show_confirm_remove   = false;
        desc_scroll           = 0;
        sound_play_effect(SFX_GRID_ENTER);
    } else if (menu->actions.options) {
        /* Z: open the universal More menu as an overlay on the grid */
        if (fav_count > 0) {
            sound_play_effect(SFX_SETTING);
            gm_open(menu, false);
        }
    } else if (menu->actions.go_fast && (menu->actions.go_up || menu->actions.go_down ||
                                         menu->actions.go_left || menu->actions.go_right)) {
        int before=sel_fav;
        if(menu->actions.go_up || menu->actions.go_down) page_jump(menu->actions.go_down?1:-1);
        else jump_group(menu,menu->actions.go_right?1:-1);
        if(before!=sel_fav) sound_play_effect(SFX_GRID_MOVE);
    } else if (menu->actions.go_up) {
        int r = row_of[sel_fav] - 1; if (r < 0) r = total_rows - 1;   /* wrap to bottom */
        int t = nearest_in_row(r, grid_pos[sel_fav].x + cell_w(sel_fav) / 2);
        if (t >= 0) { sel_fav = t; ensure_visible(); sound_play_effect(SFX_GRID_MOVE); }
    } else if (menu->actions.go_down) {
        int r = row_of[sel_fav] + 1; if (r >= total_rows) r = 0;      /* wrap to top */
        int t = nearest_in_row(r, grid_pos[sel_fav].x + cell_w(sel_fav) / 2);
        if (t >= 0) { sel_fav = t; ensure_visible(); sound_play_effect(SFX_GRID_MOVE); }
    } else if (menu->actions.go_left) {
        /* Past the leftmost tile -> last tile of the row above (wraps first<->last overall). */
        sel_fav = (sel_fav > 0) ? sel_fav - 1 : fav_count - 1;
        ensure_visible(); sound_play_effect(SFX_GRID_MOVE);
    } else if (menu->actions.go_right) {
        /* Past the rightmost tile -> first tile of the row below (wraps last<->first overall). */
        sel_fav = (sel_fav + 1 < fav_count) ? sel_fav + 1 : 0;
        ensure_visible(); sound_play_effect(SFX_GRID_MOVE);
    }
}

/* The credits and full-screen views use exactly the same three rows. */
static void draw_screensaver(menu_t *menu) {
    (void)menu;
    int y0 = (DISPLAY_HEIGHT - SS_ROWS * SS_CELL_H) / 2;
    rdpq_set_scissor(0, 4, DISPLAY_WIDTH, DISPLAY_HEIGHT - 4);
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        rdpq_mode_alphacompare(128); /* crisp cartridge silhouettes */
        for (int r = 0; r < SS_ROWS; r++) {
            float phase = r == 1 ? SS_CELL_W - ss_off[r] : ss_off[r];
            for (int i = 0; i < SS_COLS; i++) {
                const ss_picture_t *pic = ss_cells[r][i];
                if (!pic || !pic->art) continue;
                int x = (int)(i * SS_CELL_W - phase) + 2;
                if (x >= DISPLAY_WIDTH || x + SS_CELL_W - 4 <= 0) continue;
                const surface_t *src = &pic->image;
                cover_fit_t fit = cover_fit(src->width, src->height, SS_CELL_W - 4, SS_CELL_H - 4);
                rdpq_tex_blit(src, x + fit.x, y0 + r * SS_CELL_H + 2 + fit.y,
                              &(rdpq_blitparms_t){.scale_x = fit.scale, .scale_y = fit.scale});
            }
        }
    rdpq_mode_pop();
    rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
}

/* ---- Screensaver as a reusable animated background for OTHER views (e.g. the credits popup).
   Drives the same marquee state: begin lays out tiles (and frees the fav cover cache to reclaim
   RAM -- covers reload lazily on return), frame steps + draws to the ATTACHED surface, end
   restores. The caller MUST call end on exit, or the grid would return showing the screensaver
   (it keys off ss_active). ---- */
/* Release completed textures for the marquee or credits. A mid-decode
   PNG is still owned by the active callback. Font changes never enter here. */
void view_grid_release_boxart (void) {
    art_window.valid = false;
    rspq_wait();
    for (int i = 0; i < FAVORITES_COUNT; i++) {
        if (boxart_cache[i] && !boxart_cache[i]->loading) {
            ui_components_boxart_free(boxart_cache[i]);
            boxart_cache[i] = NULL;
            fav_entry_cache[i].art_attempted = false;
        }
    }
    if (insp_boxart && !insp_boxart->loading) {
        gm_free_inspect_boxart();
    }
}

void view_grid_screensaver_begin (menu_t *menu) { if (!ss_active) ss_activate(menu, -1); }
void view_grid_screensaver_frame (menu_t *menu) { if (ss_active) { ss_step(menu); draw_screensaver(menu); } }
void view_grid_screensaver_end   (menu_t *menu) {
    if(picker==PICK_AUDIT) audit_clear();
    picker=0; surprise=false; temp_order=false;
    (void)menu;
    if (ss_active) ss_deactivate();
    else ss_free_resources();  /* also clean up any interrupted initialization */
}

static void draw_shelves(menu_t *menu) {
    shelf_header(menu,grid_tab);
    if (lib_scan_working) {
        if(rf.phase) refresh_draw();
        else ui_components_messagebox_draw(UI("Loading library...", "Cargando biblioteca..."));
        return;
    }

    if(!fav_count && grid_tab==HISTORY_TAB_ID) {
        ui_components_main_text_draw(STL_DEFAULT, ALIGN_CENTER, VALIGN_CENTER,"%s",
            UI("Your recent games will appear here.\n\nZ: Browse",
               "Aquí verás tus últimos juegos.\n\nZ: Explorar"));
    } else if (fav_count == 0 && grid_tab != 0) {
        library_t *lib = library_get(grid_tab - 1);
        if (lib) {
            char safe_name[48];
            hub_literal(safe_name,sizeof(safe_name),library_title(lib));
            /* An empty library tab (nothing under the pinned folder, or not yet rescanned
               after its contents changed) -- no Favorites-specific greeting here. */
            ui_components_main_text_draw(STL_DEFAULT, ALIGN_CENTER, VALIGN_CENTER,
                                     UI(
                                        "\"%s\" has no ROMs.\n"
                                     "\n"
                                     "Z: Library menu",
                                        "No hay ROM en \"%s\".\n"
                                     "\n"
                                     "Z: Menú de biblioteca"),
                                     safe_name);
        } else {
            shelf_library_guide();
        }
    } else if (fav_count == 0 && bookkeeping_favorites_unavailable()) {
        ui_components_main_text_draw(STL_DEFAULT, ALIGN_CENTER, VALIGN_CENTER,
                                     UI(
                                        "Could not load favorites.\n"
                                     "The original file is protected.\n\n"
                                     "Z: File Browser",
                                        "No se pudieron cargar los favoritos.\n"
                                     "El archivo original está protegido.\n\n"
                                     "Z: Explorador"));
    } else if (fav_count == 0) {
        if (library_count() == 0) {
            /* Animate a single text style, never splice UTF-8 bytes. */
            fonts_set_style_color(STL_RAINBOW_BASE, rainbow_color((uint8_t)(get_ticks_ms()/55), 230));
            if (gs_can_scan) {
                ui_components_main_text_draw(STL_DEFAULT, ALIGN_CENTER, VALIGN_CENTER,
                                             WELCOME_FOLDER, gs_folder, gs_folder);
            } else {
                ui_components_main_text_draw(STL_DEFAULT, ALIGN_CENTER, VALIGN_CENTER, WELCOME_NEW);
            }
        } else {
            ui_components_main_text_draw(STL_DEFAULT, ALIGN_CENTER, VALIGN_CENTER,
                UI("No favorites yet.\n\nPress R for your pinned libraries.\n"
                   "Press B on a game in a library to add it.",
                   "Aún no tienes favoritos.\n\nPulsa R para ver tus bibliotecas.\n"
                   "Pulsa B en un juego de la biblioteca para añadirlo."));
            if (gs_can_scan)
                ui_components_main_text_draw(STL_DEFAULT, ALIGN_CENTER, VALIGN_BOTTOM,
                    UI("START: Import games from SD:/%s/", "START: Importar juegos de SD:/%s/"), gs_folder);
        }
    } else {
        int lastr   = visible_last_row();
        int tile_x0 = GRID_X0;
        int tile_x1 = GRID_X1;

        /* Always centre the visible rows at the grid midpoint */
        int grid_mid  = (GRID_Y0 + GRID_Y1) / 2;
        int visible_h = 0;
        for (int r = scroll_row; r <= lastr; r++) visible_h += row_h[r] + G_GAP;
        if (visible_h > 0) visible_h -= G_GAP;
        int yy_start  = grid_mid - visible_h / 2;
        if (yy_start < TILE_AREA_Y0) yy_start = TILE_AREA_Y0;

        /* ---- Pass 1: all non-selected fully-visible tiles ---- */
        rdpq_set_scissor(tile_x0, GRID_Y0, tile_x1, GRID_Y1);
        int yy = yy_start;
        for (int r = scroll_row; r <= lastr; r++) {
            for (int gi = row_first[r]; gi < fav_count && row_of[gi] == r; gi++) {
                if(grid_tab) library_star(menu,fav_indices[gi]);
                if (gi == sel_fav) continue;
                draw_tile(gi, grid_pos[gi].x, yy + (row_h[r] - cell_h(gi)) / 2,
                          cell_w(gi), cell_h(gi), GRID_ZOOM_NORMAL, 0.0f, false);
            }
            yy += row_h[r] + G_GAP;
        }

        /* ---- Pass 2: selected tile last — glow renders on top ---- */
        rdpq_set_scissor(tile_x0, GRID_Y0, tile_x1, GRID_Y1);
        if (sel_fav >= 0 && row_of[sel_fav] >= scroll_row && row_of[sel_fav] <= lastr) {
            int r  = row_of[sel_fav];
            int ry = yy_start;
            for (int rr = scroll_row; rr < r; rr++) ry += row_h[rr] + G_GAP;
            draw_tile(sel_fav, grid_pos[sel_fav].x, ry + (row_h[r] - cell_h(sel_fav)) / 2,
                      cell_w(sel_fav), cell_h(sel_fav), menu->settings.grid_selection_zoom, sel_enter_t, move_mode);
        }
        rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    }
}

static void draw(menu_t *menu, surface_t *d) {
    if(view_library_editor_active()) { view_library_editor_draw(menu,d); return; }
    if(picker) { rdpq_attach(d,NULL); picker_draw(); rdpq_detach_show(); return; }
    if(grid_more_active || fav_working) {
        if(!fav_working) hub_prepare(&grid_hub,menu);
        rdpq_attach(d,NULL);
        if(fav_working) {
            ui_components_box_draw(0,0,640,480,RGBA32(0,0,0,255));
            ui_components_messagebox_draw(UI("Sorting favorites...","Ordenando favoritos..."));
        } else {
            hub_context_t ctx=grid_actions();
            component_boxart_t *art=sel_fav>=0 && sel_fav<fav_count ? boxart_cache[fav_indices[sel_fav]]:NULL;
            hub_draw(&grid_hub,menu,&ctx,art);
        }
        rdpq_detach_show();
        return;
    }
    rdpq_attach(d, NULL);
    ui_components_background_draw();

    current_flow();
    ensure_visible();

    if (ss_active) {
        draw_screensaver(menu);
        rdpq_detach_show();
        return;
    }

    /* Skip the tab bar, grid passes and filename while Inspect owns the
       screen. Keep the model current so B returns at the same position.
       The Z context menu and confirmation dialogs still draw above it. */
    bool card_visible = show_inspect && !show_history && !show_metadata &&
                        (!grid_more_active || grid_more_from_inspect);
    if (!card_visible || lib_scan_working) draw_shelves(menu);
    if (lib_scan_working) {
        rdpq_detach_show();
        return;
    }

    /* Suppressed under the overlays -- they own the screen and draw their own action bars.
       Kept in move mode, where knowing what you're dragging is the whole point. (The
       screensaver and the library-scan messagebox already returned above.) */
    if (!show_history && !show_metadata && !grid_more_active && !show_inspect) {
        draw_selected_name_footer();
        if(!move_mode) draw_letter_jump();
    }

    if (show_history) {
        draw_history_panel(menu);
    } else if (show_metadata) {
        draw_metadata_panel(menu);

    } else if (show_inspect) {
        if(cards && cards->open) card_draw();
        else draw_inspect(menu);
        if (show_confirm_remove) {
            draw_confirm_remove(menu);
        }
    } else if(surprise || temp_order) {
        ui_components_actions_bar_buttons_draw(UI("A: View","A: Ver"),UI("B: Back","B: Volver"),UI("S: Play","S: Jugar"),
            temp_order ? UI("C: ▲▼ Page ◀▶ A/Z","C: ▲▼ Pág. ◀▶ A/Z"):NULL,
            surprise?UI("Z: Another","Z: Otro"):UI("Z: End A-Z","Z: Salir A-Z"));
    } else if (move_mode) {
        ui_components_actions_bar_buttons_draw(UI("A: Place", "A: Colocar"), UI("B: Cancel", "B: Cancelar"), UI("S: Place", "S: Colocar"), NULL, UI("R: Unfav (hold)", "R: Quitar (mant.)"));
    } else if (fav_count == 0) {
        bool editable = grid_tab == 0 && !bookkeeping_favorites_unavailable();
        ui_components_actions_bar_buttons_draw(
            editable ? WELCOME_LANGUAGE : grid_is_placeholder()?UI("A: Open Files","A: Abrir Archivos"):NULL, NULL,
            editable && gs_can_scan ? UI("S: Import", "S: Importar") : NULL,
            NULL, library_get(grid_tab-1)?UI("Z: Menu","Z: Menú"):UI("Z: Browse", "Z: Explorar"));
    } else {
        bool az=letter_mode(menu);
        const char *b=menu->settings.always_sort_az ? NULL : UI("B: Move","B: Mover");
        if(grid_tab) b=library_star(menu,fav_indices[sel_fav]) ? UI("B: Remove *","B: Quitar *") : UI("B: Add *","B: Añadir *");
        ui_components_actions_bar_buttons_draw(
            UI("A: View", "A: Ver"), b,
            UI("S: Launch", "S: Jugar"),
            az ? UI("C: ▲▼ Page ◀▶ A/Z","C: ▲▼ Pág. ◀▶ A/Z") :
                 UI("C: ▲▼ Page ◀▶ Ends","C: ▲▼ Pág. ◀▶ Ini/Fin"),
            UI("Z: Menu", "Z: Menú"));
    }

    /* Splash overlay: shown until the first full page (all visible rows) of boxart
       has settled, with a hard failsafe timeout so a stuck/slow load can never trap
       the user here. */
    if (splash_active) {
        /* WALL-CLOCK failsafe (not a frame count): if per-frame SD I/O tanks the
           framerate, a frame-count cap can stretch to tens of seconds. Release after
           1.5 s of real time no matter what, so the grid is always reachable fast and
           any slow covers simply pop in afterward. */
        static uint32_t splash_start_ms = 0;
        if (splash_start_ms == 0) splash_start_ms = (uint32_t)get_ticks_ms();
        uint32_t splash_elapsed = (uint32_t)get_ticks_ms() - splash_start_ms;
        /* Show the splash for a MINIMUM of 3.5 s so a fast boot doesn't flash it by, then
           release as soon as the visible page of covers has settled. Hard failsafe at 7 s
           so a stuck/slow load can never trap the user. */
        bool done = splash_elapsed > 7000;            /* failsafe (max) */
        if (!done && splash_elapsed >= 3500) {        /* past the minimum: release when ready */
            done = (fav_count == 0);
            if (!done) {
                int vlast = visible_last_row();
                done = true;
                for (int gi = 0; gi < fav_count; gi++) {
                    int r = row_of[gi];
                    if (r < scroll_row || r > vlast) continue;   /* only the visible page */
                    int fav_i = fav_indices[gi];
                    if (!fav_entry_cache[fav_i].art_attempted ||
                        (boxart_cache[fav_i] && boxart_cache[fav_i]->loading)) {
                        done = false; break;
                    }
                }
            }
        }
        if (!done) {
            ui_components_background_draw_splash(menu->settings.custom_splash_enabled);
        } else {
            splash_active = false;
            splash_shown  = true;
            splash_start_ms = 0;
            /* Grid is interactive. get_ticks_ms() counts from CPU-reset-release, so this
               absolute value is the CPU-start->grid time (USB log only; no on-screen readout). */
            debugf("[BOOT] grid interactive at %llu ms (since CPU reset)\n", get_ticks_ms());
        }
    }

    /* Greeting opt-in import: progress popup on top of the greeting (we stay on this
       screen during the scan rather than jumping to the browser). */
    if (gs_working) {
        gs_popup_draw();
    }

    rdpq_detach_show();
}

/* Public: draw grid tiles + background without overlays, for other views to use
   as their background (load_rom game settings, browser popup, etc.).
   Caller must have already called rdpq_attach(). */
void view_games_grid_draw_background(menu_t *menu, surface_t *display) {
    (void)display;
    /* The SD browser can remove a pinned library or invalidate cached artwork.
     * Do not dereference its old indices until the grid is rebuilt. */
    if(!grid_sig_valid) { ui_components_background_draw(); return; }
    compute_flow();
    ensure_visible();
    ui_components_background_draw();

    if (fav_count > 0) {
        int lastr   = visible_last_row();
        int tile_x0 = GRID_X0;
        int tile_x1 = GRID_X1;
        int grid_mid  = (GRID_Y0 + GRID_Y1) / 2;
        int visible_h = 0;
        for (int r = scroll_row; r <= lastr; r++) visible_h += row_h[r] + G_GAP;
        if (visible_h > 0) visible_h -= G_GAP;
        int yy_start = grid_mid - visible_h / 2;
        if (yy_start < TILE_AREA_Y0) yy_start = TILE_AREA_Y0;

        rdpq_set_scissor(tile_x0, GRID_Y0, tile_x1, GRID_Y1);
        int yy = yy_start;
        for (int r = scroll_row; r <= lastr; r++) {
            for (int gi = row_first[r]; gi < fav_count && row_of[gi] == r; gi++) {
                if (gi == sel_fav) continue;
                draw_tile(gi, grid_pos[gi].x, yy + (row_h[r] - cell_h(gi)) / 2, cell_w(gi), cell_h(gi), GRID_ZOOM_NORMAL, 0.0f, false);
            }
            yy += row_h[r] + G_GAP;
        }
        rdpq_set_scissor(tile_x0, GRID_Y0, tile_x1, GRID_Y1);
        if (sel_fav >= 0 && row_of[sel_fav] >= scroll_row && row_of[sel_fav] <= lastr) {
            int r  = row_of[sel_fav];
            int ry = yy_start;
            for (int rr = scroll_row; rr < r; rr++) ry += row_h[rr] + G_GAP;
            draw_tile(sel_fav, grid_pos[sel_fav].x, ry + (row_h[r] - cell_h(sel_fav)) / 2,
                      cell_w(sel_fav), cell_h(sel_fav), menu->settings.grid_selection_zoom, sel_enter_t, false);
        }
        rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    }
}

/* ------------------------------------------------------------------ */
/* Scan /Favorites and /Favourites on the SD card and add any ROMs found there
   to the bookkeeping favorites list (if not already present).  This lets users
   drop ROMs into a folder instead of hold-B-ing each one. */
static const char *auto_fav_rom_ext[]    = { "z64", "n64", "v64", "rom", NULL };
static const char *auto_fav_folder_names[] = { "Favorites", "Favourites", NULL };

/* Greeting opt-in import helpers (state + prototypes declared above process()). */

/* Phase 1 (one frame): collect every visible ROM path under the import folders WITHOUT
   writing the SD -- writing favorites.ini mid-enumeration corrupts the FatFs iterator. */
static void gs_scan(menu_t *menu) {
    gs_roms = NULL; gs_total = 0; gs_done = 0;
    int cap = 0;
    for (int di = 0; auto_fav_folder_names[di]; di++) {
        path_t *dir = path_init(menu->storage_prefix, "");
        path_push(dir, (char *)auto_fav_folder_names[di]);
        dir_t info;
        int r = dir_findfirst(path_get(dir), &info);
        while (r == 0) {
            if (info.d_type != DT_DIR && info.d_name[0] != '.'   /* skip hidden + macOS ._ sidecars */
                && file_has_extensions(info.d_name, auto_fav_rom_ext)) {
                path_t *rom = path_try_child(dir, info.d_name);
                if (!rom) break;
                if (gs_total >= cap) {
                    int nc = cap ? cap * 2 : 64;
                    path_t **g = realloc(gs_roms, nc * sizeof(path_t *));
                    if (g) { gs_roms = g; cap = nc; }
                }
                if (gs_total < cap) gs_roms[gs_total++] = rom; else path_free(rom);
            }
            r = dir_findnext(path_get(dir), &info);
        }
        path_free(dir);
    }
    gs_scanned = true;
    debugf("[GREETSCAN] found %d ROM(s)\n", gs_total);
}

/* Phase 2: favorite up to `chunk` enumerated ROMs (dedup; no per-item save -- gs_finish
   persists once, so this stays O(N) rather than rewriting favorites.ini each add). */
static void gs_step(menu_t *menu, int chunk) {
    int end = gs_done + chunk; if (end > gs_total) end = gs_total;
    for (; gs_done < end; gs_done++) {
        path_t *rom = gs_roms[gs_done];
        bool already = false;
        for (int k = 0; k < FAVORITES_COUNT; k++) {
            bookkeeping_item_t *f = &menu->bookkeeping.favorite_items[k];
            if (f->bookkeeping_type == BOOKKEEPING_TYPE_EMPTY) break;   /* compacted: end */
            if (f->primary_path && path_are_match(rom, f->primary_path)) { already = true; break; }
        }
        if (already) continue;

        /* Pre-cache the ROM code (behind the progress bar) ONLY when A-Z sorting is on --
           that's the mode whose boot reads every game name up front, so caching here avoids
           the bulk ~950-header read on the next boot. With A-Z off the grid resolves names
           lazily as tiles scroll into view, so skip the read and keep the scan fast. */
        char code[5] = "";
        uint64_t id=0;
        if (menu->settings.always_sort_az) {
            rom_info_t qi;
            if (rom_info_load_quick(rom, &qi) == ROM_OK) {
                id=(uint64_t)qi.check_code;
                memcpy(code, qi.game_code, 4); code[4] = '\0';
                rom_info_free_meta(&qi);
            }
        }
        if (!bookkeeping_favorite_add_nosave(&menu->bookkeeping, rom, NULL, BOOKKEEPING_TYPE_ROM)) continue;
        if (code[0]) {   /* insert_top placed the new entry at index 0 */
            if(!badges.dir)badge_capture(&menu->bookkeeping.favorite_items[0],id);
            memcpy(menu->bookkeeping.favorite_items[0].game_code, code, 4);
            menu->bookkeeping.favorite_items[0].game_code[4] = '\0';
        }
    }
}

/* Phase 3: free the list, persist once, rebuild the grid, and reset state. */
static void gs_finish(menu_t *menu) {
    for (int j = 0; j < gs_total; j++) path_free(gs_roms[j]);
    free(gs_roms); gs_roms = NULL;
    bookkeeping_save(&menu->bookkeeping);
    refresh_grid(menu);
    compute_flow();
    gs_total = gs_done = 0;
    gs_pending = gs_working = gs_scanned = false;
    gs_can_scan = false;   /* imported once; if still empty the greeting reverts to File Browser */
    debugf("[GREETSCAN] import complete\n");
}

/* The "Working" popup: title + a slim progress bar, like the Files folder-fav popup. */
static void gs_popup_draw(void) {
    const int box_w = 300, box_h = 74;
    const int box_top = DISPLAY_CENTER_Y - box_h / 2;
    char line[64];
    if (!gs_scanned || gs_total == 0)
        snprintf(line, sizeof(line), UI("Scanning SD:/%s/ ...", "Buscando en SD:/%s/ ..."), gs_folder);
    else
        snprintf(line, sizeof(line), UI("Importing favorites   %d / %d", "Importando favoritos   %d / %d"), gs_done, gs_total);

    ui_components_dialog_draw(box_w, box_h);
    rdpq_text_print(&(rdpq_textparms_t){ .width = box_w, .align = ALIGN_CENTER },
                    FNT_DEFAULT, DISPLAY_CENTER_X - box_w / 2, box_top + 26, line);

    int bw = box_w - 56;
    int x0 = DISPLAY_CENTER_X - bw / 2, x1 = DISPLAY_CENTER_X + bw / 2;
    int y0 = box_top + 44, y1 = y0 + 12;
    float prog = gs_total > 0 ? (float)gs_done / (float)gs_total : 0.0f;
    ui_components_border_draw(x0 - 1, y0 - 1, x1 + 1, y1 + 1);
    ui_components_progressbar_draw_rainbow(x0, y0, x1, y1, prog);
}

/* ------------------------------------------------------------------ */
#if defined(__mips__)
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
void view_games_grid_init(menu_t *menu) {
    flow_dirty=true; art_idle=false; frame_last=0;
    ss_free_resources();  /* re-entry must not orphan a screensaver allocation */
    ss_active = false;
    badge_begin(menu);
    /* Set before anything below reads it (e.g. the cache signature). Restores whichever
       gallery tab (Favorites or a library) was active before we left the grid. */
    grid_repoint_items(menu);

    /* Returning from the Z "Info" page reopens the popup we left from;
       any other entry (cold boot, tab switch) starts on the bare grid. */
    bool is_reopen       = reopen_inspect;
    inspect_cancel(&inspect_intro);
    show_inspect         = reopen_inspect;
    reopen_inspect       = false;
    show_confirm_remove  = false;
    show_confirm_sort    = false;
    show_confirm_clear   = false;
    show_confirm_autosort = false;
    fav_working          = false;
    fav_working_phase    = 0;
    desc_scroll          = 0;
    inspect_pulse        = 0;
    /* Reset More menu state on every grid entry */
    grid_more_active       = false;
    grid_more_from_inspect = false;
    show_metadata          = false;
    show_history           = false;
    hist_b_hold            = 0;
    gm_fav_dirty           = false;   /* grid re-inits fresh from bookkeeping here, so clear any pending defer */

    if (grid_more_target) { path_free(grid_more_target); grid_more_target = NULL; }

    move_mode            = false;

    move_tick            = 0;
    move_r_held          = 0;
    grid_sq              = menu->settings.grid_square_tiles;
    grid_large           = menu->settings.grid_large_tiles;
    grid_caption_favs    = menu->settings.grid_show_captions_favorites;
    /* re-measure every strip height: the font may have been swapped in Settings */
    for (int i = 0; i <= TEXT_LINES_MAX; i++) caption_h_cached[i] = 0;
    gv_is_box            = is_box_view(menu->settings.image_view_grid);
    inspect_fav_i_cached = -1;
    if (inspect_logo) { rspq_wait(); sprite_free(inspect_logo); inspect_logo = NULL; }
    inspect_logo_fav     = -1;
    splash_active        = !is_reopen && !splash_shown && ui_components_background_has_splash();

    /* Importing /Favorites used to run here on EVERY boot -- an O(files x list) scan that
       was the ~33 s grid-side boot cost. It's now opt-in from the empty greeting (press START
       to scan, with a progress bar). Detection of an importable folder happens below,
       after refresh_grid, only when the grid is empty. */

    /* Re-entry from a sub-view may have edited the favorites or art settings.
       An empty placeholder can retain Favorites only while its identity is
       unchanged; pinning a real library must never display parked slot art. */
    if (favorites_cache_parked && !grid_is_placeholder())
        grid_flush_caches();
    uint32_t sig = favorites_cache_parked
        ? grid_favorites_signature(menu)
        : grid_cache_signature(menu, grid_items, grid_items_cap);
    if (!grid_sig_valid || sig != last_grid_sig) {
        grid_flush_caches();
        grid_note_signature(menu);
    } else if ((grid_tab == 0 || favorites_cache_parked) &&
               menu->load.load_favorite_id >= 0 &&
               menu->load.load_favorite_id < FAVORITES_COUNT) {
        gm_invalidate_one_art(menu->load.load_favorite_id, false);
    }

    refresh_grid(menu);

    /* Greeting opt-in import: when the grid is empty, offer "S: Scan SD:/Favorites/"
       instead of "Z: File Browser" if an importable folder exists. This is a single dir
       probe (dir_findfirst == 0 means the folder exists and has at least one entry) --
       the actual enumeration only runs when the user presses START, so boot stays instant. */
    gs_pending = gs_working = gs_scanned = false;
    gs_can_scan = false;
    if (grid_tab == 0 && fav_count == 0 && !is_reopen && !bookkeeping_favorites_unavailable()) {
        for (int di = 0; auto_fav_folder_names[di] && !gs_can_scan; di++) {
            path_t *d = path_init(menu->storage_prefix, "");
            path_push(d, (char *)auto_fav_folder_names[di]);
            dir_t info;
            if (dir_findfirst(path_get(d), &info) == 0) {
                gs_can_scan = true;
                strncpy(gs_folder, auto_fav_folder_names[di], sizeof(gs_folder) - 1);
                gs_folder[sizeof(gs_folder) - 1] = '\0';
            }
            path_free(d);
        }
    }

    /* The persisted initials survive reboots. Only sort if the order changed. */
    if (!grid_tab && menu->settings.always_sort_az && fav_count>1 && !az_letter_ready) {
        gm_run_sort_az(menu);
        gm_reset_all_caches(menu);
    }

    /* Returning from Game settings — reopen this game's More menu instead of the
       bare grid. */
    if(gm_reopen_pending) {
        gm_reopen_pending=false;
        grid_more_target=gm_reopen_path; gm_reopen_path=NULL;
        int target=gm_target_grid_index(menu);
        grid_more_active=false;
        for(int i=0;i<fav_count;i++) if(fav_indices[i]==target) {
            sel_fav=i; ensure_visible(); grid_more_active=true;
            grid_hub.fav=gm_target_fav_index(menu)>=0;
            hub_resume(&grid_hub);
            break;
        }
        if(!grid_more_active) gm_close();
    }
    if(requested_tab!=TAB_KEEP) {
        int id=requested_tab; requested_tab=TAB_KEEP;
        if(grid_tab!=id)grid_switch_to(menu,id);
    }
    if(requested_grid_action) {
        int cmd=requested_grid_action;
        requested_grid_action=0;
        grid_collection_action(menu,cmd);
    }

    /* The first pin may have replaced the active guide without a tab
       transition. Do not leave an unscanned folder looking empty. */
    library_t *pending=grid_tab?library_get(grid_tab-1):NULL;
    if(pending && !pending->scanned && !lib_scan_working) gm_rescan_library(menu,NULL);

    sel_enter_t  = 1.0f;
    prev_sel_fav = sel_fav;

    /* Never start inside the screensaver; reset the idle clock on every grid entry. */
    ss_active       = false;
    ss_timer_reset(&ss_timer);
    ss_manual_port  = -1;
    ss_saved_sel    = -1;
    art_window.valid = false;
}

#if defined(__mips__)
#pragma GCC pop_options
#endif
#ifdef __mips__
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif
#include "tab_walk.inc"
#ifdef __mips__
#pragma GCC pop_options
#endif
void view_games_grid_display(menu_t *menu, surface_t *display) {
    if(!view_tab_pending())process(menu);
    if(view_tab_pending()) {
        int tab=view_tab_tick(menu,display);
        if(tab==TAB_WAIT)return;
        if(tab!=TAB_KEEP)grid_switch_to(menu,tab);
    }
    if(!show_inspect || menu->mode!=menu->next_mode || grid_more_active) {
        if(cards || card_wait) card_clear();
        inspect_fav_i_cached=-1;
    }
    measure_frame(!ss_active && fav_count>0 && ss_plain_grid());
    /* Render runs at 60fps for smooth motion, but the integer hue counters can't be halved
       cleanly, so advance them only every OTHER frame -> same cycle speed as the old 30fps. */
    static bool anim_tick = false;
    anim_tick = !anim_tick;
    if (anim_tick) {
        if (show_inspect) {
            inspect_hue   += 1;
            inspect_pulse += 3;
        }
    }
    if (move_mode) {
        move_tick += 1;
        art_idle=false;
    }

    /* Selection change → kick off the grow transition */
    if (sel_fav != prev_sel_fav) {
        sel_enter_t  = 0.0f;
        prev_sel_fav = sel_fav;
    }
    sel_enter_t += 0.19f;   /* halved from 0.38 so the grow takes the same time at 60fps */
    if (sel_enter_t > 1.0f) sel_enter_t = 1.0f;

    if (!grid_more_active && grid_decoder() && fav_count > 0 && !ss_active && !lib_scan_working) {
        /* Only the legacy uncaptioned tile has to carve the caption out
           of the photo. The shared stamps update only on a layout change. */
        int caption = grid_captions_on() ? caption_strip_h() : 0;
        int cap = caption ? 0 : caption_box_h(1);
        int k = grid_large ? 13 : 10;
        int w = LAND_W*k/10;
        int h = grid_cell_h((grid_sq ? LAND_W : LAND_H)*k/10,caption)-caption-cap;
        ui_components_prepare_grid_cart(&grid_work, sizeof(grid_work), w, h,
            grid_sq || !grid_large ? w : PORT_W*k/10,
            grid_sq ? h : grid_cell_h(PORT_H*k/10,caption)-caption-cap);
    }
    draw(menu, display);
    if (!splash_active) ui_components_background_release_splash();
    if (menu->mode != menu->next_mode && !ss_active) {
        /* Direct launch leaves this view without another process() pass.
           Release the panel cover before the cart image needs the heap. */
        if (!show_inspect || menu->next_mode == MENU_MODE_LOAD_ROM ||
            menu->next_mode == MENU_MODE_LOAD_DISK) gm_free_inspect_boxart();
        gm_trim_prefetch();
    }
    if (menu->mode != menu->next_mode || ss_active || fav_working || picker) return;
    if(grid_more_active) {
        /* After preview mode borrowed the focus lane or settings invalidated
           the visible tile, only rebuild the single selected game. */
        if(grid_hub.page!=H_GAME || grid_hub.confirm || sel_fav<0 || sel_fav>=fav_count) return;
        int fi=fav_indices[sel_fav];
        if(!sound_before_art()) return;
        if(!fav_entry_cache[fi].info_loaded) {
            load_rom_info_into(&fav_entry_cache[fi],fi,menu);
            fav_entry_cache[fi].info_loaded=true;
        } else if(!boxart_cache[fi] && !fav_entry_cache[fi].art_attempted && !fav_entry_cache[fi].retry_frames &&
                  fav_entry_cache[fi].game_code[0]) {
            cover_reuse_t reuse={0};
            gm_load_boxart(menu,sel_fav,&reuse,false);
            free(reuse.pixels);
        } else if(grid_decoder()) ui_components_boxart_prepare_focus(boxart_cache[fi],grid_decoder());
        return;
    }
    if(!show_inspect && az_wait(jump_letter,jump_selection,sel_fav,get_ticks_ms(),jump_tick))return;
    if(!sound_before_art()) return;
    if (!ss_active && !lib_scan_working && show_inspect &&
        !grid_more_active && sel_fav >= 0 && sel_fav < fav_count &&
        insp_boxart_fav != fav_indices[sel_fav]) {
        gm_load_inspect_boxart(menu, fav_indices[sel_fav]);
        return;
    }
    if(show_inspect && !grid_more_active && sel_fav>=0 && sel_fav<fav_count &&
       inspect_fav_i_cached==fav_indices[sel_fav]) {
        bool work=card_step(grid_items[inspect_fav_i_cached].primary_path);
        if(cards && cards->count && !badge_saved(grid_items[inspect_fav_i_cached].save_mark))
            badge_selected(grid_items+inspect_fav_i_cached);
        if(work || (cards && cards->open))return;
    }
    /* Borrow only a short frame after art has had its normal turn. The
       boot splash already covers this period. Never delay its dismissal. */
    bool can_index=(badges.dir || (badges.any &&
                    (badges.row!=scroll_row || badges.flow!=flow_passes))) &&
                   !lib_scan_working && !show_inspect &&
                   (splash_active || (ss_plain_grid() && sel_enter_t>=0.95f));
    unsigned start=can_index ? get_ticks_ms() : 0;
    maybe_background_load(menu);
    if(can_index && !art_window.moving && (unsigned)get_ticks_ms()-start<3u &&
       sound_allow_prefetch())badge_step();
}
