#ifndef LNR_BUTTON_BAR_H
#define LNR_BUTTON_BAR_H

/* Footer layout. Keep button prefixes ASCII and use UTF-8 for captions. The
   custom-font fallback also bounds a row whose natural width exceeds 556. */
enum { KEY_D = 24, KEY_GAP = 4, KEY_COUNT = 5, KEY_MIN_SPACE = 8 };
typedef struct {
    const char *label;
    int16_t x, width, left, key_dx, key_dy;
    bool clipped,save_icon;
} key_hint_t;
typedef struct {
    key_hint_t hints[KEY_COUNT];
    unsigned revision;
    int count, baseline;
    int font;
} key_bar_t;

static void key_bar_layout(key_bar_t *bar, const char *const *labels, unsigned revision) {
    bar->font = FNT_DEFAULT;
    int margin = TEXT_MARGIN_HORIZONTAL;
    int first = VISIBLE_AREA_X0 + margin;
    int span = VISIBLE_AREA_WIDTH - 2 * margin;
    int total = 0;
    const rdpq_font_t *font = rdpq_text_get_font(bar->font);
    rdpq_font_gmetrics_t cap = {0};
    rdpq_font_get_glyph_metrics(font, 'A', &cap);
    bar->baseline = (KEY_D - cap.y0 - cap.y1) / 2;
    bar->revision = revision;
    bar->count = 0;
    for (int i = 0; i < KEY_COUNT; ++i) {
        const char *label = labels[i];
        if (!label || !label[0]) continue;
        key_hint_t *h = &bar->hints[bar->count++];
        h->label = label;
        rdpq_font_gmetrics_t glyph = cap;
        rdpq_font_get_glyph_metrics(font, (unsigned char)label[0], &glyph);
        h->key_dx = (KEY_D - glyph.x0 - glyph.x1) / 2;
        h->key_dy = (KEY_D - glyph.y0 - glyph.y1) / 2;

        /* Same metrics and kerning as the renderer. The builder receives
           its own bounded storage including the trailing sentinel. */
        const char *text = label + 3;
        enum { MAX_HINT = 32 };
        uint8_t bytes[sizeof(rdpq_paragraph_t) + (MAX_HINT+1)*sizeof(rdpq_paragraph_char_t)]
            __attribute__((aligned(8)));
        rdpq_paragraph_t *p = (rdpq_paragraph_t *)(void *)bytes;
        p->capacity = MAX_HINT;
        p->flags = 0;
        rdpq_paragraph_builder_begin(NULL, bar->font, p);
        rdpq_paragraph_builder_span(text, strnlen(text, MAX_HINT));
        p = rdpq_paragraph_builder_end();
        h->left = (int)p->bbox.x0;
        h->width = (int)(p->bbox.x1 - p->bbox.x0) + 1;
        h->save_icon=label[0]=='C' && strstr(text,"Saves")!=NULL;
        if(h->save_icon) h->width+=20;
        h->clipped = false;
        total += h->width;
    }
    int n = bar->count;
    if (!n) return;
    int free_width = span - n * (KEY_D + KEY_GAP);
    int available = free_width - (n-1)*KEY_MIN_SPACE;
    if (total > available) {
        int weight = total;
        total = 0;
        for (int i = 0; i < n; ++i) {
            key_hint_t *h = &bar->hints[i];
            h->width = h->width * available / weight;
            h->clipped = true;
            total += h->width;
        }
    }
    int x = first;
    for (int i = 0; i < n; ++i) {
        key_hint_t *h = &bar->hints[i];
        h->x = x + (n == 1 ? (free_width-total)/2 : i*(free_width-total)/(n-1));
        x += KEY_D + KEY_GAP + h->width;
    }
}
#endif
