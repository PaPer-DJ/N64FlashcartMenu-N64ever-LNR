#include "menu/ui_language.h"
#include "../mp3_player.h"
#include "../sound.h"
#include "views.h"


#define SEEK_SECONDS        (5)
#define SEEK_SECONDS_FAST   (60)


static char *convert_error_message (mp3player_err_t err) {
    switch (err) {
        case MP3PLAYER_ERR_OUT_OF_MEM: return UI("MP3 player failed due to insufficient memory", "Memoria insuficiente para reproducir el MP3.");
        case MP3PLAYER_ERR_IO: return UI("I/O error during MP3 playback", "Error de lectura al reproducir el MP3.");
        case MP3PLAYER_ERR_NO_FILE: return UI("No MP3 file is loaded", "No hay ningún MP3 cargado.");
        case MP3PLAYER_ERR_INVALID_FILE: return UI("Invalid MP3 file", "Archivo MP3 no válido.");
        default: return UI("Unknown MP3 player error", "Error del reproductor MP3.");
    }
}

static void format_elapsed_duration (char *buffer, float elapsed, float duration) {
    strcpy(buffer, "");

    if (duration >= 3600) {
        sprintf(buffer + strlen(buffer), "%02ld:", (uint32_t) (elapsed) / 3600);
    }
    sprintf(buffer + strlen(buffer), "%02ld:%02ld", ((uint32_t) (elapsed) % 3600) / 60, (uint32_t) (elapsed) % 60);

    strcat(buffer, " / ");

    if (duration >= 3600) {
        sprintf(buffer + strlen(buffer), "%02ld:", (uint32_t) (duration) / 3600);
    }
    sprintf(buffer + strlen(buffer), "%02ld:%02ld", ((uint32_t) (duration) % 3600) / 60, (uint32_t) (duration) % 60);
}


static void process (menu_t *menu) {
    mp3player_err_t err;

    err = mp3player_process();
    if (err != MP3PLAYER_OK) {
        menu_show_error(menu, convert_error_message(err));
    } else if (menu->actions.back) {
        sound_play_effect(SFX_EXIT);
        menu->next_mode = MENU_MODE_BROWSER;
    } else if (menu->actions.enter) {
        err = mp3player_toggle();
        if (err != MP3PLAYER_OK) {
            menu_show_error(menu, convert_error_message(err));
        }
        sound_play_effect(SFX_ENTER);
    } else if (menu->actions.go_left || menu->actions.go_right) {
        int seconds = menu->actions.go_fast ? SEEK_SECONDS_FAST : SEEK_SECONDS;
        err = mp3player_seek(menu->actions.go_left ? (-seconds) : seconds);
        if (err != MP3PLAYER_OK) {
            menu_show_error(menu, convert_error_message(err));
        }
    }
}

static void draw (menu_t *menu, surface_t *d) {
    rdpq_attach(d, NULL);

    ui_components_background_draw();

    ui_components_layout_draw();

    ui_components_seekbar_draw(mp3player_get_progress());

    ui_components_main_text_draw(
        STL_DEFAULT,
        ALIGN_CENTER, VALIGN_TOP,
        UI(
           "MUSIC PLAYER\n"
        "\n"
        "%s",
           "REPRODUCTOR DE MÚSICA\n"
        "\n"
        "%s"),
        menu->browser.entry->name
    );

    char formatted_track_elapsed_length[64];

    format_elapsed_duration(
        formatted_track_elapsed_length,
        mp3player_get_duration() * mp3player_get_progress(),
        mp3player_get_duration()
    );

    ui_components_main_text_draw(
        STL_DEFAULT,
        ALIGN_LEFT, VALIGN_TOP,
        UI(
           "\n"
        "\n"
        "\n"
        "\n"
        " Track elapsed / length:\n"
        "  %s\n"
        "\n"
        " Average bitrate:\n"
        "  %.0f kbps\n"
        "\n"
        " Samplerate:\n"
        "  %d Hz",
           "\n"
        "\n"
        "\n"
        "\n"
        " Tiempo transcurrido / duración\n"
        "  %s\n"
        "\n"
        " Tasa de bits media\n"
        "  %.0f kbps\n"
        "\n"
        " Frecuencia de muestreo\n"
        "  %d Hz"),
        formatted_track_elapsed_length,
        mp3player_get_bitrate() / 1000,
        mp3player_get_samplerate()
    );

    ui_components_actions_bar_text_draw(
        STL_DEFAULT,
        ALIGN_LEFT, VALIGN_TOP,
        UI(
           "A: %s\n"
        "B: Exit\n",
           "A: %s\n"
        "B: Salir\n"),
        mp3player_is_playing() ? UI("Pause", "Pausa") : mp3player_is_finished() ? UI("Play again", "Volver a reproducir") : UI("Play", "Reproducir")
    );

    ui_components_actions_bar_text_draw(
        STL_DEFAULT,
        ALIGN_CENTER, VALIGN_TOP,
        UI("◀ Rewind | Fast forward ▶\n", "◀ Retroceder   Avanzar ▶\n")
    );

    rdpq_detach_show();
}

static void deinit (void) {
    mp3player_deinit();
}


void view_music_player_init (menu_t *menu) {
    mp3player_err_t err;

    err = mp3player_init();
    if (err != MP3PLAYER_OK) {
        menu_show_error(menu, convert_error_message(err));
        mp3player_deinit();
        return;
    }

    path_t *path = path_clone_push(menu->browser.directory, menu->browser.entry->name);

    err = mp3player_load(path_get(path));
    if (err != MP3PLAYER_OK) {
        menu_show_error(menu, convert_error_message(err));
        mp3player_deinit();
    } else {
        /* Keep the shared 44.1 kHz AI. The RSP resamples this waveform. */
        mp3player_mute(false);
        err = mp3player_play();
        if (err != MP3PLAYER_OK) {
            menu_show_error(menu, convert_error_message(err));
            mp3player_deinit();
        }
    }

    path_free(path);
}

void view_music_player_display (menu_t *menu, surface_t *display) {
    process(menu);

    draw(menu, display);

    if (menu->next_mode != MENU_MODE_MUSIC_PLAYER) {
        deinit();
    }
}
