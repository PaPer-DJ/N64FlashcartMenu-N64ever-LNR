#include "menu/ui_language.h"
#include <stdio.h>
#include <string.h>

#include "views.h"
#include "../sound.h"
#include "../ui_components/constants.h"

#ifndef MENU_VERSION
#define MENU_VERSION "Unknown"
#endif

#ifndef BUILD_TIMESTAMP
#define BUILD_TIMESTAMP "Unknown"
#endif

#ifndef LIBDRAGON_VERSION
#define LIBDRAGON_VERSION ""
#endif

/* Upstream N64FlashcartMenu version this fork is based on (nearest git tag), baked by
   build-rom.sh. Fallback to the last known base if a build doesn't pass it. */
#ifndef MENU_BASE_VERSION
#define MENU_BASE_VERSION "V0.3.2"
#endif

/* Identify official builds on the first line in the selected language. */
#ifdef LNR_STABLE
#define LNR_TITLE_EN "N64ever-LNR " MENU_VERSION " STABLE"
#define LNR_TITLE_ES "N64ever-LNR " MENU_VERSION " ESTABLE"
#else
#define LNR_TITLE_EN "N64ever-LNR " MENU_VERSION
#define LNR_TITLE_ES "N64ever-LNR " MENU_VERSION
#endif

/* One scrollable list inside the system black/rainbow popup, over the live screensaver. */
#define CR_BOX_W        340       /* narrower popup; still clears the 242px logo + padding */
#define CR_BOX_H        352
#define CR_PAD          18
#define CR_GAP          10        /* logo -> text gap */
#define CR_SCROLL_STEP  26

static sys_version_t sdk_version = {0};
static sprite_t *cr_logo = NULL;
static int       cr_scroll = 0;
static rdpq_paragraph_t *cr_text = NULL;

static void process (menu_t *menu) {
    if (menu->actions.back) {
        view_grid_screensaver_end(menu);          /* stop the background marquee (frees its RAM) */
        cr_scroll = 0;
        sound_play_effect(SFX_EXIT);
        menu->next_mode = menu->load.load_return_mode ? menu->load.load_return_mode : MENU_MODE_BROWSER;
        menu->load.load_return_mode = 0;
        return;
    }
    /* Scroll the one list (clamped in draw, where the content height is known). */
    if (menu->actions.go_down) { cr_scroll += CR_SCROLL_STEP; sound_play_effect(SFX_CURSOR); }
    if (menu->actions.go_up)   { cr_scroll -= CR_SCROLL_STEP; sound_play_effect(SFX_CURSOR); }
}

/* The names and build strings stay constant until the popup is closed. */
static rdpq_paragraph_t *build_credits(void) {
    /* libdragon version: build-time value, else the rompak section, else unknown. */
    char libdragon_str[80];
    if (LIBDRAGON_VERSION[0] != '\0') {
        snprintf(libdragon_str, sizeof(libdragon_str), "%s", LIBDRAGON_VERSION);
    } else if (sdk_version.branch[0] || sdk_version.hash[0]) {
        snprintf(libdragon_str, sizeof(libdragon_str), "%s%s (%s, %.7s)",
                 sdk_version.branch, sdk_version.dirty ? "*" : "",
                 sdk_version.commit_date, sdk_version.hash);
    } else {
        snprintf(libdragon_str, sizeof(libdragon_str), UI("unknown", "sin dato"));
    }

    /* The popup has 304 px of text width. Break repository URLs at the slash
       so each segment also fits the wider of the two supplied fonts. */
    char body[1400];
    snprintf(body, sizeof(body),
        UI(
           LNR_TITLE_EN "\n"
        "PaPer-DJ / LaNaveRETRO\n"
        "SummerCart64 optimizations,\n"
        "cover prefetch and 3D screensaver.\n"
        "https://github.com/PaPer-DJ/\n"
        "N64FlashcartMenu-N64ever-LNR\n"
        "\n"
        "Based on the N64ever fork by\n"
        "Kunstbanause.\n"
        "\n"
        "N64ever fork by Bjerreman and contributors,\n"
        "based on N64FlashcartMenu\n"
        "by Robin Jones (NetworkFusion) and Mateusz\n"
        "Faderewski (Polprzewodnikowy), and all\n"
        "contributors.\n"
        "\n"
        "Original N64ever by Bjerreman\n"
        "https://github.com/bjerreman\n"
        "N64FlashcartMenu-N64ever - steal my code,\n"
        "this is my only planned release.\n"
        "\n"
        "Original project:\n"
        "https://github.com/\n"
        "Polprzewodnikowy/\n"
        "N64FlashcartMenu\n"
        "\n"
        "Licensed under the GNU AGPL-3.0 License.\n"
        "\n"
        "OSS: libdragon, libspng, minimp3, miniz,\n"
        "Firple (negset) and\nAtkinson Hyperlegible\n(Braille Institute).\n"
        "\n"
        "N64ever-LNR build:  %s\n"
        "Based on N64FlashcartMenu:  %s\n"
        "Build timestamp:  %s\n"
        "libdragon SDK:\n"
        "%s\n",
           LNR_TITLE_ES "\n"
        "PaPer-DJ / LaNaveRETRO\n"
        "Mejoras para SummerCart64,\n"
        "precarga y salvapantallas 3D.\n"
        "https://github.com/PaPer-DJ/\n"
        "N64FlashcartMenu-N64ever-LNR\n"
        "\n"
        "Basada en la versión de N64ever de\n"
        "Kunstbanause.\n"
        "\n"
        "N64ever de Bjerreman y colaboradores,\n"
        "basado en N64FlashcartMenu\n"
        "de Robin Jones (NetworkFusion), Mateusz\n"
        "Faderewski (Polprzewodnikowy) y todos\n"
        "sus colaboradores.\n"
        "\n"
        "N64ever original de Bjerreman\n"
        "https://github.com/bjerreman\n"
        "N64FlashcartMenu-N64ever. Usad mi código,\n"
        "es la única versión que tengo prevista.\n"
        "\n"
        "Proyecto original\n"
        "https://github.com/\n"
        "Polprzewodnikowy/\n"
        "N64FlashcartMenu\n"
        "\n"
        "Licencia GNU AGPL-3.0.\n"
        "\n"
        "Software libre: libdragon, libspng, minimp3, miniz,\n"
        "Firple (negset) y\nAtkinson Hyperlegible\n(Braille Institute).\n"
        "\n"
        "Versión N64ever-LNR: %s\n"
        "Basado en N64FlashcartMenu: %s\n"
        "Compilación: %s\n"
        "SDK de libdragon\n"
        "%s\n"),
        MENU_VERSION, MENU_BASE_VERSION, BUILD_TIMESTAMP, libdragon_str);

    int nbytes = (int)strlen(body);
    return rdpq_paragraph_build(&(rdpq_textparms_t) {
        .width        = CR_BOX_W - 2 * CR_PAD,
        .height       = 4000,         /* unconstrained: measure the full block */
        .align        = ALIGN_LEFT,
        .valign       = VALIGN_TOP,
        .wrap         = WRAP_WORD,
        .line_spacing = TEXT_LINE_SPACING_ADJUST,
    }, FNT_DEFAULT, body, &nbytes);
}

static void draw (menu_t *menu, surface_t *d) {
    rdpq_attach(d, NULL);

    /* Clear to black FIRST: the screensaver only paints tiles (no full clear), so without this
       the previous frame's grid content -- covers AND its action bar -- bleeds through every gap
       the marquee doesn't cover. */
    ui_components_background_draw();

    /* Animated background: the grid's cover-art screensaver marquee. */
    view_grid_screensaver_frame(menu);

    /* System black popup + animated rainbow rim, centred. */
    ui_components_dialog_draw(CR_BOX_W, CR_BOX_H);
    int bx0 = DISPLAY_CENTER_X - CR_BOX_W / 2;
    int by0 = DISPLAY_CENTER_Y - CR_BOX_H / 2;
    int cx0 = bx0 + CR_PAD,            cy0 = by0 + CR_PAD;
    int cx1 = bx0 + CR_BOX_W - CR_PAD, cy1 = by0 + CR_BOX_H - CR_PAD;
    int ch = cy1 - cy0;

    int text_h = cr_text->bbox.y1 - cr_text->bbox.y0;

    int logo_h = cr_logo ? cr_logo->height : 0;

    /* Clamp scroll now that the content height is known. */
    int content_h = logo_h + CR_GAP + text_h;
    int maxscroll = content_h > ch ? content_h - ch : 0;
    if (cr_scroll < 0)         cr_scroll = 0;
    if (cr_scroll > maxscroll) cr_scroll = maxscroll;

    /* Clip the list to the box interior; scroll by offsetting y. */
    rdpq_set_scissor(cx0, cy0, cx1, cy1);
    int y = cy0 - cr_scroll;
    if (y + logo_h > cy0) ui_components_draw_logo(cr_logo, y);
    rdpq_paragraph_render(cr_text, cx0, y + logo_h + CR_GAP - cr_text->bbox.y0);
    rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);

    rdpq_detach_show();
}

void view_credits_init (menu_t *menu) {
    sys_get_version(&sdk_version);
    /* Make room for the label and text before allocating marquee images. */
    if (get_memory_size() < (8 << 20)) view_grid_release_boxart();
    cr_logo = ui_components_load_logo();
    if (!cr_logo && get_memory_size() >= (8 << 20)) {
        view_grid_release_boxart();
        cr_logo = ui_components_load_logo();
    }
    cr_text = build_credits();
    cr_scroll = 0;
    view_grid_screensaver_begin(menu);            /* start the animated background */
}

void view_credits_display (menu_t *menu, surface_t *display) {
    process(menu);
    draw(menu, display);
    if (menu->mode != menu->next_mode) {
        rspq_wait();
        if (cr_logo) sprite_free(cr_logo);
        cr_logo = NULL;
        rdpq_paragraph_free(cr_text);
        cr_text = NULL;
    }
}
