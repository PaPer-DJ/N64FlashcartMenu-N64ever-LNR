#include <libdragon.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "fonts.h"
#include "utils/fs.h"

static rdpq_font_t *classic, *atkinson, *current_font;
static unsigned revision;
unsigned fonts_revision(void) { return revision; }
bool fonts_is_custom(void) { return current_font && !classic; }
bool fonts_is_classic(void) { return current_font == classic; }

/* Called only during startup. The SDK's normal loader asserts on OOM.
   Probe optional assets first and keep the loaded buffer for this boot.
   Both font data and RSP upload blocks live for the lifetime of the menu. */
static rdpq_font_t *try_font(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    setbuf(f, NULL);
    struct stat st;
    int need = 0, size;
    void *buf = NULL;
    if (fstat(fileno(f), &st) || st.st_size < 32 || st.st_size > get_memory_size())
        goto fail;
    size = st.st_size;
    (void)asset_loadf_into(f, &size, NULL, &need);
    if (need <= 0 || need > get_memory_size() || fseek(f, 0, SEEK_SET)) goto fail;
    buf = memalign(32, need);
    size = st.st_size;
    if (!buf || !asset_loadf_into(f, &size, buf, &need) ||
        size < 100 || size > need || memcmp(buf, "FNT\x0b", 4)) goto fail;
    fclose(f);
    return rdpq_font_load_buf(buf, size);
fail:
    free(buf);
    fclose(f);
    return NULL;
}

/* Prepare every style once, including styles used only by the footer or
   the welcome animation. No style tables grow during a live switch. */
static void prepare_styles(rdpq_font_t *font) {
    rdpq_font_style(font, STL_DEFAULT, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0xFF, 0xFF, 0xFF) }));
    rdpq_font_style(font, STL_GREEN,   &((rdpq_fontstyle_t) { .color = RGBA32(0x70, 0xFF, 0x70, 0xFF) }));
    rdpq_font_style(font, STL_BLUE,    &((rdpq_fontstyle_t) { .color = RGBA32(0x70, 0xBC, 0xFF, 0xFF) }));
    rdpq_font_style(font, STL_YELLOW,  &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0xFF, 0x70, 0xFF) }));
    rdpq_font_style(font, STL_ORANGE,  &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0x99, 0x00, 0xFF) }));
    rdpq_font_style(font, STL_RED,     &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0x40, 0x40, 0xFF) }));
    rdpq_font_style(font, STL_GRAY,    &((rdpq_fontstyle_t) { .color = RGBA32(0xA0, 0xA0, 0xA0, 0xFF) }));

    /* Pre-register the welcome animation slots as well. */
    for (int i = 0; i < STL_RAINBOW_COUNT; i++) {
        rdpq_font_style(font, STL_RAINBOW_BASE + i, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0xFF, 0xFF, 0xFF) }));
    }

    rdpq_font_style(font, STL_KEY_INK, &((rdpq_fontstyle_t) { .color = RGBA32(15, 25, 45, 255) }));
}

void fonts_set_style_color(uint8_t style_id, color_t color) {
    if (current_font)
        rdpq_font_style(current_font, style_id, &((rdpq_fontstyle_t){ .color = color }));
}

static void bind_font(rdpq_font_t *font) {
    if (current_font == font) return;
    if (current_font) rdpq_text_unregister_font(FNT_DEFAULT);
    rdpq_text_register_font(FNT_DEFAULT, font);
    current_font = font;
    ++revision;
}

void fonts_init(char *custom_path, bool use_legacy_font) {
    if (custom_path && *custom_path && file_exists(custom_path)) {
        rdpq_font_t *custom = try_font(custom_path);
        if (custom) {
            prepare_styles(custom);
            bind_font(custom);
            return;
        }
    }
    classic = rdpq_font_load("rom:/Firple-Bold.font64");
    prepare_styles(classic);
    atkinson = try_font("rom:/LNRAccess-Bold.font64");
    if (atkinson) prepare_styles(atkinson);
    bind_font(use_legacy_font || !atkinson ? classic : atkinson);
}

bool fonts_select(bool use_classic) {
    rdpq_font_t *target = use_classic ? classic : atkinson;
    if (!target) return false;
    bind_font(target);
    return true;
}
