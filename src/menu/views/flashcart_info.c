#include "menu/ui_language.h"
#include "views.h"
#include "../sound.h"
#include <libcart/cart.h>


static inline const char *format_boolean_type (bool bool_value) {
    return bool_value ? UI("Supported", "Compatible") : UI("Unsupported", "No compatible");
}

static const char *format_cart_type () {
    switch (cart_type) {
        case CART_CI:
            return "64drive";

        case CART_EDX:
            return UI("Series X EverDrive-64", "EverDrive-64 serie X");

        case CART_ED:
            return UI("Series V EverDrive-64", "EverDrive-64 serie V");

        case CART_SC:
            return "SummerCart64";

        default:        // Probably emulator
            return UI("Emulator?", "¿Emulador?");
    }
}

static const char *format_cart_version () {
    flashcart_firmware_version_t version = flashcart_get_firmware_version();
    static char buffer[16];
    snprintf(buffer, sizeof(buffer), "%u.%u.%lu", version.major, version.minor, version.revision);
    return buffer;
}

static void process (menu_t *menu) {
    /* Both A and B exit this info popup. */
    if (menu->actions.back || menu->actions.enter) {
        sound_play_effect(SFX_EXIT);
        menu->next_mode = menu->load.load_return_mode ? menu->load.load_return_mode : MENU_MODE_BROWSER;
        menu->load.load_return_mode = 0;
    }
}

static void draw (menu_t *menu, surface_t *d) {
    rdpq_attach(d, NULL);

    /* Grid backdrop is standard for these popups (regardless of entry point). */
    view_games_grid_draw_background(menu, d);

    /* Compact popup instead of a full-screen panel. */
    ui_components_messagebox_draw(
        UI(
           "Flashcart Information\n"
        "\n"
        "Type: %s\n"
        "Firmware: %s\n"
        "\n"
        "Virtual 64DD:     %s\n"
        "Real Time Clock:  %s\n"
        "USB Debugging:    %s\n"
        "Automatic CIC:    %s\n"
        "Region Detection: %s\n"
        "Save Writeback:   %s\n"
        "Auto F/W Updates: %s\n"
        "Fast ROM Reboots: %s",
           "Información del cartucho\n"
        "\n"
        "Tipo: %s\n"
        "Firmware: %s\n"
        "\n"
        "64DD virtual:   %s\n"
        "Reloj (RTC):    %s\n"
        "Depuración USB: %s\n"
        "CIC automático: %s\n"
        "Detectar región: %s\n"
        "Guardar partida: %s\n"
        "Actualización automática: %s\n"
        "Reinicio rápido: %s"),
        format_cart_type(),
        format_cart_version(),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_64DD)),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_RTC)),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_USB)),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_AUTO_CIC)),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_AUTO_REGION)),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_SAVE_WRITEBACK)),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_BIOS_UPDATE_FROM_MENU)),
        format_boolean_type(flashcart_has_feature(FLASHCART_FEATURE_ROM_REBOOT_FAST))
    );

    rdpq_detach_show();
}


void view_flashcart_info_init (menu_t *menu) {
    // Nothing to initialize (yet)
}

void view_flashcart_info_display (menu_t *menu, surface_t *display) {
    process(menu);
    draw(menu, display);
}
