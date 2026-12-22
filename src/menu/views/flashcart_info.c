#include "menu/ui_language.h"
#include "views.h"
#include "../sound.h"
#include <libcart/cart.h>
#include "flashcart/sc64/diagnostics.h"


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

static flashcart_firmware_version_t version;
static char version_string[32];
static char sensors[68];
static uint32_t measured, polled;
static int button;
static const char *diagnostics(void) {
    static char info[112];
    if(cart_type!=CART_SC) return "";
    uint32_t now=get_ticks_ms();
    if(now-polled>=100) {
        button=sc64_button_state();
        polled=now;
    }
    if(now-measured>=1000) {
        int16_t tc;
        uint16_t mv;
        if(!sc64_sensors_supported(version))
            snprintf(sensors,sizeof(sensors),"%s",UI("Sensors need FW 2.18.1+","Sensores desde FW 2.18.1"));
        else if(sc64_sensors(version,&mv,&tc)) {
            int t=tc<0 ? -tc : tc;
            snprintf(sensors,sizeof(sensors),"%u.%03u V   /   %s%d.%d C%s",
                (unsigned)(mv/1000),(unsigned)(mv%1000),tc<0?"-":"",t/10,t%10,
                mv<3000?UI("   LOW","   BAJA"):"");
        } else snprintf(sensors,sizeof(sensors),"%s",UI("Sensor data unavailable","Sin datos de sensores"));
        measured=now;
    }
    snprintf(info,sizeof(info),"%s\n%s: %s\n",sensors,UI("Button","Botón"),
        button<0?"--":button?UI("Pressed","Pulsado"):UI("Released","Suelto"));
    return info;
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
        "Firmware: %s\n%s"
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
        "Firmware: %s\n%s"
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
        version_string, diagnostics(),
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
    version=flashcart_get_firmware_version();
    snprintf(version_string,sizeof(version_string),"%u.%u.%lu",version.major,version.minor,version.revision);
    polled=measured=(uint32_t)get_ticks_ms()-1000;
    button=-1;
}

void view_flashcart_info_display (menu_t *menu, surface_t *display) {
    process(menu);
    draw(menu, display);
}
