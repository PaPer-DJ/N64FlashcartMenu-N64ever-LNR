/**
 * @file boxart.c
 * @brief Implementation of the boxart UI component.
 * @ingroup ui_components
 */

#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <asset.h>
#include <errno.h>

#include "../ui_components.h"
#include "../path.h"
#include "../sound.h"
#include "../png_decoder.h"
#include "../settings.h"
#include "../game_special.h"
#include "constants.h"
#include "utils/fs.h"

#define OLD_BOXART_DIRECTORY       "menu/boxart"
#define METADATA_BASE_DIRECTORY    "menu/metadata"
#define HOMEBREW_ID_SUBDIRECTORY   "homebrew"

/* Path and source-PNG size for the cache write pending after a decode completes */
static char     pending_cache_path[256];
static uint32_t pending_png_size;

/* Cache file header written/read before the raw pixel data.
   png_size is the byte length of the source PNG; if it changes the cache is stale. */
typedef struct {
    uint32_t png_size;
    uint16_t width;
    uint16_t height;
    uint32_t stride;
} boxart_cache_header_t;

/* Derive cache path by replacing trailing ".png" with ".cache" */
static void make_cache_path(char *out, size_t out_size, const char *png_path) {
    strncpy(out, png_path, out_size - 1);
    out[out_size - 1] = '\0';
    size_t len = strlen(out);
    if (len > 4 && memcmp(out + len - 4, ".png", 4) == 0) {
        if (len - 4 + 6 < out_size) {
            memcpy(out + len - 4, ".cache", 7); /* includes '\0' */
        }
    }
}

/* Get file size in bytes (returns 0 on error) */
static uint32_t get_file_size(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long s = ftell(f);
    fclose(f);
    return (s > 0) ? (uint32_t)s : 0;
}

/* Load a previously cached raw surface.
   png_size is the current PNG byte count — cache is rejected if it differs. */
static surface_t *load_cache(const char *cache_path, uint32_t png_size) {
    FILE *f = fopen(cache_path, "rb");
    if (!f) return NULL;

    boxart_cache_header_t hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1) { fclose(f); return NULL; }

    /* Reject stale cache (PNG was replaced) */
    if (hdr.png_size != png_size) { fclose(f); return NULL; }

    surface_t *img = calloc(1, sizeof(surface_t));
    if (!img) { fclose(f); return NULL; }

    *img = surface_alloc(FMT_RGBA16, hdr.width, hdr.height);
    if (!img->buffer) { free(img); fclose(f); return NULL; }

    if (img->stride != hdr.stride) {
        surface_free(img); free(img); fclose(f); return NULL;
    }

    size_t data_size = (size_t)hdr.stride * hdr.height;
    if (fread(img->buffer, 1, data_size, f) != data_size) {
        surface_free(img); free(img); fclose(f); return NULL;
    }

    fclose(f);
    return img;
}

/* Write decoded surface to cache file alongside source PNG size for future validation */
static void write_cache(const char *cache_path, const surface_t *img, uint32_t png_size) {
    FILE *f = fopen(cache_path, "wb");
    if (!f) return;

    boxart_cache_header_t hdr = {
        .png_size = png_size,
        .width    = img->width,
        .height   = img->height,
        .stride   = img->stride,
    };
    fwrite(&hdr, sizeof(hdr), 1, f);
    fwrite(img->buffer, 1, (size_t)img->stride * img->height, f);
    fclose(f);
}

/**
 * @brief PNG decoder callback for boxart image loading.
 */
static void png_decoder_callback(png_err_t err, surface_t *decoded_image, void *callback_data) {
    component_boxart_t *b = (component_boxart_t *)(callback_data);
    b->loading = false;
    b->image = decoded_image;

    if (err == PNG_OK && decoded_image && pending_cache_path[0]) {
        write_cache(pending_cache_path, decoded_image, pending_png_size);
        pending_cache_path[0] = '\0';
        pending_png_size = 0;
    }
}

#define DFS_BOXART_DIRECTORY    "rom:/boxart"

/* Map a grid image-view setting (settings.h grid_image_view_t) to a loader type. */
file_image_type_t ui_components_boxart_view_to_type(int view) {
    switch (view) {
        case GRID_IMAGE_BOX_3D:     return IMAGE_BOXART_3D;
        case GRID_IMAGE_CART_FRONT: return IMAGE_GAMEPAK_FRONT;
        case GRID_IMAGE_CART_3D:    return IMAGE_GAMEPAK_3D;
        case GRID_IMAGE_LOGO:       return IMAGE_LOGO;
        default:                    return IMAGE_BOXART_FRONT;
    }
}

/* Logical media type -> ROM DFS sprite basename (NULL = no baked art for type). */
static const char *dfs_type_name(file_image_type_t t) {
    switch (t) {
        case IMAGE_BOXART_FRONT:  return "front";
        case IMAGE_BOXART_3D:     return "box3d";
        case IMAGE_GAMEPAK_FRONT: return "cart";
        case IMAGE_GAMEPAK_3D:    return "cart3d";
        case IMAGE_LOGO:          return "logo";
        default:                  return NULL;
    }
}

/* Custom-folder PNG filename suffix per type (see /menu/n64ever/gameconfigs/). */
static const char *custom_type_suffix(file_image_type_t t) {
    switch (t) {
        case IMAGE_BOXART_FRONT:  return "-front";
        case IMAGE_BOXART_3D:     return "-3dbox";
        case IMAGE_GAMEPAK_FRONT: return "-cart";
        case IMAGE_GAMEPAK_3D:    return "-3dcart";
        case IMAGE_LOGO:          return "-logo";
        default:                  return NULL;
    }
}

/* SD-card metadata-folder PNG filename per type (NULL = no SD equivalent). */
static const char *metadata_type_filename(file_image_type_t t) {
    switch (t) {
        case IMAGE_GAMEPAK_FRONT: return "gamepak_front.png";
        case IMAGE_GAMEPAK_BACK:  return "gamepak_back.png";
        case IMAGE_BOXART_LEFT:   return "boxart_left.png";
        case IMAGE_BOXART_RIGHT:  return "boxart_right.png";
        case IMAGE_BOXART_BOTTOM: return "boxart_bottom.png";
        case IMAGE_BOXART_TOP:    return "boxart_top.png";
        case IMAGE_BOXART_FRONT:  return "boxart_front.png";
        default:                  return NULL; /* 3d box, 3d cart, logo: DFS/custom only */
    }
}

/* Fallback cascade per requested type. Product spec:
   box types prefer front > 3D box, then cart > 3D cart, then logo;
   cart types prefer cart > 3D cart > logo, then box; logo prefers
   logo > front > 3D box > cart > 3D cart. */
static const file_image_type_t *fallback_chain(file_image_type_t t, int *n) {
    static const file_image_type_t FRONT[]  = { IMAGE_BOXART_FRONT, IMAGE_BOXART_3D, IMAGE_GAMEPAK_FRONT, IMAGE_GAMEPAK_3D, IMAGE_LOGO };
    static const file_image_type_t BOX3D[]  = { IMAGE_BOXART_3D, IMAGE_BOXART_FRONT, IMAGE_GAMEPAK_FRONT, IMAGE_GAMEPAK_3D, IMAGE_LOGO };
    static const file_image_type_t CART[]   = { IMAGE_GAMEPAK_FRONT, IMAGE_GAMEPAK_3D, IMAGE_LOGO, IMAGE_BOXART_FRONT, IMAGE_BOXART_3D };
    static const file_image_type_t CART3D[] = { IMAGE_GAMEPAK_3D, IMAGE_GAMEPAK_FRONT, IMAGE_LOGO, IMAGE_BOXART_FRONT, IMAGE_BOXART_3D };
    static const file_image_type_t LOGO[]   = { IMAGE_LOGO, IMAGE_BOXART_FRONT, IMAGE_BOXART_3D, IMAGE_GAMEPAK_FRONT, IMAGE_GAMEPAK_3D };
    *n = sizeof(FRONT) / sizeof(FRONT[0]);
    switch (t) {
        case IMAGE_BOXART_3D:     return BOX3D;
        case IMAGE_GAMEPAK_FRONT: return CART;
        case IMAGE_GAMEPAK_3D:    return CART3D;
        case IMAGE_LOGO:          return LOGO;
        default:                  return FRONT;
    }
}

/* Attempt to load a PNG (cache-first, then decode). Returns true if the component
   was satisfied (image cached, or async decode started). */
static bool try_png(component_boxart_t *b, char *png_path, int max_w, int max_h) {
    uint32_t png_sz = get_file_size(png_path);
    if (png_sz == 0) return false;
    char cache_path[400];
    make_cache_path(cache_path, sizeof(cache_path), png_path);
    surface_t *cached = load_cache(cache_path, png_sz);
    if (cached) { b->loading = false; b->image = cached; return true; }
    if (png_decoder_start(png_path, max_w, max_h, png_decoder_callback, b) == PNG_OK) {
        strncpy(pending_cache_path, cache_path, sizeof(pending_cache_path) - 1);
        pending_cache_path[sizeof(pending_cache_path) - 1] = '\0';
        pending_png_size = png_sz;
        return true;
    }
    return false;
}

/* Optional sprites never use the asserting loader. On 4 MiB a scratch
   request returns the same native sprite, borrowed until the next decode. */
static cover_result_t load_dfs_sprite(const char *path, sprite_t **out, void *scratch, int capacity) {
    *out = NULL;
    FILE *f = fopen(path, "rb");
    if (!f) {
        if (errno == ENOMEM) return COVER_RAM;
        return (errno == EIO || errno == ENFILE || errno == EMFILE) ? COVER_READ : COVER_MISSING;
    }
    setbuf(f, NULL);
    int file_size = cover_file_size(f);
    if (!file_size) { fclose(f); return COVER_READ; }

    int sz = file_size;
    int need = 0;
    void *buf;
    if (scratch) {
        buf = scratch;
        need = capacity;
    } else {
        /* Full-size assets use the exact aligned decompression capacity. */
        (void)asset_loadf_into(f, &sz, NULL, &need);
        if (need <= 0 || fseek(f, 0, SEEK_SET) != 0) { fclose(f); return COVER_READ; }
        buf = memalign(32, (size_t)need);
        if (!buf) { fclose(f); return COVER_RAM; }
        sz = file_size;
    }
    bool ok = asset_loadf_into(f, &sz, buf, &need);
    fclose(f);
    sound_checkpoint();
    if (!ok || sz < (int)sizeof(sprite_t) || sz > need) {
        if (!scratch) free(buf);
        return ok ? COVER_READ : COVER_RAM;
    }
    sprite_t *spr = sprite_load_buf(buf, sz);
    if (!spr) {
        if (!scratch) free(buf);
        return COVER_FORMAT;
    }
    if (!scratch) spr->flags |= SPRITE_FLAGS_OWNEDBUFFER;
    *out = spr;
    return COVER_OK;
}

sprite_t *ui_components_try_sprite(const char *path) {
    sprite_t *spr;
    load_dfs_sprite(path, &spr, NULL, 0);
    return spr;
}

sprite_t *ui_components_try_sprite_into(const char *path, void *buf, int capacity) {
    if (!buf || capacity <= 0) return NULL;
    sprite_t *spr;
    load_dfs_sprite(path, &spr, buf, capacity);
    return spr;
}

/* Both memory configurations use this native-source draw. RDP sampling
   happens once, directly from the original sprite to the final display
   rectangle. In particular there is no intermediate thumbnail. */
static void draw_original(const surface_t *src, int threshold, int x, int y, int w, int h) {
    cover_fit_t fit = cover_fit(src->width, src->height, w, h);
    rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        rdpq_mode_alphacompare(threshold);
        rdpq_tex_blit(src, x + fit.x, y + fit.y,
                       &(rdpq_blitparms_t){ .scale_x = fit.scale, .scale_y = fit.scale });
    rdpq_mode_pop();
}

static char focus_path[64];
static surface_t focus_pixels;
static unsigned focus_backoff;

void ui_components_boxart_forget_focus(void) {
    focus_path[0] = '\0';
    focus_pixels = (surface_t){0};
    focus_backoff = 0;
}

/* The caller has submitted the display and owns the loading budget. No
   texture reads may outlive a change of the shared native focus buffer. */
static void begin_focus(const char *path) {
    if (focus_pixels.buffer) rspq_wait();
    ui_components_boxart_forget_focus();
    strcpy(focus_path, path); /* same bounded path[64] as try_dfs_sprite */
}

bool ui_components_boxart_prepare_focus(component_boxart_t *b, cover_work_t *work) {
    if (!work || !b || !b->source_path) return false;
    if (!strcmp(focus_path, b->source_path)) {
        if (focus_pixels.buffer) return false;
        if (focus_backoff) { --focus_backoff; return false; }
    }
    begin_focus(b->source_path);
    sprite_t *spr;
    if (load_dfs_sprite(b->source_path, &spr, work->focus.bytes, sizeof(work->focus.bytes)) == COVER_OK)
        focus_pixels = sprite_get_pixels(spr);
    else
        focus_backoff = 90;
    return true;
}

/* Render once from the native original after submitting the current frame.
   draw_tile already paints a black background. Omit just the black margins
   and put the result back at the exact same offset, with no second scaling. */
static void cache_display_cell(component_boxart_t *b, surface_t *dst, const surface_t *src,
                               int w, int h, cover_reuse_t *reuse) {
    b->cell_w = w;
    b->cell_h = h;
    cover_rect_t rect = cover_rect(src->width, src->height, w, h);
    unsigned size = cover_bytes(rect.w, rect.h);
    void *buffer = NULL;
    if (reuse && reuse->pixels) {
        /* Same-size slots rotate without heap churn. Never truncate a
           different-aspect tile to fit its predecessor's allocation. */
        if (reuse->size == size) buffer = reuse->pixels;
        else free(reuse->pixels);
        reuse->pixels = NULL;
    }
    if (!buffer) buffer = memalign(64, size);
    if (!buffer) return;
    void *reserve = malloc(40 * 1024);
    if (!reserve) { free(buffer); return; }
    free(reserve);
    data_cache_hit_writeback_invalidate(buffer, size);
    *dst = surface_make(buffer, FMT_RGBA16, rect.w, rect.h, cover_stride(rect.w));
    rdpq_attach_clear(dst, NULL);
    draw_original(src, ui_components_boxart_alpha_threshold(b),
                  -(w-rect.w)/2, -(h-rect.h)/2, w, h);
    rdpq_detach_wait();   /* RDP finished reading the shared native source */
}

/* Remove only symmetric empty borders from a zoom frame. Retain the
   original on-screen tile as a floor and avoid guessing geometry from a
   4 MiB cached thumbnail, which may have its own padding and stride. */
cover_rect_t ui_components_zoom_frame(const component_boxart_t *b, int w, int h, int grow) {
    int max_w = w + 2*grow, max_h = h + 2*grow;
    cover_rect_t full = {max_w, max_h};
    if (!b || b->loading || !b->image) return full;
    const surface_t *src = b->image;
    if (b->source_path) {
        if (strcmp(focus_path, b->source_path)) return full;
        src = &focus_pixels;
    }
    if (!src->buffer || !src->width || !src->height) return full;
    cover_rect_t rect = cover_rect(src->width, src->height, max_w, max_h);
    if (rect.w < w) rect.w = w;
    if (rect.h < h) rect.h = h;
    return rect;
}

/* Used by both the gallery and popup backdrops. Never fetch, decompress,
   allocate or wait here, including when a display copy did not fit. */
bool ui_components_boxart_blit(component_boxart_t *b, int x, int y, int w, int h,
                              bool zoom) {
    if (!b || b->loading || !b->image) return false;
    const surface_t *s = b->image;
    if (!b->source_path) {
        if (!s->buffer) return false;
        draw_original(s, ui_components_boxart_alpha_threshold(b), x, y, w, h);
        return true;
    }
    if (zoom && focus_pixels.buffer && !strcmp(focus_path, b->source_path)) {
        draw_original(&focus_pixels, ui_components_boxart_alpha_threshold(b), x, y, w, h);
        return true;
    }
    /* On the first frame after a selection change, center the resident
       1:1 copy while the new original waits for its turn after detach. */
    if (!s->buffer || (zoom ? (w < b->cell_w || h < b->cell_h) :
            !cover_can_copy(b->cell_w, b->cell_h, w, h, false))) return false;
    rdpq_mode_push();
        rdpq_set_mode_copy(false);
        rdpq_tex_blit(s, x + (w - s->width) / 2, y + (h - s->height) / 2, NULL);
    rdpq_mode_pop();
    return true;
}

static cover_result_t try_dfs_sprite(component_boxart_t *b, const char *game_code,
                                     file_image_type_t t, cover_request_t *request) {
    cover_scratch_t *scratch = request ? request->scratch : NULL;
    const char *tn = dfs_type_name(t);
    if (!tn) return COVER_MISSING;

    /* Attempt order: the ROM's own region first, then the common region bytes. */
    static const char region_candidates[] = { 'E', 'P', 'J', 'U', 'A', 'X', 'F', 'D', 'I', 'S' };
    char order[1 + sizeof(region_candidates)];
    int no = 0;
    order[no++] = game_code[3];
    for (size_t i = 0; i < sizeof(region_candidates); i++) {
        if (region_candidates[i] != game_code[3]) order[no++] = region_candidates[i];
    }

    char path[64];
    for (int i = 0; i < no; i++) {
        snprintf(path, sizeof(path), DFS_BOXART_DIRECTORY"/%c%c%c%c/%s.sprite",
                 game_code[0], game_code[1], game_code[2], order[i], tn);
        sprite_t *spr;
        cover_result_t result = load_dfs_sprite(path, &spr, scratch, sizeof(*scratch));
        if (result == COVER_MISSING) continue;
        if (result != COVER_OK) return result;
        surface_t *s = calloc(1, sizeof(*s));
        if (!s) {
            if (!scratch) sprite_free(spr);
            return COVER_RAM;
        }
        surface_t pixels = sprite_get_pixels(spr);
        if (scratch) {
            if (surface_get_format(&pixels) != FMT_RGBA16 ||
                request->cell_w <= 0 || request->cell_h <= 0) {
                free(s);
                return COVER_FORMAT;
            }
            b->source_path = strdup(path);
            if (!b->source_path) { free(s); return COVER_RAM; }
            cache_display_cell(b, s, &pixels, request->cell_w, request->cell_h, request->reuse);
            if (request->selected) {
                /* The request already owns the focus buffer. Use the same
                   decode for its 1:1 copy, hover and Inspect. */
                strcpy(focus_path, path);
                focus_pixels = pixels;
            }
        } else {
            *s = pixels;
            b->sprite = spr;
        }
        b->image = s;
        b->loading = false;
        return COVER_OK;
    }
    return COVER_MISSING;
}

/* Attempt to load an SD-card metadata-folder PNG for the given code+type. `stem` (the ROM's own
   filename, no extension/path) is the fallback identity for ROMs with no matching code-keyed art
   directory -- homebrew and ROM hacks routinely share a generic/duplicated header code, so a
   per-code folder either collides or never matches; keying by the ROM's own filename instead
   gives every such ROM a stable, distinct art slot under the same homebrew/ directory. */
static bool try_metadata_png(component_boxart_t *b, const char *storage_prefix,
                             const char *game_code, const char *rom_title, const char *stem,
                             file_image_type_t t) {
    const char *filename = metadata_type_filename(t);
    if (!filename) return false;

    char boxart_path[300];
    path_t *path = path_init(storage_prefix, METADATA_BASE_DIRECTORY);

    if (game_code[1] == 'E' && game_code[2] == 'D' && rom_title) {
        char safe_title[21];
        memcpy(safe_title, rom_title, 20);
        safe_title[20] = '\0';
        snprintf(boxart_path, sizeof(boxart_path), HOMEBREW_ID_SUBDIRECTORY"/%s", safe_title);
        path_push(path, boxart_path);
    } else {
        snprintf(boxart_path, sizeof(boxart_path), "%c/%c/%c/%c", game_code[0], game_code[1], game_code[2], game_code[3]);
        path_push(path, boxart_path);
        if (!directory_exists(path_get(path))) path_pop(path);
        if (!directory_exists(path_get(path))) {
            path_free(path);
            path = path_init(storage_prefix, OLD_BOXART_DIRECTORY);
            path_push(path, boxart_path);
            if (!directory_exists(path_get(path))) path_pop(path);
        }
        /* No code-keyed directory anywhere -- fall back to a filename-keyed homebrew slot. */
        if (!directory_exists(path_get(path)) && stem && stem[0]) {
            path_free(path);
            path = path_init(storage_prefix, METADATA_BASE_DIRECTORY);
            snprintf(boxart_path, sizeof(boxart_path), HOMEBREW_ID_SUBDIRECTORY"/%s", stem);
            path_push(path, boxart_path);
        }
    }

    bool ok = false;
    if (directory_exists(path_get(path))) {
        path_push(path, (char *)filename);
        ok = try_png(b, path_get(path), BOXART_WIDTH_MAX, BOXART_HEIGHT_MAX);
    }
    path_free(path);
    return ok;
}

/**
 * @brief Initialize and load the boxart component for a game.
 *
 * For the requested view, walks the fallback chain; for each candidate type it
 * tries, in priority order: a custom-folder PNG override, the built-in ROM DFS
 * sprite, then an SD-card metadata PNG. Returns the first that loads, or NULL if
 * no media exists for the game at all (caller shows the title text instead).
 */
int ui_components_boxart_alpha_threshold(const component_boxart_t *b) {
    /* N64 3D-cart AND logo art have soft anti-aliased edges on a transparent field; a 1-bit cutout
       draws that faint fringe opaque (the "eaten/haloed" look). A higher threshold crops the fringe
       for a clean edge. Other types -- and all 64DD disk/expansion art -- stay at 1. */
    return (b && (b->type == IMAGE_GAMEPAK_3D || b->type == IMAGE_LOGO) && !b->is_dd) ? 128 : 1;
}

component_boxart_t *ui_components_boxart_init(const char *storage_prefix, const char *game_code, const char *rom_title, const char *rom_path_hint, file_image_type_t current_image_view, bool use_custom) {
    cover_request_t request = { .allow_png = true };
    return ui_components_boxart_init_grid(storage_prefix, game_code, rom_title, rom_path_hint,
                                           current_image_view, use_custom, &request);
}

component_boxart_t *ui_components_boxart_init_grid(const char *storage_prefix, const char *game_code, const char *rom_title, const char *rom_path_hint, file_image_type_t current_image_view, bool use_custom, cover_request_t *request) {
    if (request->selected && request->scratch) begin_focus("");
    request->result = COVER_OK;
    component_boxart_t *b = calloc(1, sizeof(*b));
    if (!b) { request->result = COVER_RAM; return NULL; }
    b->loading = true;
    b->is_dd = (game_code && (game_code[0] == 'D' || game_code[0] == 'E'));  /* 64DD disk/expansion */

    /* Derive the SD prefix and ROM filename stem for custom-folder lookups. */
    char sd_prefix[16] = "sd:";
    char stem[256] = "";
    if (rom_path_hint && rom_path_hint[0]) {
        const char *colon = strchr(rom_path_hint, ':');
        if (colon) {
            size_t plen = (size_t)(colon - rom_path_hint + 1);
            if (plen < sizeof(sd_prefix)) { memcpy(sd_prefix, rom_path_hint, plen); sd_prefix[plen] = '\0'; }
        }
        const char *slash = strrchr(rom_path_hint, '/');
        const char *fname = slash ? slash + 1 : rom_path_hint;
        strncpy(stem, fname, sizeof(stem) - 1); stem[sizeof(stem) - 1] = '\0';
        char *dot = strrchr(stem, '.'); if (dot) *dot = '\0';
    }

    /* Special-edition art redirect: a ROM that reuses another game's NUS code (e.g. OoT
       Master Quest, which ships under the regular OoT codes CZLE/NZLP) gets its own baked
       art under a distinct DFS key, matched on the filename rather than the colliding code. */
    const char *dfs_code = game_code;
    if (stem[0]) {
        int si = game_special_match(stem);
        if (si >= 0) {
            const game_special_t *sp = game_special_get(si);
            if (sp && sp->art_code) dfs_code = sp->art_code;
        }
    }

    int chain_n;
    const file_image_type_t *chain = fallback_chain(current_image_view, &chain_n);

    for (int i = 0; i < chain_n; i++) {
        file_image_type_t t = chain[i];
        b->type = t;   /* record the type actually loaded (a success returns from this iteration) */

        /* 1. Custom-folder PNG override (beats built-in art). Gated by the
           "Use custom files" setting — skipping these SD probes when off is a big
           speed win, since they almost always miss. */
        if ((request->allow_png || request->prefetch) && use_custom && stem[0]) {
            char cpath[400];
            const char *suf = custom_type_suffix(t);
            if (suf) {
                snprintf(cpath, sizeof(cpath), "%s/menu/n64ever/gameconfigs/%s%s.png", sd_prefix, stem, suf);
                if (request->prefetch) {
                    if (get_file_size(cpath)) {
                        request->result = COVER_DEFER;
                        free(b);
                        return NULL;
                    }
                } else if (try_png(b, cpath, 1024, 1024)) return b;
            }
            /* (Legacy /menu/custom PNG probes dropped: the boot migration relocates all custom
               art to /menu/n64ever, so they were wasted SD opens on every cover load.) */
        }

        /* 2. Built-in ROM DFS sprite (special-edition redirect applied). */
        cover_result_t result = try_dfs_sprite(b, dfs_code, t, request);
        if (result == COVER_OK) return b;
        if (result != COVER_MISSING) {
            request->result = result;
            free(b);
            return NULL;
        }

        /* Don't run slow metadata probes or queue the shared PNG decoder
           off screen. Resolve the same fallback chain when the tile enters. */
        /* A missing ROM-only 3D cover can prefetch the front immediately.
           No SD metadata file exists for 3D art. Custom PNGs were checked above. */
        if (t == IMAGE_BOXART_3D) continue;
        if (request->prefetch) {
            request->result = COVER_DEFER;
            free(b);
            return NULL;
        }

        /* 3. SD-card metadata-folder PNG. */
        if (request->allow_png &&
            try_metadata_png(b, storage_prefix, game_code, rom_title, stem, t)) return b;
    }

    request->result = COVER_MISSING;
    free(b);
    return NULL;
}

/* Screensaver-only exact ROM lookup: never calls custom or SD metadata
   loaders, the PNG decoder, or the per-game INI system. */
bool ui_components_boxart_load_baked(const char code[4], file_image_type_t type,
                                      cover_scratch_t *slot, surface_t *out) {
    const char *name = dfs_type_name(type);
    if (!name || !slot || !out) return false;
    char path[64];
    snprintf(path, sizeof(path), DFS_BOXART_DIRECTORY"/%.4s/%s.sprite", code, name);
    sprite_t *spr = ui_components_try_sprite_into(path, slot->bytes, sizeof(*slot));
    if (!spr) return false;
    *out = sprite_get_pixels(spr);
    return out->width && out->height && surface_get_format(out) == FMT_RGBA16;
}

/**
 * @brief Free the boxart component and its resources.
 */
void ui_components_boxart_free(component_boxart_t *b) {
    if (b) {
        if (b->loading) {
            png_decoder_abort();
        }
        if (b->source_path) {
            free(b->source_path);
            free(b->image->buffer);
            free(b->image);
        } else if (b->sprite) {
            /* Sprite-backed: the surface struct references the sprite's buffer,
               so free only the struct here and release the sprite separately. */
            if (b->image) free(b->image);
            sprite_free(b->sprite);
        } else if (b->image) {
            surface_free(b->image);
            free(b->image);
        }
        free(b);
    }
}

/**
 * @brief Draw the boxart image or a loading placeholder.
 */
void ui_components_boxart_draw(component_boxart_t *b) {
    if (b && b->image) {
        int box_x = BOXART_X;
        int box_y = BOXART_Y;
        rdpq_mode_push();
        rdpq_set_mode_copy(false);
        if (b->image->width <= BOXART_WIDTH_MAX && b->image->height <= BOXART_HEIGHT_MAX) {
            /* Pre-scaled database images: snap to their designated display positions */
            if (b->image->height == BOXART_HEIGHT_MAX) {
                box_x = BOXART_X_JP;
                box_y = BOXART_Y_JP;
            } else if (b->image->width == BOXART_WIDTH_DD && b->image->height == BOXART_HEIGHT_DD) {
                box_x = BOXART_X_DD;
                box_y = BOXART_Y_DD;
            }
            rdpq_tex_blit(b->image, box_x, box_y, NULL);
        } else {
            /* Large sidecar image: scale to fit the standard boxart display area */
            float sx = (float)BOXART_WIDTH / b->image->width;
            float sy = (float)BOXART_HEIGHT / b->image->height;
            float scale = sx < sy ? sx : sy;
            int draw_w = (int)(b->image->width  * scale);
            int draw_h = (int)(b->image->height * scale);
            int off_x  = (BOXART_WIDTH  - draw_w) / 2;
            int off_y  = (BOXART_HEIGHT - draw_h) / 2;
            rdpq_tex_blit(b->image,
                BOXART_X + off_x, BOXART_Y + off_y,
                &(rdpq_blitparms_t){ .scale_x = scale, .scale_y = scale });
        }
        rdpq_mode_pop();
    } else {
        ui_components_box_draw(
            BOXART_X,
            BOXART_Y,
            BOXART_X + BOXART_WIDTH,
            BOXART_Y + BOXART_HEIGHT,
            BOXART_LOADING_COLOR
        );
    }
}
