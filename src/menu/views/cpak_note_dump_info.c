#include "utils/fs.h"
#include "menu/ui_language.h"
#include <stdbool.h>
#include <stdio.h>
#include <libdragon.h>
#include "views.h"
#include "../sound.h"
#include "../fonts.h"
#include "utils/cpakfs_utils.h"

static char cpak_note_path[255];
static int16_t controller_selected;
static char failure_message_note[255];
static bool start_note_restore;

static bool restore_controller_pak_note(int controller) {
    snprintf(failure_message_note, sizeof(failure_message_note), " ");

    if (!has_cpak(controller)) {
        snprintf(failure_message_note, sizeof(failure_message_note), UI("No Controller Pak detected on controller %d!", "No hay Controller Pak en el mando %d."), controller + 1);
        return false;
    }

    char title[256];
    char filename_note[256];
    FILE *fSource, *fDestination;

    static cpakfs_stats_t cpakfs_stats; //to monitor free space

    char escaped[sizeof(title)];
    extract_title_from_absolute_path(cpak_note_path,escaped,sizeof escaped);
    cpakfs_decode_fat_filename(title,escaped,sizeof title);
    if(!title[0] || strlen(title)>61 || !strcmp(title,".") || !strcmp(title,"..")) {
        snprintf(failure_message_note,sizeof(failure_message_note),UI("Invalid note name","Nombre de nota no válido"));
        return false;
    }

    unmount_all_cpakfs();

    //mounting the CPAK:
    if (mount_cpakfs(controller) < 0){
        snprintf(failure_message_note, sizeof failure_message_note,
            UI("Failed to mount Controller Pak on controller %d!", "No se pudo montar el Controller Pak del mando %d."), controller + 1);
            return false;
    }
    
    if(cpakfs_get_stats(controller,&cpakfs_stats)<0) {
        cpakfs_unmount(controller);
        snprintf(failure_message_note,sizeof(failure_message_note),UI("Cannot read free blocks","No se pudieron leer los bloques libres"));
        return false;
    }

    //checking free space in the CPAK:
    int free_blocks = cpakfs_stats.pages.total - cpakfs_stats.pages.used;
    int free_notes = cpakfs_stats.notes.total - cpakfs_stats.notes.used;
    //debugf("Free blocks: %d blocks\n", free_blocks);
    //debugf("Free notes: %d notes\n", free_notes);

    if (free_notes <= 0) {
        snprintf(failure_message_note, sizeof(failure_message_note), UI("Not enough pages left on Controller Pak in controller %d!\n(Required: 1 / Available: 0)", "Faltan páginas en el mando %d.\nHace falta 1 y quedan 0."), controller + 1);
        cpakfs_unmount(controller);
        return false;
    }

    //debugf("Source filename: %s\n", cpak_note_path);

    //Opening the source file (the dump note file)
    fSource = fopen(cpak_note_path, "rb");
    if (fSource == NULL) {
        snprintf(failure_message_note, sizeof failure_message_note, UI("Failed to open source file: %s\n", "No se pudo abrir el archivo de origen: %s\n"), cpak_note_path);
        cpakfs_unmount(controller);
        return false;
    }

    int64_t bytes=file_get_size(cpak_note_path);
    if(bytes<=0 || bytes>1024*1024) {
        snprintf(failure_message_note,sizeof(failure_message_note),UI("Invalid note or insufficient space","Nota no válida o espacio insuficiente"));
        fclose(fSource);
        cpakfs_unmount(controller);
        return false;
    }
    int size=(int)((bytes+255)/256);
    //debugf("Size in blocks: %d\n", size);

    if (size > free_blocks) {
        snprintf(failure_message_note, sizeof(failure_message_note), UI("Not enough space on Controller Pak in controller %d!\n(Required: %d / Available: %d)", "Falta espacio en el mando %d.\nSe necesitan %d páginas y quedan %d."), controller + 1, size, free_blocks);
        fclose(fSource);
        cpakfs_unmount(controller);
        return false;
    }


    snprintf(filename_note, sizeof(filename_note), "%s%s", CPAK_MOUNT_ARRAY[controller], title);
    
    //debugf("Dest. filename: %s\n", filename_note);

    //Check if the file already exists, and if so, pick a unique name
    if (file_exists_full(filename_note)) {
        char unique_full[256];

        // Strip the prefix from filename_note to get just the CPAK full name:
        // (title already has no prefix, so pass 'title' directly)
        if (pick_unique_fullname_with_mount(CPAK_MOUNT_ARRAY[controller],
                                            title, /* NO prefix */
                                            unique_full, sizeof unique_full,
                                            file_exists_full) == 0)
        {
            snprintf(filename_note, sizeof(filename_note), "%s", unique_full);
            //debugf("File exists, new name picked: %s\n", filename_note);
        } else {
            cpakfs_unmount(controller);
            fclose(fSource);
            snprintf(failure_message_note, sizeof failure_message_note,
                     UI("Unable to pick a unique destination name for %s", "No hay un nombre libre para %s"), title);
            return false;
        }
    }

    fDestination = fopen(filename_note, "wb");
    if (!fDestination) {
        fclose(fSource);
        cpakfs_unmount(controller);
        snprintf(failure_message_note, sizeof failure_message_note,
                 UI("Failed to open destination file: %s", "No se pudo abrir el destino: %s"), filename_note);
        return false;
    }

    surface_t *d = display_get();
    rdpq_attach(d, NULL);
    
    ui_components_layout_draw();
    ui_components_loader_draw(0, UI("Restoring Controller Pak note...", "Restaurando nota del Controller Pak..."));
    rdpq_detach_show();

    char buffer[4096];
    size_t bytesRead,restored=0;

    while ((bytesRead = fread(buffer, 1, sizeof(buffer), fSource)) > 0) {
        size_t bytesWritten = fwrite(buffer, 1, bytesRead, fDestination);
        restored+=bytesWritten;
        if (bytesWritten < bytesRead) {
            //debugf("Write error while copying to destination!\n");
            fclose(fSource);
            fclose(fDestination);
            cpakfs_unmount(controller);
            return false;
        }
    }

    bool failed=ferror(fSource)!=0 || restored!=bytes;
    fclose(fSource);
    if(fclose(fDestination) || failed) {
        cpakfs_unmount(controller);
        snprintf(failure_message_note,sizeof(failure_message_note),UI("Incomplete restore","Restauración incompleta"));
        return false;
    }
    cpakfs_unmount(controller);

    snprintf(failure_message_note, sizeof(failure_message_note), UI("Note restored on controller %d!", "Nota restaurada en el mando %d."), controller + 1);

    return true;
}

static void process (menu_t *menu) {
    if (menu->actions.go_left) {
        sound_play_effect(SFX_CURSOR);
        controller_selected = ((controller_selected - 1) + 4) % 4;
    } else if (menu->actions.go_right) {
        sound_play_effect(SFX_CURSOR);
        controller_selected = ((controller_selected + 1) + 4) % 4;
    } else if (menu->actions.back) {
        sound_play_effect(SFX_EXIT);
        menu->next_mode = MENU_MODE_BROWSER;
    } else if (menu->actions.enter) {
        sound_play_effect(SFX_ENTER);
        start_note_restore = true;
    }
}

static void draw (menu_t *menu, surface_t *d) {

    rdpq_attach(d, NULL);

    ui_components_background_draw();

    ui_components_layout_draw();

    ui_components_main_text_draw(STL_DEFAULT,
        ALIGN_CENTER, VALIGN_TOP,
        UI("Controller Pak dump:\n", "Copia del Controller Pak\n")
    );
    
    ui_components_main_text_draw(STL_GREEN,
        ALIGN_CENTER, VALIGN_TOP,
        "\n"
        "%s\n"
        "\n"
        "\n"
        "\n",
        cpak_note_path
    );

    ui_components_main_text_draw(STL_ORANGE,
        ALIGN_CENTER, VALIGN_TOP,
        "\n"
        "\n"
        "\n"
        "\n"
        "%s\n",
        failure_message_note
    );

    
    ui_components_messagebox_draw(
        UI(
           "Do you want to restore this note dump to the Controller Pak?\n\n"
        "Controller selected: %d\n\n"
        "A: Yes  B: No \n"
        "<- / ->: Change controller",
           "¿Restaurar la nota en el Controller Pak?\n\n"
        "Mando seleccionado: %d\n\n"
        "A: Sí   B: No\n"
        "<- / ->: Cambiar de mando"),
        controller_selected + 1
    );

    if (start_note_restore) {
        rdpq_detach_show();
        if (restore_controller_pak_note(controller_selected) && !failure_message_note[0]) {
            menu->next_mode = MENU_MODE_BROWSER;
        } 
        start_note_restore = false;
        return;
        
    }

    rdpq_detach_show();
}

void view_controller_pak_note_dump_info_init (menu_t *menu) {

    path_t *path = path_clone_push(menu->browser.directory, menu->browser.entry->name);

    if(strlen(path_get(path))>=sizeof(cpak_note_path)) {
        path_free(path);
        menu_show_error(menu,UI("Note path too long","Ruta de la nota demasiado larga"));
        return;
    }
    snprintf(cpak_note_path, sizeof(cpak_note_path), "%s", path_get(path));
    start_note_restore = false;
    snprintf(failure_message_note, sizeof(failure_message_note), " ");

    path_free(path);

}

void view_controller_pak_note_dump_info_display (menu_t *menu, surface_t *display) {
    process(menu);
    draw(menu, display);
}
