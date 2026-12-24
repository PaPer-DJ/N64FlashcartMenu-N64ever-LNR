#include "utils/fs.h"
#include <libcart/cart.h>
#include "flashcart/sc64/diagnostics.h"
#include "views.h"


#include "../ui_components/constants.h"
#include "../welcome.h"
#include <strings.h>
#include "../direct_game.h"
extern bool sc64_igr_returned;

void view_startup_init (menu_t *menu) {
    if(settings_write_failed()) {
        menu->error_return_mode=MENU_MODE_GAMES_GRID;
        menu_show_error(menu,UI("Check /menu/config-lnr.ini and the SD.\nB: Continue","Revisa /menu/config-lnr.ini y la SD.\nB: Continuar"));
        return;
    }
    if(cart_type==CART_SC && sc64_low_supply(flashcart_get_firmware_version())) {
        menu->error_return_mode=MENU_MODE_GAMES_GRID;
        menu_show_error(menu,UI("Low supply voltage on SummerCart64\nBelow 3.0 V on two readings.\nCheck the power supply before saving.\nB: Back to menu",
            "Tensión baja en SummerCart64\nDos lecturas por debajo de 3,0 V.\nRevisa la alimentación antes de guardar.\nB: Volver al menú"));
        return;
    }
    /* ROM boot (userland power-on convenience). Hold START at power-on to DISABLE it -- the
       escape hatch should a chosen ROM ever boot-loop the console (the per-boot B: Cancel in
       the countdown view is the everyday escape; this one persists the disable). */
    bool skip=sc64_igr_returned;
    if (!skip && (menu->settings.rom_boot_enabled || menu->settings.direct_game)) {
        joypad_poll();
        bool start_held = false;
        JOYPAD_PORT_FOREACH (port) {
            if (joypad_get_buttons(port).b) skip=true;
            if (joypad_get_buttons(port).start) start_held = true;
        }
        if (start_held) {
            menu->settings.direct_game=0;
            menu->settings.rom_boot_enabled = false;
            settings_save(&menu->settings);
        }
    }

    if(!skip && menu->settings.direct_game) {
        path_t *rp=direct_pick(&menu->bookkeeping,menu->settings.direct_game,(uint32_t)get_ticks());
        if(rp) {
            menu->load.rom_path=rp;
            menu->next_mode=MENU_MODE_ROM_BOOT;
            return;
        }
    }
    if (!skip && menu->settings.rom_boot_enabled &&
        menu->settings.rom_boot_filename && menu->settings.rom_boot_filename[0]) {
        path_t *dir = path_init(menu->storage_prefix, menu->settings.rom_boot_path);
        path_t *rp  = path_clone_push(dir, menu->settings.rom_boot_filename);
        path_free(dir);
        if (file_exists(path_get(rp))) {
            menu->load.rom_path = rp;                 /* consumed by the ROM-boot view -> LOAD_ROM */
            menu->next_mode = MENU_MODE_ROM_BOOT;
            return;
        }
        path_free(rp);                                /* configured ROM is missing -> fall through */
    }

    if (menu->settings.first_run) {
        menu->settings.first_run = false;
        settings_save(&menu->settings);
    }

    /* Keep custom SD artwork and "off" on their established paths. No
       additional logo decode or grid cache is needed for the built-in intro. */
    if (!menu->settings.splash_enabled || !ui_components_background_boot_logo()) {
        menu->next_mode = MENU_MODE_GAMES_GRID;
        return;
    }
    view_grid_screensaver_begin(menu);
}

void view_startup_display (menu_t *menu, surface_t *display) {
    if (view_grid_input_active()) {
        /* Submit one last frame before menu_run waits for the RDP, releases
           the marquee and the logo, and starts building the gallery. */
        menu->intro_wait_release = true;
        menu->next_mode = MENU_MODE_GAMES_GRID;
    }
    rdpq_attach(display, NULL);
    ui_components_background_draw();
    view_grid_screensaver_frame(menu);
    ui_components_dialog_draw(356, 132);
    ui_components_draw_logo(ui_components_background_boot_logo(), DISPLAY_CENTER_Y - 52);
    rdpq_text_print(&(rdpq_textparms_t){.width = 336, .align = ALIGN_CENTER,
                        .wrap = WRAP_ELLIPSES}, FNT_DEFAULT, DISPLAY_CENTER_X - 168,
                    DISPLAY_CENTER_Y + 49, INTRO_BUTTONS);
    rdpq_detach_show();
}
