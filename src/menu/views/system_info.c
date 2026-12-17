#include "menu/ui_language.h"
#include <time.h>

#include "../sound.h"
#include "views.h"


static int joypad[4];
static int accessory[4];


static const char *format_accessory (int joypad) {
    switch (accessory[joypad]) {
        case JOYPAD_ACCESSORY_TYPE_RUMBLE_PAK: return UI("[Rumble Pak is inserted]", "[Rumble Pak]");
        case JOYPAD_ACCESSORY_TYPE_CONTROLLER_PAK: return UI("[Controller Pak is inserted]", "[Controller Pak]");
        case JOYPAD_ACCESSORY_TYPE_TRANSFER_PAK: return UI("[Transfer Pak is inserted]", "[Transfer Pak]");
        case JOYPAD_ACCESSORY_TYPE_BIO_SENSOR: return UI("[BIO Sensor is inserted]", "[Sensor BIO]");
        case JOYPAD_ACCESSORY_TYPE_SNAP_STATION: return UI("[Snap Station is inserted]", "[Snap Station]");
        case JOYPAD_ACCESSORY_TYPE_NONE: return "";
        default: return UI("[unknown accessory inserted]", "[Accesorio desconocido]");
    }
}


static void process (menu_t *menu) {
    JOYPAD_PORT_FOREACH (port) {
        joypad[port] = (joypad_get_style(port) != JOYPAD_STYLE_NONE);
        accessory[port] = joypad_get_accessory_type(port);
    }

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
           "N64 System Information\n"
        "\n"
        "Expansion PAK %sinserted\n"
        "Joypad 1 %sconnected %s\n"
        "Joypad 2 %sconnected %s\n"
        "Joypad 3 %sconnected %s\n"
        "Joypad 4 %sconnected %s\n"
        "Disk Drive: %s",
           "Información de la N64\n"
        "\n"
        "Expansion Pak %sconectado\n"
        "Mando 1 %sconectado %s\n"
        "Mando 2 %sconectado %s\n"
        "Mando 3 %sconectado %s\n"
        "Mando 4 %sconectado %s\n"
        "Unidad de disco: %s"),
        is_memory_expanded() ? "" : UI("not ", "no "),
        (joypad[0]) ? "" : UI("not ", "no "), format_accessory(0),
        (joypad[1]) ? "" : UI("not ", "no "), format_accessory(1),
        (joypad[2]) ? "" : UI("not ", "no "), format_accessory(2),
        (joypad[3]) ? "" : UI("not ", "no "), format_accessory(3),
        UI("Unknown", "Desconocido") // Fixme: Implement disk drive detection
    );

    rdpq_detach_show();
}


void view_system_info_init (menu_t *menu) {
    // Nothing to initialize (yet)
}

void view_system_info_display (menu_t *menu, surface_t *display) {
    process(menu);

    draw(menu, display);
}
