/* N64ever LNR. One controller, one layout, two independent navigation histories.
 * Build rows on the stack. Drawing never touches the SD or the settings file. */
#include <libdragon.h>
#include <stdio.h>
#include <string.h>
#include "hub.h"
#include "../sharp_labels.h"
#include "../ui_components/shelf.h"
/* Cold, modal UI only. Keep the resident text budget down on a 4 MiB N64. */
#if defined(__GNUC__) && defined(__mips__)
#pragma GCC optimize ("Os")
#endif
#include "../bgm.h"
#include "../sound.h"
#include "../rumble.h"
#include "../library.h"
#include "../fonts.h"
#include "../snapshots.h"
#include "../ui_components/constants.h"

typedef enum {
    K_NONE, K_LANGUAGE, K_FONT, K_GRID, K_INSPECT, K_LOAD, K_ZOOM, K_SHAPE, K_BIG,
    K_CAPTIONS, K_REGION, K_DEFAULTS, K_MUSIC, K_ORDER, K_SONG, K_VOLUME, K_SFX,
    K_RUMBLE, K_SPLASH, K_CUSTOM_SPLASH, K_SAVER, K_TIMEOUT, K_ONLY, K_SIZE, K_HIDDEN,
    K_CUSTOM, K_USE_FOLDER, K_FOLDER, K_SAVE, K_CHEAT, K_FAST, K_DIRECT,
    K_EMU, K_AUDIO_STATS, K_EXT, K_TAGS, K_THEME, K_HARDWARE, K_AUDIO_ICON, K_INDICATOR, K_SHARP, K_GAME_SHARP, K_HISTORY_TAB, K_SHOT_MB
} key_t_lnr;
typedef struct {
    const char *name, *value, *help;
    uint8_t cmd, page, key, icon;
} row_t;
typedef struct {
    const char *section, *title;
    int count;
    row_t items[HUB_MAX_ACTIONS]; /* Eleven ROM actions or ten file actions plus the emulator selector. */
    char scratch[7][64];
} rows_t;

static const char *theme_name(int i) {
    static const char *const names[THEME_COUNT]={"Modern","Classic","Premium","Retrowave"};
    return names[(unsigned)i<THEME_COUNT ? i : 0];
}
static const int delays[] = {30,60,120,180,240,300,600,1200,1800,3600};
#define COUNT(x) ((int)(sizeof(x)/sizeof((x)[0])))
static const char *on_off(bool v) { return v ? UI("On","Sí") : UI("Off","No"); }
static const char *source_name(settings_t *s) {
    return !s->bgm_enabled ? UI("Off","Apagada") :
        s->bgm_source == BGM_NEON ? "Andén de neón" :
        s->bgm_source == BGM_ORBIT ? "Órbita 64" : UI("SD music","Música de la SD");
}
static const char *art_name(int v) {
    return v == GRID_IMAGE_CART_FRONT ? UI("2D Cart","Cartucho 2D") : grid_image_name(v);
}
static int art_index(settings_t *s, int k) {
    return k==0 ? s->image_view_grid : k==1 ? s->image_view_inspect : s->image_view_load;
}
static int shift_art(int v, bool local, int dir) {
    if (dir > 0) return grid_image_next(v,local);
    if (!grid_image_valid(v)) return GRID_IMAGE_LOGO;
    if (v == GRID_IMAGE_BOX_FRONT) return local ? -1 : GRID_IMAGE_LOGO;
    return v == GRID_IMAGE_BOX_3D ? GRID_IMAGE_BOX_FRONT : v-1;
}
static const char *region_label(int r) {
    const char *names[] = {"Auto",UI("America","América"),UI("Europe","Europa"),UI("Japan","Japón")};
    return names[(unsigned)r < 4 ? r : 0];
}
/* Literal file names, never rdpq formatting commands. Both fonts have Latin-1. */
void hub_literal(char *out, int capacity, const char *src) {
    if(capacity<=0) return;
    int k=0;
    for (const unsigned char *p=(const unsigned char*)src; p && *p && k+1<capacity;) {
        unsigned c=*p++;
        if(c<128) { out[k++]=(c<32 || c==127 || c=='$' || c=='^') ? '_' : c; continue; }
        /* Preserve complete UTF-8 characters, including Japanese names with
           the optional font. Reject overlongs, surrogates and malformed tails. */
        int tails=(c>=0xc2 && c<=0xdf)?1:(c>=0xe0 && c<=0xef)?2:0;
        if(!tails || (*p&0xc0)!=0x80 || (tails==2 && (p[1]&0xc0)!=0x80) ||
           (c==0xe0 && *p<0xa0) || (c==0xed && *p>=0xa0)) {
            while((*p&0xc0)==0x80) p++;
            out[k++]='?';
            continue;
        }
        if(k+tails+1>=capacity) break;
        out[k++]=c;
        while(tails-->0) out[k++]=*p++;
    }
    out[k]=0;
}
static const char *video_name(int mode) {
    if(mode==VIDEO_SMOOTH) return UI("Smoothed interlaced","Entrelazado suavizado");
    if(mode==VIDEO_PROGRESSIVE) return UI("Progressive","Progresivo");
    return UI("Original interlaced","Entrelazado original");
}
static void video_summary(char *out,size_t cap,video_output_t v) {
    const char *standard=get_tv_type()==TV_PAL ? "PAL" : get_tv_type()==TV_MPAL ? "PAL-M" : "NTSC";
    snprintf(out,cap,"%s   /   %s   /   %d Hz",standard,video_signal(v),video_50hz(v)?50:60);
}
static void rows_build(rows_t *a, hub_t *h, menu_t *m, const hub_context_t *ctx) {
    *a=(rows_t){0};
    settings_t *s=&m->settings;
    const char *game=ctx ? ctx->title : UI("Game","Juego");
    const char *set=UI("Settings","Ajustes"), *col=UI("Collection","Colección");
    const char *sound=UI("Sound and rumble","Sonido y vibración");
    const char *start=UI("Startup and screensaver","Inicio y salvapantallas");
    const char *files=UI("Files and saves","Archivos y partidas");
    const char *sys=UI("System and credits","Sistema y créditos");
    const char *hardware=UI("Console and accessories","Consola y accesorios");
    const char *lang=UI("Language and text","Idioma y texto");
    const char *maint=UI("Maintenance","Mantenimiento");
    const char *layout=UI("Gallery layout","Diseño de galería");
    const char *sort=UI("Manage favorites","Gestionar favoritos");
    const char *time=a->scratch[0];
    int sec=s->screensaver_timeout_sec;
    snprintf(a->scratch[0],64,sec<60 ? "%d s" : "%d min",sec<60 ? sec : sec/60);
    const char *const modes[EMU_ART_COUNT]={
        UI("Off","No"),UI("Front","Portada"),"Mix2","Wheel",UI("Images","Imágenes"),
        "Mix1",UI("3D box","Caja 3D"),UI("Screenshot","Captura"),UI("Marquee","Marquesina"),"Media"
    };
    bool in_folder=h->from_sd && (h->emulator || (es_options&(ES_PENDING|ES_IMAGES|ES_VIDEO)));
    const char *value=in_folder ?
        ((es_options&ES_PENDING)?UI("Searching","Buscando"):
         !(es_options&ES_IMAGES)?UI("No images","Sin imágenes"):modes[es_choice(s->emu_art)]) : on_off(s->emu_art!=0);
    const char *help=!in_folder?UI("Choose a type with Z on a ROM.","Elige el tipo con Z sobre una ROM."):
        es_options&ES_VIDEO?UI("Video folder found. Images only.","Carpeta de vídeo detectada. Solo imágenes."):
        es_options&ES_IMAGES?UI("Image types in this folder.","Tipos de imagen de esta carpeta."):
        es_options&ES_PENDING?UI("Checking image folders.","Comprobando carpetas de imágenes."):
        UI("Check media/ or Named_* folders.","Revisa las carpetas media o Named_*.");
    bool local=h->page==H_LOCAL;
    a->section=set;
#define ADD(n,v,d,c,p,k,i) do { if (a->count<COUNT(a->items)) a->items[a->count++]=(row_t){n,v,d,c,p,k,i}; } while (0)
#define OPT(k,n,v,d) ADD(n,v,d,0,0,k,0)
#define GO(p,n,v,d,i) ADD(n,v,d,0,p,0,i)
#define CMD(c,n,d,i) ADD(n,NULL,d,c,0,0,i)
    switch(h->page) {
    case H_FOLDER: case H_MANAGE: case H_TOOLS:
        a->section=UI("SD card","Tarjeta SD");
        a->title=h->page==H_FOLDER ? UI("This folder","Esta carpeta") : h->page==H_MANAGE ? UI("Manage files","Gestionar archivos") : UI("Folder and boot","Carpeta e inicio");
        /* fall through */
    case H_GAME:
        if(h->page==H_GAME && h->emulator)
            OPT(K_EMU,UI("Emulator artwork","Carátulas de emuladores"),value,help);
        if (ctx) for (int j=0;j<ctx->count;j++) {
            const hub_action_t *q=&ctx->entries[j];
            ADD(q->label,NULL,q->hint,q->command,0,0,q->more ? 10 : 0);
        }
        break;
    case H_PROFILES: {
        a->title=UI("Video profiles","Perfiles de imagen");
        for(int i=0;i<3;i++) {
            const char *name=i==0?"CRT":i==1?"LCD":UI("Custom","Personal");
            uint32_t v=s->video_presets[i];
            if(preset_read(v,NULL))
                snprintf(a->scratch[i],64,"%s%s   %u x %u",video_signal((video_output_t){v&3,!!(v&4)}),
                         (v&3)==VIDEO_SMOOTH?UI(" Smoothed"," Suavizado"):"",(unsigned)(v>>3)&63,(unsigned)(v>>9)&31);
            else strcpy(a->scratch[i],UI("Empty","Vacío"));
            ADD(name,a->scratch[i],UI("A tests for 5 s. START saves the current setup.","A prueba 5 s. START guarda el ajuste actual."),HC_PRESET,0,0,4);
        }
        break;
    }
    case H_QUICK:
        a->title=UI("Shortcuts","Accesos rápidos");
        CMD(HC_MARK,UI("Bookmark folder","Guardar acceso a carpeta"),UI("Selected folder or current directory.","Carpeta seleccionada o directorio actual."),7);
        for(int j=0;j<6;j++) if(s->shortcuts[j]) {
            int k=a->count;
            h->quick_map[k]=j;
            hub_literal(a->scratch[k],64,s->shortcuts[j]);
            const char *leaf=strrchr(a->scratch[k],'/');
            CMD(HC_QUICK,leaf && leaf[1]?leaf+1:a->scratch[k],a->scratch[k],5);
        }
        break;
    case H_BACKUP:
        a->title=UI("Settings and collection backup","Copia de ajustes y colección");
        CMD(HC_EXPORT,UI("Export to SD","Exportar a la SD"),UI("Settings, favorites and libraries. No saves.","Ajustes, favoritos y bibliotecas. Sin partidas."),5);
        CMD(HC_IMPORT,UI("Restore from SD","Recuperar de la SD"),UI("Restart after restoring.","Reinicia tras recuperar la copia."),8);
        break;
    case H_COLLECTION: {
        int n=0;
        for (int i=0;i<HISTORY_COUNT;i++) n+=m->bookkeeping.history_items[i].bookkeeping_type!=BOOKKEEPING_TYPE_EMPTY;
        snprintf(a->scratch[1],64,"%d",n);
        snprintf(a->scratch[2],64,"%d",library_count());
        snprintf(a->scratch[0],64,"%d",h->favorite_count);
        ADD(UI("Favorites","Favoritos"),a->scratch[0],UI("Return to your favorite games.","Vuelve a tus juegos favoritos."),HC_FAVORITES,0,0,7);
        ADD(UI("Library","Biblioteca"),a->scratch[2],UI("Open a pinned folder or add one.","Abre una carpeta fijada o añade otra."),HC_LIBRARY,0,0,2);
        ADD(UI("History","Historial"),a->scratch[1],UI("Find the games you played recently.","Vuelve a los últimos juegos que usaste."),HC_HISTORY,0,0,8);
        CMD(HC_BROWSER,UI("SD browser","Explorador de la SD"),UI("Open the SD card to add games.","Entra en la tarjeta para añadir juegos."),5);
        if(!h->from_sd) {
            CMD(HC_FIND,UI("Find game","Buscar juego"),UI("R includes open galleries and Favorites.","R incluye galerías abiertas y Favoritos."),14);
            CMD(HC_DICE,UI("Surprise me","Sorpréndeme"),UI("Pick a game from this tab at random.","Elige un juego al azar en esta pestaña."),15);
        } else GO(H_QUICK,UI("Shortcuts","Accesos rápidos"),NULL,UI("Jump to a saved folder.","Abre una de tus carpetas guardadas."),7);
        GO(H_SORT,sort,NULL,UI("Change how favorites are sorted.","Orden manual o automático de la A a la Z."),9);
        if (library_count()) CMD(HC_SCAN,UI("Rescan library","Revisar biblioteca"),UI("Scan the current or first pinned folder.","Revisa la biblioteca actual o la primera."),6);
        break;
    }
    case H_SETTINGS:
        GO(H_DISPLAY,UI("Screen and theme","Pantalla y tema"),theme_name(s->theme),UI("Theme, indicators and safe area.","Tema, indicadores y márgenes."),4);
        GO(H_AUDIO,sound,source_name(s),UI("Music, effects and controller rumble.","Música, efectos y vibración del mando."),3);
        GO(H_START,start,s->screensaver_mode ? time : on_off(false),UI("Boot game, logo and idle time.","Juego inicial, logo y tiempo de espera."),17);
        GO(H_ART,UI("Gallery and artwork","Galería y carátulas"),art_name(s->image_view_grid),UI("Choose zoom and artwork for all games.","Elige el zoom y las imágenes de todos los juegos."),2);
        GO(H_LANG,lang,UI("English","Español"),UI("Choose a language and typeface.","Cambia el idioma y compara las dos fuentes."),1);
        GO(H_FILES,files,NULL,UI("File visibility and save folder.","Archivos visibles y carpeta de partidas."),5);
        GO(H_SYSTEM,sys,NULL,UI("Hardware, IGR, backup and credits.","Consola, IGR, copias y créditos."),6);
        break;
    case H_DISPLAY:
        a->title=UI("Screen and theme","Pantalla y tema");
        OPT(K_THEME,UI("Theme","Tema"),theme_name(s->theme),UI("Gallery and file browser.","Galería y explorador de archivos."));
        OPT(K_HARDWARE,UI("Hardware indicators","Indicadores de hardware"),on_off(s->show_hardware),UI("RAM, controllers and accessories.","Memoria, mandos y accesorios."));
        OPT(K_AUDIO_ICON,UI("Audio indicators","Indicadores de audio"),on_off(s->show_audio),UI("Music and sound effects.","Música y efectos de sonido."));
        OPT(K_INDICATOR,UI("Top right indicator","Indicador superior derecho"),
            s->show_fps?"FPS":s->show_clock?UI("Clock","Hora"):UI("Off","Desactivado"),
            UI("Clock, menu FPS or neither.","Hora, FPS del menú o ninguno."));
        snprintf(a->scratch[2],64,"%u x %u",s->margin_x,s->margin_y);
        GO(H_CRT,UI("CRT calibration","Calibración CRT"),a->scratch[2],UI("Adjust the visible frame.","Ajusta el marco a tu pantalla."),12);
        snprintf(a->scratch[1],64,"%s%s",video_signal(video_saved(s)),video_saved(s).mode==VIDEO_SMOOTH?UI(" Smoothed"," Suavizado"):"");
        GO(H_VIDEO,UI("Video output","Salida de vídeo"),a->scratch[1],
           UI("Test the menu signal for five seconds.","Prueba la señal del menú durante cinco segundos."),4);
        GO(H_PROFILES,UI("Video profiles","Perfiles de imagen"),NULL,UI("Save signal, margins and position.","Guarda la señal, los márgenes y la posición."),5);
        {
            int id=get_memory_size()>=(8<<20)?0:SHARP_4M;
            ADD(UI("Game sharpness","Nitidez en juegos"),sharp_label(id,s->game_sharpness),
                sharp_hint(id,s->game_sharpness),0,0,id<0?0:K_SHARP,4);
        }
        a->items[0].icon=13; a->items[1].icon=6;
        a->items[2].icon=3; a->items[3].icon=8;
        break;
    case H_VIDEO: {
        video_output_t v=video_saved(s);
        a->title=UI("Video output","Salida de vídeo");
        const char *hint[]={
            UI("Full vertical detail. Fine lines can flicker.","Máximo detalle. Las líneas finas pueden parpadear."),
            UI("Blends adjacent rows to reduce flicker.","Mezcla líneas vecinas para reducir el parpadeo."),
            UI("Steadier image with less vertical detail.","Imagen estable con menos detalle vertical.")
        };
        for(int i=0;i<VIDEO_MODES;i++) {
            v.mode=i;
            snprintf(a->scratch[i],64,"%s%s",i==video_saved(s).mode?UI("Active   ","En uso   "):"",video_signal(v));
            ADD(video_name(i),a->scratch[i],hint[i],HC_VIDEO,0,0,0);
        }
        if(get_tv_type()==TV_PAL)
            ADD(UI("Force PAL60","Forzar PAL60"),on_off(v.pal60),
                UI("Some displays may lose sync at 60 Hz.","Algunas pantallas pierden la señal a 60 Hz."),HC_VIDEO,0,0,0);
        break;
    }
    case H_OPTIONS:
        a->section=game; a->title=UI("Game options","Opciones del juego");
        CMD(HC_META,UI("Game data","Datos del juego"),UI("Check available game data and artwork.","Consulta la información y las imágenes."),2);
        if(!h->disk) {
            CMD(HC_SAVE,UI("Save type","Tipo de guardado"),UI("Select the cartridge save memory type.","Elige la memoria de guardado del cartucho."),10);
            CMD(HC_TV,UI("TV region","Región de TV"),UI("Select the video mode for this game.","Elige el modo de vídeo del juego."),10);
            if(get_memory_size()>=(8<<20))
                CMD(HC_CHEATS,UI("Datel cheats","Trucos Datel"),UI("Set cheats for this game.","Activa o desactiva los trucos para este juego."),10);
            if(h->sharp_profile!=SHARP_MISSING)
                ADD(UI("Game sharpness","Nitidez del juego"),sharp_label(h->sharp_profile,h->sharpness),
                    sharp_hint(h->sharp_profile,h->sharpness),0,0,h->sharp_profile<0?0:K_GAME_SHARP,4);
            CMD(HC_ROM,UI("More settings and ROM info","Más ajustes y datos de la ROM"),UI("Accessories, CIC and advanced options.","Accesorios, CIC y opciones avanzadas."),10);
        }
        break;
    case H_SORT:
        a->section=col; a->title=sort;
        if(!h->from_sd) {
            CMD(HC_TEMP,UI("Temporary A-Z","Vista temporal A-Z"),UI("B restores your order. Nothing is saved.","B recupera tu orden. No se guarda ningún cambio."),9);
            CMD(HC_UNDO,UI("Undo last move","Deshacer último movimiento"),UI("Undo the last placement this session.","Deshace la última colocación de esta sesión."),8);
            CMD(HC_AUDIT,UI("Check ROM paths","Comprobar rutas de ROMs"),UI("Find missing ROMs and locate moved files.","Busca ROMs ausentes y localiza las trasladadas."),14);
        }
        CMD(HC_SORT,UI("Sort A-Z once","Ordenar de A a Z una vez"),UI("Replaces the current order of Favorites.","Sustituye el orden actual de Favoritos."),9);
        ADD(UI("Always sort A-Z","Orden automático"),on_off(s->always_sort_az),UI("Disables manual sorting when enabled.","Si lo activas, se desactiva el orden manual."),HC_AUTO,0,0,9);
        break;
    case H_LANG:
        a->title=lang;
        OPT(K_LANGUAGE,"Idioma / Language",UI("English","Español"),"English / Español");
        OPT(K_FONT,UI("Font","Fuente"),fonts_is_custom()?UI("Custom (SD)","Personalizada (SD)"):fonts_is_classic()?"Classic":"Atkinson",
            fonts_is_custom()?UI("The SD font takes priority.","La fuente de la SD tiene prioridad."):UI("Compare the two typefaces.","Compara la legibilidad de las dos fuentes."));
        break;
    case H_LOCAL:
    case H_ART: {
        if (local) {
            a->section=game;
            snprintf(a->scratch[2],64,"%s",UI("Only ","Solo "));
            hub_literal(a->scratch[2]+5,59,h->title);
            a->title=a->scratch[2];
        } else a->title=UI("Artwork for all games","Carátulas de todos los juegos");
        const char *names[]={UI("Gallery","Galería"),UI("Details","Ficha"),UI("Launch","Al jugar")};
        for(int j=0;j<3;j++)
            OPT(K_GRID+j,names[j],art_name(local?h->art[j]:art_index(s,j)),NULL);
        if(local) {
            OPT(K_REGION,UI("Box region","Región de la caja"),region_label(h->region),NULL);
            CMD(HC_LOCAL,UI("Use gallery defaults","Usar ajustes generales"),NULL,0);
        } else {
            const char *zoom[]={UI("Normal","Normal"),UI("Medium","Medio"),UI("Large","Grande"),UI("Extra Large","Extragrande")};
            OPT(K_ZOOM,UI("Selection zoom","Zoom de selección"),zoom[grid_zoom_checked(s->grid_selection_zoom)],NULL);
            GO(H_LAYOUT,layout,NULL,NULL,0);
        }
        break;
    }
    case H_LAYOUT:
        a->section=UI("Gallery","Galería"); a->title=layout;
        OPT(K_BIG,UI("Box size","Tamaño de las cajas"),s->grid_large_tiles?UI("Large","Grande"):UI("Small","Pequeño"),UI("Changes how many games fit on a row.","Cambia el número de juegos por fila."));
        OPT(K_SHAPE,UI("Shape","Formato"),s->grid_square_tiles?UI("Square","Cuadrado"):UI("Box","Caja"),UI("Use square or box-shaped tiles.","Elige el formato de cada casilla."));
        OPT(K_CAPTIONS,UI("Game titles","Títulos de juegos"),on_off(s->grid_show_captions_favorites),UI("Show names in Favorites and libraries.","En Favoritos y en las bibliotecas."));
        OPT(K_REGION,UI("Preferred region","Región preferida"),region_label(s->image_region_default),UI("Use regional art where available.","Usa la edición regional cuando esté disponible."));
        OPT(K_HISTORY_TAB,UI("History tab","Pestaña Historial"),on_off(s->folders.history),UI("Latest games just after Favorites.","Últimos juegos justo después de Favoritos."));
        break;
    case H_AUDIO: {
        a->title=sound;
        OPT(K_MUSIC,UI("Music","Música"),source_name(s),UI("SD music: WAV64 recommended, MP3 supported.","En SD usa WAV64 o MP3 a 96 kbps."));
        if(s->bgm_enabled) {
            if(bgm_is_sd(s->bgm_source)) {
                const char *modes[]={"",UI("In order","En orden"),UI("Shuffle","Aleatorio"),UI("Repeat one","Repetir una")};
                OPT(K_ORDER,UI("Playback","Reproducción"),modes[(unsigned)s->bgm_source<4?s->bgm_source:1],UI("Select Repeat one to pick a song.","Elige Repetir una para escoger el archivo."));
                if(s->bgm_source==BGM_SINGLE) {
                    hub_literal(a->scratch[1],64,s->bgm_track);
                    OPT(K_SONG,UI("Track","Pista"),a->scratch[1],UI("Choose a song with left or right.","Elige la pista con izquierda o derecha."));
                }
            }
            snprintf(a->scratch[2],64,"%u%%",s->bgm_volume*10u);
            OPT(K_VOLUME,UI("Volume","Volumen"),a->scratch[2],UI("Sound effects keep their own volume.","El volumen de los efectos se mantiene."));
        }
        OPT(K_SFX,UI("Sound effects","Efectos de sonido"),on_off(s->soundfx_enabled),UI("Play sounds as you browse the menu.","Sonidos al moverte por el menú."));
        const char *r[]={on_off(false),UI("Subtle","Suave"),"Normal",UI("Full","Completa")};
        OPT(K_RUMBLE,UI("Rumble","Vibración"),r[rumble_checked(s->rumble_mode)],UI("For controllers with a Rumble Pak.","Se aplica a mandos con Rumble Pak."));
        break;
    }
    case H_START:
        a->title=start;
        OPT(K_SPLASH,UI("Boot logo","Logo de inicio"),on_off(s->splash_enabled),UI("Show the logo when powering on.","Muestra el logo al encender la consola."));
        if (s->splash_enabled) OPT(K_CUSTOM_SPLASH,UI("Custom splash","Inicio personalizado"),on_off(s->custom_splash_enabled),UI("Use your own startup artwork.","Usa tu propia imagen de inicio."));
        if(s->rom_boot_enabled && s->rom_boot_filename && *s->rom_boot_filename)
            hub_literal(a->scratch[3],64,s->rom_boot_filename);
        OPT(K_DIRECT,UI("Direct game start","Inicio directo a juego"),
            s->direct_game==1?UI("Last played","Último jugado"):s->direct_game==2?UI("Random","Aleatorio"):
            a->scratch[3][0]?UI("Fixed game","Juego fijo"):UI("Menu","Menú"),
            !s->direct_game && a->scratch[3][0]?a->scratch[3]:
            !s->direct_game?UI("Choose a fixed ROM in Files with Z.","Elige un juego fijo en Archivos con Z.") :
            s->direct_game==2?UI("Favorites, then history. B cancels.","Favoritos o historial si está vacío. B cancela."):
            UI("Hold START at power-on to disable.","Mantén START al encender para desactivarlo."));
        OPT(K_SAVER,UI("Screensaver","Salvapantallas"),on_off(s->screensaver_mode),UI("Starts after a period of inactivity.","Aparece cuando dejas de usar el mando."));
        if (s->screensaver_mode) {
            OPT(K_TIMEOUT,UI("Idle time","Tiempo de espera"),time,UI("Time since the last controller input.","Cuenta desde la última acción del mando."));
            OPT(K_ONLY,UI("Favorites only","Solo favoritos"),on_off(s->screensaver_favorites_only),UI("Show only favorite games.","Muestra solo juegos de Favoritos."));
        }
        break;
    case H_FILES: {
        a->title=files;
        OPT(K_EMU,UI("Emulator artwork","Carátulas de emuladores"),value,help);
        OPT(K_SIZE,UI("File sizes","Mostrar tamaños"),on_off(s->show_file_size),UI("Display file sizes in Files.","Muestra el tamaño de cada archivo."));
        OPT(K_HIDDEN,UI("Show hidden items","Mostrar ocultos"),on_off(s->show_protected_entries),UI("Includes dot names and media folders.","Incluye nombres con punto inicial y carpetas media."));
        OPT(K_CUSTOM,UI("Use custom files","Usar archivos propios"),on_off(s->use_custom_files),UI("Use custom artwork and data on SD.","Busca tus imágenes y datos en la SD."));
        OPT(K_USE_FOLDER,UI("Use saves folder","Carpeta de partidas"),on_off(s->use_saves_folder),UI("Group saves in a separate folder.","Agrupa las partidas en una carpeta."));
        if (s->use_saves_folder) OPT(K_FOLDER,UI("Show saves folder","Ver carpeta de partidas"),on_off(s->show_saves_folder),UI("Show that folder in the browser.","Muestra esa carpeta en el explorador."));
        OPT(K_SAVE,UI("Show saves","Mostrar partidas"),on_off(s->show_save_files),UI("Show individual save files.","Muestra los archivos de guardado."));
        OPT(K_CHEAT,UI("Show cheats","Mostrar trucos"),on_off(s->show_cheat_files),UI("Show cheat files in the browser.","Muestra los archivos de trucos."));
#ifdef BETA_SETTINGS
        OPT(K_EXT,UI("Hide extensions","Ocultar extensión"),on_off(s->show_browser_file_extensions),UI("Display ROM names.","Nombres de los archivos ROM."));
        OPT(K_TAGS,UI("Hide tags","Ocultar etiquetas"),on_off(s->show_browser_rom_tags),UI("Display ROM tags.","Etiquetas de la ROM."));
#endif
        break;
    }
    case H_SYSTEM:
        a->title=sys;
        GO(H_HW,hardware,NULL,UI("Controller Pak, clock, flashcart and N64.","Controller Pak, reloj, cartucho y N64."),6);
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
        OPT(K_FAST,UI("Loading bar","Barra de carga"),on_off(s->loading_progress_bar_enabled),UI("Show loading progress.","Muestra el progreso de carga."));
#else
        ADD(UI("Fast reboot","Reinicio rápido"),on_off(s->rom_fast_reboot_enabled),
            UI("Return to the loaded game with RESET.","Vuelve al juego cargado al pulsar RESET"),0,0,K_FAST,16);
#endif
        ADD(UI("Information and credits","Información y créditos"),NULL,UI("Menu version, authors and credits.","Versión del menú, autores y créditos."),HC_EXTERNAL,0,0,1);
        /* Only dispatch to a real target. The two owners already validate it again. */
        {
            bool target=false;
            if(ctx) for(int j=0;j<ctx->count;j++) target|=ctx->entries[j].command==HC_SESSION;
            ADD(SX_LABEL,NULL,target?SX_HINT:UI("Select an N64 game first.","Selecciona primero un juego de N64."),
                target?HC_SESSION:HC_NONE,0,0,15);
        }
        {
            unsigned mb=lnr_shot_mib(s->shot_mib);
            ADD(UI("PNG buffer","Reserva para capturas PNG"),
                mb==4?"4 MB":mb==16?"16 MB":mb==32?"32 MB":mb==64?"64 MB":"8 MB",
                UI("Shared on SD. Applied at the next launch with PNG enabled.",
                   "Común en la SD. Se ajusta al iniciar un juego con PNG."),0,0,K_SHOT_MB,4);
        }
        GO(H_MAINT,maint,NULL,UI("Refresh games, back up or reset.","Refresca juegos, haz copias o restablece ajustes."),5);
        break;
    case H_HW:
        a->section=UI("System","Sistema"); a->title=hardware;
        CMD(HC_EXTERNAL,"Controller Pak",UI("Manage your Controller Pak saves.","Gestiona las partidas del Controller Pak."),6);
        CMD(HC_EXTERNAL,UI("Clock (RTC)","Reloj del cartucho"),UI("Set date and time.","Ajusta la fecha y la hora."),8);
        CMD(HC_EXTERNAL,UI("Flashcart information","Información del cartucho"),UI("Model and firmware.","Consulta el modelo y el firmware."),1);
        CMD(HC_EXTERNAL,UI("N64 information","Información de la N64"),UI("Console and video information.","Consulta datos de la consola y del vídeo."),4);
        snprintf(a->scratch[1],64,UI("Audio RAM ~%u KiB","RAM de audio ~%u KiB"),(bgm_heap_bytes()+512)/1024);
        snprintf(a->scratch[2],64,UI("Max gap %u ms. Deferred loads %u","Intervalo máx. %u ms. Aplazadas %u"),sound_max_gap(),sound_art_waits());
        if(!h->from_sd) CMD(HC_STATS,UI("Gallery diagnostics","Diagnóstico de galería"),UI("Frame time and memory on this console.","Tiempo por fotograma y memoria en esta consola."),6);
        OPT(K_AUDIO_STATS,a->scratch[1],NULL,a->scratch[2]);
        break;
    case H_MAINT:
        a->section=UI("System","Sistema"); a->title=maint;
        CMD(HC_REFRESH,UI("Refresh games","Refrescar juegos"),
            UI("Rescan libraries, favorites and history.","Revisa bibliotecas, favoritos e historial."),18);
        GO(H_BACKUP,UI("Settings and collection backup","Copia de ajustes y colección"),NULL,UI("Excludes ROMs and saved games.","Excluye ROMs, partidas y savestates."),5);
        CMD(HC_CLEAR,UI("Clear favorites","Borrar favoritos"),UI("The ROMs and saves will stay on SD.","Conservarás los juegos y las partidas."),11);
        CMD(HC_HISTORY_CLEAR,UI("Clear history","Borrar historial"),UI("Clear the list of recently played games.","Vacía la lista de juegos recientes."),11);
        CMD(HC_RESET,UI("Reset settings","Restablecer ajustes"),UI("Restore the menu defaults after a restart.","Recupera los valores iniciales al reiniciar."),11);
        break;
    default: break;
    }
#undef ADD
#undef GO
#undef OPT
#undef CMD
}

static void toggle_font(menu_t *menu, void *arg) {
    (void)arg;
    bool use_classic=!fonts_is_classic();
    if (!fonts_select(use_classic)) return;
    menu->settings.use_legacy_font=use_classic;
    settings_save(&menu->settings);
}
static void adjust_zoom(settings_t *s, int dir) {
    int z=grid_zoom_checked(s->grid_selection_zoom);
    s->grid_selection_zoom=(z+GRID_ZOOM_COUNT+dir)%GRID_ZOOM_COUNT;
    settings_save(s);
}

/* While testing, settings (including the SD writer) only see the last
 * accepted mode. START is a fresh press from actions_update_buttons(). */
static void video_try(hub_t *h,menu_t *m,int row) {
    video_output_t v=video_saved(&m->settings);
    if(row==VIDEO_MODES && get_tv_type()==TV_PAL) v.pal60=!v.pal60;
    else if(row>=0 && row<VIDEO_MODES) v.mode=row;
    else return;
    if(v.mode==video_saved(&m->settings).mode && v.pal60==m->settings.pal60_enabled) {
        sound_play_effect(SFX_CURSOR);
        return;
    }
    h->trial_preset=0;
    h->trial=v;
    video_apply(v);
    h->deadline=(uint32_t)get_ticks_ms()+VIDEO_TRIAL_MS;
    h->confirm=HC_VIDEO;
    sound_play_effect(SFX_SETTING);
}
static int32_t video_remaining(const hub_t *h) {
    return (int32_t)(h->deadline-(uint32_t)get_ticks_ms());
}
static void video_finish(hub_t *h,menu_t *m,bool accept) {
    uint32_t old=preset_pack(&m->settings);
    video_output_t saved=video_saved(&m->settings);
    h->confirm=0;
    if(accept) {
        if(h->trial_preset) preset_read(h->trial_preset,&m->settings);
        else video_store(&m->settings,h->trial);
        settings_save(&m->settings);
        if(!settings_write_failed()) {
            sound_play_effect(SFX_ENTER);
            return;
        }
        preset_read(old,&m->settings);
        hub_literal(h->error,sizeof(h->error),UI("Save failed. Previous mode restored.","Error al guardar. Se recuperó el modo anterior."));
    }
    video_apply(saved);
    sound_play_effect(accept ? SFX_ERROR : SFX_EXIT);
}

static void music_adjust(hub_t *h, menu_t *m, int key, int d) {
    settings_t *s=&m->settings;
    if(key==K_VOLUME) {
        int vol=s->bgm_volume+d;
        if(vol>10) vol=m->actions.enter?1:10;
        if(vol<1) vol=1;
        s->bgm_volume=vol;
        bgm_set_level(s);
    } else {
        if(key==K_MUSIC) {
            int source=!s->bgm_enabled ? 0 : s->bgm_source==BGM_NEON ? 1 :
                       s->bgm_source==BGM_ORBIT ? 2 : 3;
            source=(source+d+4)%4;
            s->bgm_enabled=source!=0;
            if(source==1) s->bgm_source=BGM_NEON;
            if(source==2) s->bgm_source=BGM_ORBIT;
            if(source==3 && !bgm_is_sd(s->bgm_source)) s->bgm_source=BGM_ORDER;
        } else if(key==K_ORDER) {
            int mode=1+((int)s->bgm_source+2+d)%3;
            if(mode==BGM_SINGLE && !*s->bgm_track &&
               !bgm_choose_track(m->storage_prefix,s,1)) {
                hub_literal(h->error,sizeof(h->error),UI("No music in " BGM_FOLDER "/","Sin música en " BGM_FOLDER "/"));
                return;
            }
            s->bgm_source=mode;
        } else if(!bgm_choose_track(m->storage_prefix,s,d)) {
            hub_literal(h->error,sizeof(h->error),UI("No music on SD","No hay música en la SD"));
            return;
        }
        if(s->bgm_enabled) view_grid_make_music_room();
        bgm_apply(m->storage_prefix,s);
    }
    h->music_dirty=true;
}

static bool save_music(hub_t *h,menu_t *m) {
    if(!h->music_dirty) return true;
    settings_save(&m->settings);
    h->music_failed=settings_write_failed();
    h->music_dirty=h->music_failed;
    if(h->music_failed) {
        hub_literal(h->error,sizeof(h->error),
            UI("SD error. B retries. Z exits without saving.","Error de SD. B reintenta. Z sale sin guardar."));
        sound_play_effect(SFX_ERROR);
    }
    return !h->music_failed;
}
static void ask(hub_t *h,hub_cmd_t cmd) {
    h->confirm=cmd;
    h->choice=0; /* cancel is always first */
}

static hub_cmd_t adjust(hub_t *h,menu_t *m,int k,int d,path_t *target) {
    settings_t *s=&m->settings;
    bool local=h->page==H_LOCAL;
    bool old_fixed=s->rom_boot_enabled;
    unsigned old_direct=s->direct_game;
    hub_cmd_t result=HC_NONE;
    if(local && !target) return HC_NONE;
    switch(k) {
    case K_SHARP: {
        if(get_memory_size()<(8<<20)) return HC_NONE;
        uint8_t old=s->game_sharpness;
        s->game_sharpness=sharp_cycle(old,d,false);
        settings_save(s);
        if(settings_write_failed()) {
            s->game_sharpness=old;
            hub_literal(h->error,sizeof(h->error),UI("Save failed","No se pudo guardar"));
        }
        return HC_NONE;
    }
    case K_GAME_SHARP: {
        if(h->sharp_profile<0 || !target || get_memory_size()<(8<<20)) return HC_NONE;
        int next=sharp_cycle(h->sharpness,d,true);
        if(rom_sharp_save(target,h->sharp_profile,next)==ROM_OK) h->sharpness=next;
        else hub_literal(h->error,sizeof(h->error),UI("Save failed","No se pudo guardar"));
        return HC_NONE;
    }
    case K_THEME: s->theme=(s->theme+THEME_COUNT+d)%THEME_COUNT; break;
    case K_HARDWARE: s->show_hardware=!s->show_hardware; break;
    case K_AUDIO_ICON: s->show_audio=!s->show_audio; break;
    case K_INDICATOR: {
        int mode=(s->show_fps?1:s->show_clock?0:2);
        mode=(mode+3+d)%3;
        s->show_clock=mode==0;
        s->show_fps=mode==1;
        break;
    }
    case K_LANGUAGE: settings_toggle_language(s); return HC_UI;
    case K_FONT:
        toggle_font(m,NULL);
        return HC_UI;
    case K_GRID: case K_INSPECT: case K_LOAD: {
        int i=k-K_GRID;
        int v=shift_art(local?h->art[i]:art_index(s,i),local,d);
        if(local) {
            if(rom_config_override_image_view(target,i,v)!=ROM_OK) goto failed;
            h->art[i]=v;
            return HC_LOCAL;
        }
        if(!i) s->image_view_grid=v;
        if(i==1) s->image_view_inspect=v;
        if(i==2) s->image_view_load=v;
        result=k==K_GRID ? HC_LAYOUT : HC_UI;
        break;
    }
    case K_DEFAULTS:
        if(!target) return HC_NONE;
        for(int i=0;i<3;i++) {
            if(rom_config_override_image_view(target,i,-1)!=ROM_OK) goto failed;
            h->art[i]=-1;
        }
        /* fall through */
    case K_REGION:
        if(local) {
            rom_info_t info={0};
            int r=k==K_DEFAULTS?0:(h->region+4+d)%4;
            if(rom_config_override_presents_as(target,&info,(rom_presents_as_t)r)!=ROM_OK) goto failed;
            h->region=r;
            return HC_LOCAL;
        }
        s->image_region_default=(s->image_region_default+4+d)%4; result=HC_LAYOUT; break;
    case K_ZOOM: adjust_zoom(s,d); return HC_NONE;
    case K_SHAPE: s->grid_square_tiles=!s->grid_square_tiles; result=HC_LAYOUT; break;
    case K_BIG: s->grid_large_tiles=!s->grid_large_tiles; result=HC_LAYOUT; break;
    case K_HISTORY_TAB: s->folders.history=!s->folders.history; result=HC_LAYOUT; break;
    case K_CAPTIONS: s->grid_show_captions_favorites=!s->grid_show_captions_favorites; result=HC_LAYOUT; break;
    case K_MUSIC: case K_ORDER: case K_SONG: case K_VOLUME:
        music_adjust(h,m,k,d); return HC_NONE;
    case K_SFX:
        s->soundfx_enabled=!s->soundfx_enabled;
        sound_use_sfx(s->soundfx_enabled);
        break;
    case K_RUMBLE:
        s->rumble_mode=(rumble_checked(s->rumble_mode)+RUMBLE_COUNT+d)%RUMBLE_COUNT;
        rumble_set_mode(s->rumble_mode); break;
    case K_DIRECT: {
        int count=(s->rom_boot_filename && *s->rom_boot_filename)?4:3;
        int now=(!old_direct && old_fixed && count==4)?3:(int)old_direct;
        int next=(now+count+d)%count;
        s->rom_boot_enabled=next==3;
        s->direct_game=next==3?0:next;
        break;
    }
    case K_SPLASH: s->splash_enabled=!s->splash_enabled; break;
    case K_CUSTOM_SPLASH: s->custom_splash_enabled=!s->custom_splash_enabled; break;
    case K_SAVER: s->screensaver_mode=!s->screensaver_mode; break;
    case K_ONLY: s->screensaver_favorites_only=!s->screensaver_favorites_only; break;
    case K_TIMEOUT: {
        int i=0;
        while(i<COUNT(delays) && delays[i]!=s->screensaver_timeout_sec) i++;
        s->screensaver_timeout_sec=delays[(i+COUNT(delays)+d)%COUNT(delays)]; break;
    }
    case K_CUSTOM: s->use_custom_files=!s->use_custom_files; result=HC_LAYOUT; break;
    case K_EMU:
        if(h->from_sd && (h->emulator || (es_options&(ES_PENDING|ES_IMAGES|ES_VIDEO)))) {
            if((es_options&ES_PENDING) || !(es_options&ES_IMAGES))return HC_NONE;
            unsigned i=es_choice(s->emu_art);
            do { i=(i+EMU_ART_COUNT+d)%EMU_ART_COUNT; } while(i && !(es_options&(1u<<i)));
            s->emu_art=i;
        } else s->emu_art=s->emu_art?EMU_ART_OFF:EMU_ART_FRONT;
        break;
    case K_SIZE: s->show_file_size=!s->show_file_size; break;
    case K_HIDDEN:
        s->show_protected_entries=!s->show_protected_entries;
        folder_tabs_refresh(&s->folders,s->show_protected_entries);
        break;
    case K_USE_FOLDER: s->use_saves_folder=!s->use_saves_folder; break;
    case K_FOLDER: s->show_saves_folder=!s->show_saves_folder; break;
    case K_SAVE: s->show_save_files=!s->show_save_files; break;
    case K_CHEAT: s->show_cheat_files=!s->show_cheat_files; break;
#ifdef BETA_SETTINGS
    case K_EXT: s->show_browser_file_extensions=!s->show_browser_file_extensions; break;
    case K_TAGS: s->show_browser_rom_tags=!s->show_browser_rom_tags; break;
#endif
    case K_SHOT_MB: {
        unsigned mb=lnr_shot_mib(s->shot_mib);
        s->shot_mib=d<0?(mb==4?64:mb/2):(mb==64?4:mb*2);
        break;
    }
    case K_FAST:
#ifdef FEATURE_AUTOLOAD_ROM_ENABLED
        s->loading_progress_bar_enabled=!s->loading_progress_bar_enabled;
#else
        s->rom_fast_reboot_enabled=!s->rom_fast_reboot_enabled;
#endif
        break;
    case K_AUDIO_STATS: sound_reset_stats(); return HC_NONE;
    default: return HC_NONE;
    }
    if(h->page==H_FILES && k!=K_SIZE && k!=K_EMU) m->browser.reload=true;
    settings_save(s);
    if(settings_write_failed()) {
        if(k==K_DIRECT) { s->rom_boot_enabled=old_fixed; s->direct_game=old_direct; }
        hub_literal(h->error,sizeof(h->error),UI("Cannot save config-lnr.ini","Error al guardar config-lnr.ini"));
    }
    return result;
failed:
    hub_literal(h->error,sizeof(h->error),UI("Could not save artwork settings","No se pudieron guardar las imágenes"));
    rom_config_get_art(target,h->art,&h->region);
    return HC_LOCAL;
}

static bool preview_active;
static int8_t previews[3];

static void release_art(void) {
    if (!preview_active) return;
    rspq_wait(); /* the next view may immediately use the shared workspace */
    preview_active=false;
}
void hub_resume(hub_t *h) {
    h->favorite_count=-1;
    release_art();
    h->confirm=0;
    h->error[0]=0;
}
void hub_begin(hub_t *h,bool sd,const char *name,const char *caption,const char *code) {
    *h=(hub_t){.from_sd=sd,.art={-1,-1,-1}};
    hub_literal(h->title,sizeof(h->title),name);
    hub_literal(h->caption,sizeof(h->caption),caption);
    if(code && *code) memcpy(h->code,code,4);
    hub_resume(h);
}
void hub_leave(hub_t *h,menu_t *m) {
    save_music(h,m);
    if(h->confirm==HC_VIDEO) video_finish(h,m,false);
    hub_resume(h);
}
static int parent(int page) {
    switch(page) {
        case H_QUICK: return H_COLLECTION;
        case H_BACKUP: return H_MAINT;
        case H_PROFILES: case H_VIDEO: return H_DISPLAY;
        case H_TOOLS: return H_MANAGE;
        case H_OPTIONS: case H_LOCAL: case H_FOLDER: case H_MANAGE: return H_GAME;
        case H_SORT: return H_COLLECTION;
        case H_LAYOUT: return H_ART;
        case H_HW: case H_MAINT: return H_SYSTEM;
        default: return H_SETTINGS;
    }
}

static void count_favorites(hub_t *h,menu_t *m) {
    h->favorite_count=0;
    for(int i=0;i<FAVORITES_COUNT;i++) h->favorite_count+=m->bookkeeping.favorite_items[i].bookkeeping_type!=BOOKKEEPING_TYPE_EMPTY;
}

static hub_cmd_t confirm_input(hub_t *h, menu_t *m) {
    int cmd=h->confirm;
    bool cancel=m->actions.back || m->actions.options;
    if(cmd==HC_VIDEO) {
        if(cancel || video_remaining(h)<=0) video_finish(h,m,false);
        else if(m->actions.settings) video_finish(h,m,true);
        return HC_NONE;
    }
    if(!cancel && !m->actions.enter) {
        if(m->actions.go_down||m->actions.go_up) { h->choice^=1; sound_play_effect(SFX_CURSOR); }
        return HC_NONE;
    }
    bool ok=!cancel && h->choice;
    h->confirm=0;
    sound_play_effect(ok?SFX_ENTER:SFX_EXIT);
    if(!ok) return HC_NONE;
    if(cmd==HC_EXPORT || cmd==HC_IMPORT) {
        bool ok;
        if(cmd==HC_EXPORT) {
            settings_save(&m->settings);
            ok=!settings_write_failed() && !bookkeeping_favorites_unavailable()
               && bookkeeping_save_favorites(&m->bookkeeping) && snapshot_export(m->storage_prefix);
        } else ok=snapshot_request(m->storage_prefix);
        const char *msg=!ok?UI("Check backup and SD card","Comprueba la copia y la SD"):
            cmd==HC_EXPORT?UI("Backup verified","Copia verificada"):
            UI("Restart now to restore","Reinicia ahora para recuperar la copia");
        hub_literal(h->error,sizeof(h->error),msg);
        if(!ok) sound_play_effect(SFX_ERROR);
        return HC_NONE;
    }
    if(cmd==HC_STORE) {
        uint32_t *slot=&m->settings.video_presets[h->row[H_PROFILES]];
        uint32_t old=*slot;
        *slot=preset_pack(&m->settings);
        settings_save(&m->settings);
        if(settings_write_failed()) { *slot=old; strcpy(h->error,UI("Save failed","No se pudo guardar")); }
        return HC_NONE;
    }
    if(cmd==HC_RESET) {
        if(!settings_reset_to_defaults()) {
            menu_show_error(m,UI("Cannot save config-lnr.ini.","No se pudo guardar config-lnr.ini."));
            return HC_CLOSE;
        }
        menu_show_error(m,UI("Restart the N64 to apply defaults.","Reinicia la N64 para aplicar los ajustes."));
        return HC_CLOSE;
    }
    if(cmd==HC_HISTORY_CLEAR) {
        bookkeeping_history_clear_all(&m->bookkeeping);
        return HC_NONE;
    }
    if(cmd==HC_CLEAR) { bookkeeping_favorite_clear_all(&m->bookkeeping); h->favorite_count=0; }
    return cmd;
}

hub_cmd_t hub_input(hub_t *h,menu_t *m,const hub_context_t *ctx,path_t *target) {
    if(h->confirm) return confirm_input(h,m);
    int p=h->page;
    if(p==H_CRT) {
        if(m->actions.enter || m->actions.back || m->actions.options) {
            if(m->actions.enter) {
                int mx=m->settings.margin_x,my=m->settings.margin_y;
                m->settings.margin_x=h->crt_x;
                m->settings.margin_y=h->crt_y;
                int ox=m->settings.offset_x,oy=m->settings.offset_y;
                m->settings.offset_x=h->crt_dx;
                m->settings.offset_y=h->crt_dy;
                settings_save(&m->settings);
                if(settings_write_failed()) {
                    m->settings.margin_x=mx;
                    m->settings.margin_y=my;
                    m->settings.offset_x=ox;
                    m->settings.offset_y=oy;
                    hub_literal(h->error,sizeof(h->error),UI("Cannot save config-lnr.ini","Error al guardar config-lnr.ini"));
                    sound_play_effect(SFX_ERROR);
                    h->page=H_DISPLAY;
                    return HC_NONE;
                }
            }
            h->page=H_DISPLAY;
            sound_play_effect(m->actions.enter?SFX_ENTER:SFX_EXIT);
            return m->actions.options ? HC_CLOSE : HC_NONE;
        }
        if(m->actions.settings) { h->crt_x=CRT_X_BASE; h->crt_y=CRT_Y_BASE; h->crt_dx=h->crt_dy=0; }
        else {
            int dx=m->actions.go_right-m->actions.go_left;
            int dy=m->actions.go_down-m->actions.go_up;
            if(!dx && !dy) return HC_NONE;
            if(m->actions.go_fast) {
                /* C-Right and C-Up enlarge. Keep the chosen centre inside the raster. */
                int x=crt_limit(h->crt_x-dx,CRT_X_MIN,CRT_X_MAX,h->crt_x);
                int y=crt_limit(h->crt_y+dy,CRT_Y_MIN,CRT_Y_MAX,h->crt_y);
                if(h->crt_dx>=-x && h->crt_dx<=x) h->crt_x=x;
                if(h->crt_dy>=-y && h->crt_dy<=y) h->crt_y=y;
            } else {
                h->crt_dx=crt_limit(h->crt_dx+dx,-h->crt_x,h->crt_x,h->crt_dx);
                h->crt_dy=crt_limit(h->crt_dy+dy,-h->crt_y,h->crt_y,h->crt_dy);
            }
        }
        sound_play_effect(SFX_CURSOR);
        return HC_NONE;
    }
    if(m->actions.back || m->actions.options) {
        h->error[0]=0;
        if(h->music_failed && m->actions.options) {
            h->music_failed=h->music_dirty=false;
            return HC_CLOSE;
        }
        if(!save_music(h,m)) return HC_NONE;
        sound_play_effect(SFX_EXIT);
        if(p<=H_SETTINGS || m->actions.options) return HC_CLOSE;
        if(p==H_ART || p==H_LOCAL) release_art();
        h->page=(p==H_TOOLS && h->direct_files)?H_GAME:parent(p);
        return HC_NONE;
    }
    int dir=m->actions.go_left?-1:m->actions.go_right?1:0;
    if(p<=H_SETTINGS && (m->actions.tab_prev || m->actions.tab_next || dir)) {
        int step=m->actions.tab_prev?-1:m->actions.tab_next?1:dir;
        h->page=(p+step+3)%3;
        if(h->page==H_COLLECTION) count_favorites(h,m);
        h->error[0]=0;
        sound_play_effect(SFX_CURSOR);
        return HC_NONE;
    }
    if(!m->actions.go_up && !m->actions.go_down && !dir && !m->actions.enter &&
       !(m->actions.settings && (p==H_PROFILES || p==H_QUICK || (p==H_GAME && !h->from_sd && !h->empty_library)))) return HC_NONE;
    if(m->actions.settings && p==H_GAME && !h->from_sd && !h->empty_library) return HC_PLAY;
    rows_t a;
    rows_build(&a,h,m,ctx);
    if(!a.count) return HC_NONE;
    uint8_t *r=&h->row[p];
    if(*r>=a.count) *r=a.count-1;
    h->error[0]=0;
    h->music_failed=false;
    if(m->actions.go_up||m->actions.go_down) {
        *r=(*r+a.count+(m->actions.go_down?1:-1))%a.count;
        sound_play_effect(SFX_CURSOR);
        return HC_NONE;
    }
    row_t q=a.items[*r];
    if(p==H_QUICK && *r && m->actions.settings) { ask(h,HC_MARK); return HC_NONE; }
    if(p==H_PROFILES && m->actions.settings) { ask(h,HC_STORE); return HC_NONE; }
    if(q.cmd==HC_PRESET && m->actions.enter) {
        uint32_t slot=m->settings.video_presets[*r];
        if(!preset_read(slot,NULL)) { ask(h,HC_STORE); return HC_NONE; }
        h->trial_preset=slot;
        h->trial=(video_output_t){slot&3,!!(slot&4)};
        video_apply(h->trial);
        h->deadline=(uint32_t)get_ticks_ms()+VIDEO_TRIAL_MS;
        h->confirm=HC_VIDEO;
        return HC_NONE;
    }
    if(!q.key && !m->actions.enter) return HC_NONE;
    int cmd=q.cmd;
    if(h->from_sd && (p==H_GAME || p==H_MANAGE || p==H_TOOLS || p==H_FOLDER)) h->browser_index=*r-((p==H_GAME && h->emulator && *r)?1:0);
    if(cmd==HC_VIDEO) {
        video_try(h,m,*r);
        return HC_NONE;
    }
    if(q.page) {
        if(q.page==H_VIDEO) h->row[H_VIDEO]=video_saved(&m->settings).mode;
        if(q.page==H_CRT) {
            h->crt_x=m->settings.margin_x; h->crt_y=m->settings.margin_y;
            h->crt_dx=m->settings.offset_x; h->crt_dy=m->settings.offset_y;
        }
        h->page=q.page;
        sound_play_effect(SFX_ENTER);
        return HC_NONE;
    }
    if(cmd==HC_MORE) {
        h->sharp_profile=h->disk?SHARP_MISSING:rom_sharp_read(target,&h->sharpness);
        h->page=H_OPTIONS; sound_play_effect(SFX_ENTER); return HC_NONE;
    }
    if(cmd==HC_LOOK) {
        if(!target) { sound_play_effect(SFX_ERROR); return HC_NONE; }
        rom_config_get_art(target,h->art,&h->region);
        h->page=H_LOCAL;
        sound_play_effect(SFX_ENTER);
        return HC_NONE;
    }
    if(q.key || cmd==HC_LOCAL) {
        hub_cmd_t result=adjust(h,m,cmd==HC_LOCAL?K_DEFAULTS:q.key,dir?dir:1,target);
        sound_play_effect(h->error[0]?SFX_ERROR:SFX_SETTING);
        return result;
    }
    if(cmd==HC_EXPORT||cmd==HC_IMPORT||cmd==HC_UNPIN||cmd==HC_CLEAR||cmd==HC_HISTORY_CLEAR||cmd==HC_RESET||cmd==HC_SORT||
       cmd==HC_FOLDER_CLEAR||cmd==HC_DELETE||cmd==HC_LINKS||(cmd==HC_AUTO&&!m->settings.always_sort_az)||
       (cmd==HC_FAV && h->fav)) {
        if(cmd==HC_CLEAR) count_favorites(h,m);
        ask(h,cmd);
        sound_play_effect(SFX_ENTER);
        return HC_NONE;
    }
    if(cmd==HC_EXTERNAL) {
        static const menu_mode_t modes[]={MENU_MODE_CONTROLLER_PAKFS,MENU_MODE_RTC,MENU_MODE_FLASHCART,MENU_MODE_SYSTEM_INFO};
        h->mode=p==H_HW ? modes[*r] : MENU_MODE_CREDITS;
    }
    return cmd;
}


/* Preview mode owns both decoder lanes only while the opaque panel is
 * visible. No new heap, no copies of full-size sprites across frames.
 * Each RGBA16 thumbnail is exactly 266 cache lines, aligned to 64 bytes. */
enum { TW=112, TH=76, TS=TW*TH*2 };
_Static_assert(TS*3 <= sizeof(cover_scratch_t) && !(TS%64),"thumbnail workspace");
static surface_t thumb(int i) {
    return surface_make_linear(view_grid_preview_work()->focus.bytes+TS*i,FMT_RGBA16,TW,TH);
}
static int preview_type(hub_t *h,settings_t *s,int i) {
    return h->page==H_LOCAL && grid_image_valid(h->art[i]) ? h->art[i] : art_index(s,i);
}
static int preview_key(hub_t *h,settings_t *s,int i) {
    int region=h->page==H_LOCAL && h->region?h->region:s->image_region_default;
    return preview_type(h,s,i)+region*8;
}
void hub_prepare(hub_t *h,menu_t *m) {
    if(h->page!=H_ART && h->page!=H_LOCAL) return;
    if(!preview_active) {
        rspq_wait();
        ui_components_boxart_forget_focus();
        memset(previews,0,sizeof(previews));
        preview_active=true;
    }
    for(int n=0;n<3;n++) {
        int i=(n+h->row[h->page])%3;
        int key=preview_key(h,&m->settings,i)+1;
        if(previews[i]==key || previews[i]==-key) continue;
        if(!h->code[0] && (h->page==H_LOCAL || !h->from_sd)) {
            previews[i]=-key;
            continue;
        }
        if(!sound_before_art()) return;
        rspq_wait();
        char code[5]="NGEE";
        if(h->code[0]) memcpy(code,h->code,4);
        int v=preview_type(h,&m->settings,i);
        int r=(key-1)/8;
        char orig=code[3];
        char region[]=" EPJ";
        if(v==GRID_IMAGE_BOX_FRONT && r>0 && r<=3) code[3]=region[r];
        file_image_type_t type=ui_components_boxart_view_to_type(v);
        cover_scratch_t *slot=&view_grid_preview_work()->next;
        surface_t src;
        bool ok=false;
        char order[]={code[3],orig,'E','P','J','U','A','X','F','D','I','S'};
        for(int j=0;j<COUNT(order);j++) {
            if(memchr(order,order[j],j)) continue;
            code[3]=order[j];
            if(ui_components_boxart_load_baked(code,type,slot,&src)) { ok=true; break; }
        }
        previews[i]=ok ? key : -key;
        if(ok) {
            surface_t dst=thumb(i);
            data_cache_hit_writeback_invalidate(dst.buffer,TS);
            cover_fit_t fit=cover_fit(src.width,src.height,TW,TH);
            rdpq_attach_clear(&dst,NULL);
            rdpq_mode_push();
            rdpq_set_mode_standard();
            rdpq_mode_filter(FILTER_BILINEAR);
            rdpq_mode_alphacompare(1);
            rdpq_tex_blit(&src,fit.x,fit.y,&(rdpq_blitparms_t){.scale_x=fit.scale,.scale_y=fit.scale});
            rdpq_mode_pop();
            rdpq_detach_wait();
        }
        return;
    }
}

#define C(r,g,b) RGBA32(r,g,b,255)
#define NAVY C(9,14,25)
#define LINE C(44,63,92)
#define GOLD C(255,222,72)
#define BLUE C(23,66,142)
static void box(int x,int y,int w,int ht,color_t c) {
    if(w!=640 || ht!=480) { x+=ui_offset_x; y+=ui_offset_y; }
    ui_components_box_draw(x,y,x+w,y+ht,c);
}
static void txt(int x,int y,int w,int align,int style,const char *label) {
    if(!label||!*label||w<=0) return;
    rdpq_text_print(&(rdpq_textparms_t){.style_id=style,.width=w,.align=align,.wrap=WRAP_ELLIPSES},
                    FNT_DEFAULT,x+ui_offset_x,y+5+ui_offset_y,label);
}
static void center(int x,int y,int w,int style,const char *label) {
    txt(x,y,w,ALIGN_CENTER,style,label);
}
/* Short text boxes can reserve the ellipsis glyph even for one arrow.
   Draw the same four columns as the cursor for both directions. */
static void tip(int x,int y,int dir,color_t ink) {
    for(int i=0;i<4;i++) box(x+(i*2-3)*dir,y-6+i*2,2,13-i*4,ink);
}
static void selection(int x,int y,int w,int height) {
    box(x,y-height/2,w,height,BLUE);
    box(x,y-height/2,w,2,C(63,164,255));
    tip(x+11,y,1,GOLD);
}
static void icon(int k,int x,int y) {
    /* Tiny masks expanded as horizontal runs, no sprite sheets in RDRAM. */
    static const uint8_t marks[][7]={
        {0},{28,34,34,62,34,34,34},{119,85,119,0,119,85,119},
        {15,9,15,9,59,107,48},{127,65,65,65,127,8,62},
        {112,95,65,127,65,65,127},{28,54,99,107,99,54,28},
        {8,28,127,62,62,54,34},{28,42,73,77,65,34,28},
        {79,72,78,72,74,112,32},{0},{28,127,0,34,42,42,62},
        {99,65,8,28,8,65,99},{28,54,93,119,63,48,28},
        {28,34,34,34,29,6,3},{127,65,99,73,71,65,127},
        {92,98,113,1,65,34,28},{8,42,73,73,65,34,28},
        {29,35,71,0,113,98,92} /* paired refresh arrows */
    };
    if(k<=0 || k>=COUNT(marks)) return;
    color_t colors[]={C(0,0,0),C(110,213,255),C(79,237,157),C(255,148,132),C(197,156,255),GOLD,C(173,197,245)};
    color_t c=k==11 ? C(255,143,118):colors[1+(k-1)%6];
    for(int a=0;a<7;a++) {
        int mask=marks[k][a];
        for(int b=0;b<7;) {
            if(!(mask&(64>>b))) { ++b;continue; }
            int start=b++;
            while(b<7 && (mask&(64>>b))) ++b;
            box(x+3*start,y-10+a*3,3*(b-start),3,c);
        }
    }
}
static void draw_tabs(hub_t *h, const hub_context_t *ctx,rows_t *a) {
    if(h->page<=H_SETTINGS) {
        const char *names[]={ctx?ctx->title:UI("Game","Juego"),UI("Collection","Colección"),UI("Settings","Ajustes")};
        for(int i=0;i<3;i++) {
            int x=74+i*166;
            bool sel=h->page==i;
            box(x,28,160,40,sel?C(221,235,255):LINE);
            box(x+2,30,156,36,sel?C(49,67,99):C(21,30,48));
            if(sel) box(x,64,160,4,GOLD);
            center(x+2,48,156,STL_DEFAULT,names[i]);
        }
        for(int i=0;i<2;i++) {
            int x=i?574:38;
            shelf_shoulder(x+ui_offset_x,35+ui_offset_y,28,26,i!=0);
        }
    } else {
        txt(42,48,118,ALIGN_LEFT,STL_BLUE,a->section);
        tip(170,48,1,C(166,181,202));
        txt(189,48,354,ALIGN_LEFT,STL_DEFAULT,a->title);
        for(int i=0;i<4;i++) box(553+i*12,41,8,15,ui_components_rainbow_color(84-i*26,235));
    }
}
static void help(const char *msg) {
    box(56,354,528,2,LINE);
    center(56,378,23,STL_BLUE,"i");
    txt(85,378,499,ALIGN_LEFT,STL_DEFAULT,msg);
}
static void show_confirm(hub_t *h,menu_t *m) {
    (void)m;
    const char *title="",*detail="",*accept=UI("Confirm","Confirmar");
    char line[64];
    if(h->confirm==HC_VIDEO) {
        int32_t left=video_remaining(h);
        if(left<0) left=0;
        if(left>VIDEO_TRIAL_MS) left=VIDEO_TRIAL_MS;
        center(60,108,520,STL_YELLOW,UI("Can you see the picture?","¿Ves bien la imagen?"));
        video_summary(line,sizeof(line),h->trial);
        box(115,134,410,73,BLUE);
        center(119,155,402,STL_DEFAULT,line);
        center(119,184,402,STL_YELLOW,video_name(h->trial.mode));
        center(60,240,520,STL_GREEN,UI("Press START to keep this mode","Pulsa START para guardar el cambio"));
        snprintf(line,sizeof(line),UI("Reverting in %d s","Se recuperará el modo anterior en %d s"),(int)((left+999)/1000));
        center(56,283,528,STL_DEFAULT,line);
        box(115,308,410,8,LINE);
        int width=410*left/VIDEO_TRIAL_MS;
        if(width) box(115,308,width,8,GOLD);
        help(UI("One press is enough. B cancels now.","Basta una pulsación. B cancela al instante."));
        ui_components_actions_bar_buttons_draw(NULL,UI("B: Cancel","B: Cancelar"),UI("S: Keep","S: Guardar"),NULL,NULL);
        return;
    }
    switch(h->confirm) {
    case HC_EXPORT: title=UI("Update the SD backup?","¿Actualizar la copia de la SD?"); detail=UI("Settings, favorites and libraries","Ajustes, favoritos y bibliotecas"); break;
    case HC_IMPORT: title=UI("Restore the SD backup?","¿Recuperar la copia de la SD?"); detail=UI("Current data will be replaced. Restart after.","Sustituye los datos actuales. Reinicia después."); break;
    case HC_MARK: title=UI("Remove this shortcut?","¿Quitar este acceso rápido?"); detail=UI("The folder stays on SD.","La carpeta se conserva en la SD."); break;
    case HC_STORE: title=UI("Save current video setup?","¿Guardar la imagen actual?"); detail=UI("Replaces the selected profile.","Sustituye el perfil seleccionado."); break;
    case HC_UNPIN:
        snprintf(line,sizeof(line),UI("Unpin %.*s?","¿Desfijar %.*s?"),42,h->library);
        title=line;
        detail=UI("Only the tab will be removed.","Solo se quitará la pestaña.");
        accept=UI("Unpin","Desfijar");
        break;
    case HC_CLEAR: {
        int n=h->favorite_count;
        snprintf(line,sizeof(line),UI("Clear all favorites (%d)?","¿Borrar todos los favoritos (%d)?"),n);
        title=line; detail=UI("Games and saves stay on SD.","Los juegos y las partidas se conservan."); accept=UI("Clear favorites","Borrar favoritos"); break;
    }
    case HC_HISTORY_CLEAR:
        title=UI("Clear history?","¿Borrar historial?"); detail=UI("This removes all recent entries.","Se vaciará la lista de juegos recientes."); break;
    case HC_RESET:
        title=UI("Reset settings?","¿Restablecer ajustes?"); detail=UI("Restart to restore the defaults.","Recuperarás los valores iniciales al reiniciar."); break;
    case HC_SORT: case HC_AUTO:
        title=h->confirm==HC_AUTO?UI("Always sort A-Z?","¿Ordenar siempre de A a Z?"):UI("Sort favorites A-Z?","¿Ordenar favoritos de A a Z?");
        detail=UI("Replaces manual order. First scan may take time.","Sustituye el orden manual. Puede tardar un poco."); break;
    case HC_FAV:
        title=UI("Remove from favorites?","¿Quitar de favoritos?"); detail=h->title; break;
    case HC_DELETE:
        title=UI("Delete from SD permanently?","¿Eliminar de la SD definitivamente?"); detail=h->title; accept=UI("Delete","Eliminar"); break;
    case HC_LINKS:
        title=UI("Clear all disc links?","¿Borrar todos los enlaces de disco?"); detail=UI("Discs will need to be linked again.","Tendrás que volver a enlazar los discos."); break;
    case HC_FOLDER_CLEAR:
        title=UI("Remove folder from favorites?","¿Quitar la carpeta de favoritos?"); detail=UI("Files on SD will be kept.","Los archivos de la SD se conservan."); break;
    }
    center(60,125,520,STL_ORANGE,"!");
    center(58,164,524,STL_YELLOW,title);
    center(54,201,532,STL_DEFAULT,detail);
    if(h->confirm==HC_UNPIN)
        center(54,226,532,STL_DEFAULT,UI("Your games and favorites will stay.","Se conservan los juegos y los favoritos."));
    selection(125,261+h->choice*44,390,39);
    center(148,261,344,STL_DEFAULT,UI("Cancel","Cancelar"));
    center(148,305,344,STL_ORANGE,accept);
    help(UI("Press B to leave without changes.","Pulsa B para salir sin cambiar nada."));
    ui_components_actions_bar_buttons_draw(UI("A: Select","A: Elegir"),UI("B: Cancel","B: Cancelar"),NULL,NULL,NULL);
}
static void show_art(hub_t *h,settings_t *s) {
    const char *label[]={UI("Gallery","Galería"),UI("Details","Ficha"),UI("Launch","Al jugar")};
    for(int i=0;i<3;i++) {
        int x=53+i*180;
        bool sel=h->row[h->page]==i;
        if(sel) { box(x,85,174,108,LINE);box(x,190,174,3,GOLD); }
        int key=preview_key(h,s,i)+1;
        if(preview_active && previews[i]==key) {
            surface_t src=thumb(i);
            rdpq_mode_push(); rdpq_set_mode_copy(false);
            rdpq_tex_blit(&src,x+31+ui_offset_x,89+ui_offset_y,NULL);
            rdpq_mode_pop();
        } else center(x,124,174,STL_GRAY,preview_active && previews[i]==-key?UI("No art","Sin imagen"):"...");
        center(x,174,174,sel?STL_YELLOW:STL_DEFAULT,label[i]);
    }
}
void hub_draw(hub_t *h,menu_t *m,const hub_context_t *ctx,component_boxart_t *art) {
    if(h->confirm==HC_VIDEO && h->trial_preset) {
        uint32_t v=h->trial_preset;
        ui_offset_x=(int)((v>>14)&127)-32;
        ui_offset_y=(int)((v>>21)&63)-24;
        int x=(v>>3)&63,y=(v>>9)&31;
        box(x,y,640-2*x,480-2*y,GOLD);
        box(x+3,y+3,634-2*x,474-2*y,NAVY);
        show_confirm(h,m);
        ui_offset_x=m->settings.offset_x;
        ui_offset_y=m->settings.offset_y;
        return;
    }
    if(h->page==H_CRT) {
        int x=h->crt_x,y=h->crt_y;
        int ox=ui_offset_x,oy=ui_offset_y;
        ui_offset_x=h->crt_dx; ui_offset_y=h->crt_dy;
        box(0,0,640,480,C(0,0,0));
        box(x,y,640-2*x,480-2*y,C(111,222,255));
        box(x+2,y+2,636-2*x,476-2*y,NAVY);
        for(int i=1;i<8;i++) box(x+(640-2*x)*i/8,y+2,1,476-2*y,LINE);
        for(int i=1;i<6;i++) box(x+2,y+(480-2*y)*i/6,636-2*x,1,LINE);
        for(int i=0;i<2;i++) for(int j=0;j<2;j++) {
            box(i?620-x:x,j?477-y:y,20,3,GOLD);
            box(i?637-x:x,j?460-y:y,3,20,GOLD);
        }
        box(61,124,518,232,NAVY);
        char buf[64];
        center(70,148,500,STL_YELLOW,UI("CRT calibration","Calibración CRT"));
        snprintf(buf,sizeof(buf),UI("Position    X %+d    Y %+d","Posición    X %+d    Y %+d"),h->crt_dx,h->crt_dy);
        center(70,185,500,STL_BLUE,buf);
        snprintf(buf,sizeof(buf),UI("Size    %d x %d   /   Margins %d x %d","Tamaño    %d x %d   /   Márgenes %d x %d"),640-2*x,480-2*y,x,y);
        center(70,211,500,STL_YELLOW,buf);
        center(70,250,500,STL_DEFAULT,UI("D-pad or stick    Move","Cruceta o stick    Mover"));
        center(70,278,500,STL_DEFAULT,UI("C Left / Right    Width","C Izquierda / Derecha    Ancho"));
        center(70,306,500,STL_DEFAULT,UI("C Down / Up    Height","C Abajo / Arriba    Alto"));
        center(70,336,500,STL_GRAY,UI("Keep all four corners visible.","Deja visibles las cuatro esquinas."));
        center(60,395,520,STL_DEFAULT,UI("A Save     B Cancel     START Defaults","A Guardar     B Cancelar     START Restaurar"));
        ui_offset_x=ox; ui_offset_y=oy;
        return;
    }
    rows_t a;
    if(h->page==H_COLLECTION && h->favorite_count<0) count_favorites(h,m);
    rows_build(&a,h,m,ctx);
    int p=h->page;
    int row=h->row[p];
    if(row>=a.count) h->row[p]=row=a.count?a.count-1:0;
    box(0,0,640,480,C(0,0,0));
    draw_tabs(h,ctx,&a);
    ui_components_dialog_draw(560,324);
    box(40,78,560,324,NAVY);
    if(m->settings.show_fps) shelf_rate(VISIBLE_AREA_X1-83,415+ui_offset_y);
    if(h->confirm) { show_confirm(h,m); return; }
    if(!a.count) return;
    bool images=p==H_ART || p==H_LOCAL;
    bool game=p==H_GAME && !h->from_sd && !h->empty_library;
    int top=85,left=52,bottom=349;
    if(images) {
        show_art(h,&m->settings);
        top=197; bottom=397;
    } else if(game) {
        txt(62,111,370,ALIGN_LEFT,STL_YELLOW,h->title);
        txt(438,111,139,ALIGN_RIGHT,h->fav?STL_YELLOW:STL_BLUE,h->fav?UI("* Favorite","* Favorito"):UI("Library","Biblioteca"));
        box(60,134,520,2,LINE);
        if(!ui_components_boxart_blit(art,58+ui_offset_x,146+ui_offset_y,197,160,true))
            center(58,216,197,STL_GRAY,UI("No artwork","Sin imagen"));
        center(55,326,204,STL_BLUE,h->caption);
        left=267;top=143;
    } else if(p==H_GAME) {
        txt(65,110,510,ALIGN_LEFT,STL_YELLOW,h->title);
        box(60,131,520,2,LINE);
        top=138;
    } else if(p==H_AUDIO) {
        char label[80];
        settings_t *s=&m->settings;
        const char *song=bgm_playing();
        hub_literal(label,sizeof(label),song?song:UI("Music off","Música apagada"));
        icon(3,68,116);
        txt(105,103,463,ALIGN_LEFT,STL_YELLOW,label);
        txt(105,128,463,ALIGN_LEFT,STL_BLUE,
            s->bgm_enabled && bgm_is_sd(s->bgm_source) ? BGM_FOLDER "/" :
            s->bgm_enabled && s->bgm_source==BGM_NEON ? UI("Built-in loop  /  96 s","Tema integrado  /  96 s  /  En bucle"):
            s->bgm_enabled ? UI("Built-in loop  /  30 s","Tema integrado  /  30 s  /  En bucle"):
            UI("Effects and rumble are independent.","Los efectos y la vibración son independientes."));
        box(60,147,520,2,LINE); top=151;
    } else if(p==H_VIDEO) {
        char line[64];
        video_summary(line,sizeof(line),video_saved(&m->settings));
        center(56,110,528,STL_YELLOW,line);
        center(56,139,528,STL_BLUE,UI("Menu only. Games set their own signal.","Solo el menú. Cada juego controla su salida."));
        box(60,162,520,2,LINE);
        top=172;
    } else if(p==H_LANG) {
        center(54,139,532,STL_YELLOW,UI("Choose your next adventure!","¡Elige tu próxima aventura!"));
        top=162;
    }
    int pitch=(bottom-top)/a.count;
    if(pitch>44) pitch=44;
    int y=(bottom+top-(a.count-1)*pitch)/2;
    for(int i=0;i<a.count;i++,y+=pitch) {
        row_t *q=&a.items[i];
        bool sel=i==row;
        bool arrow=q->page || q->icon==10 || q->cmd==HC_EXTERNAL || q->cmd==HC_SESSION;
        bool adj=q->key && q->key!=K_AUDIO_STATS;
        if(sel) selection(left,y,588-left,pitch-2);
        int x=left+25;
        if(q->icon && q->icon!=10) { icon(q->icon,x,y); x+=36; }
        int end=arrow?548:571;
        int split=p==H_PROFILES ? 275 : q->key==K_SONG ? 210 : q->key==K_VOLUME ? 327 : 385;
        bool preview=(q->cmd==HC_SESSION && get_memory_size()<(8<<20)) || (p==H_SYSTEM && !q->cmd && !q->page && !q->key);
        txt(x,y,(q->value ? split-8 : end)-x,ALIGN_LEFT,preview || (p==H_GAME && h->missing_folder && !i)?STL_GRAY:
            q->icon==11?STL_ORANGE:STL_DEFAULT,q->name);
        if(q->key==K_VOLUME) {
            for(int j=0;j<10;j++) box(350+j*14,y-7,10,15,j<m->settings.bgm_volume?(sel?GOLD:C(103,201,247)):LINE);
            split=494;
        }
        if(q->value) {
            int x0=split, x1=end;
            if(adj) {
                if(sel) { tip(split+7,y,-1,GOLD);tip(end-5,y,1,GOLD); }
                x0+=18; x1-=18;
            }
            txt(x0,y,x1-x0,ALIGN_RIGHT,sel?STL_YELLOW:STL_BLUE,q->value);
        }
        if(arrow) tip(564,y,1,preview?C(145,151,166):sel?GOLD:C(166,181,202));
    }
    row_t q=a.items[row];
    const char *hint=q.help;
    if(p==H_AUDIO && m->settings.bgm_enabled && bgm_status()!=MUSIC_OK)
        hint=bgm_status()==MUSIC_MEMORY ? UI("Low memory. Check the current song.","Poca memoria. Comprueba qué tema está sonando.") :
          UI("Check the song or convert it to WAV64.","Revisa la pista o conviértela a WAV64.");
    char hint_buffer[96];
    if(q.cmd==HC_UNPIN) {
        snprintf(hint_buffer,sizeof(hint_buffer),"%.39s  /  %s",h->library,hint);
        hint=hint_buffer;
    }
    if(!images) help(h->error[0]?h->error:hint);
    else if(h->error[0]) ui_components_messagebox_draw("%s",h->error);
    if(h->music_failed) {
        ui_components_actions_bar_buttons_draw(NULL,UI("B: Retry","B: Reintentar"),NULL,NULL,UI("Z: Exit unsaved","Z: Salir sin guardar"));
        return;
    }
    const char *verb=p==H_VIDEO ? UI("A: Test","A: Probar") :
        q.key==K_AUDIO_STATS ? UI("A: Reset stats","A: Reiniciar datos") :
        q.key?UI("A: Change","A: Cambiar"):UI("A: Select","A: Elegir");
    const char *start_key=p==H_PROFILES?UI("S: Save","S: Guardar"):
        (p==H_QUICK && row)?UI("S: Remove","S: Quitar"):NULL;
    ui_components_actions_bar_buttons_draw(verb,UI("B: Back","B: Volver"),start_key,NULL,UI("Z: Close","Z: Cerrar"));
}

/* Kept for callers of the legacy mode ID. Z uses the shared panel in place. */
static hub_t standalone;
void view_settings_init(menu_t *menu) {
    (void)menu;
    hub_begin(&standalone,false,NULL,NULL,NULL);
    standalone.page=H_SETTINGS;
}
void view_settings_display(menu_t *menu,surface_t *display) {
    hub_cmd_t command=hub_input(&standalone,menu,NULL,NULL);
    if(command==HC_LAYOUT || command==HC_CLEAR) view_grid_invalidate_settings();
    if(command==HC_REFRESH) {
        hub_leave(&standalone,menu);
        view_grid_from_browser(command);
        menu->next_mode=MENU_MODE_GAMES_GRID;
        menu->load.load_return_mode=0;
        return;
    }
    if(command==HC_CLOSE || standalone.page<H_SETTINGS) {
        hub_leave(&standalone,menu);
        menu->next_mode=menu->load.load_return_mode ? menu->load.load_return_mode : MENU_MODE_BROWSER;
        menu->load.load_return_mode=0;
        standalone.page=H_SETTINGS;
    }
    hub_prepare(&standalone,menu);
    rdpq_attach(display,NULL);
    hub_draw(&standalone,menu,NULL,NULL);
    rdpq_detach_show();
}
