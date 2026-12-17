#ifndef LNR_WELCOME_H
#define LNR_WELCOME_H

/* Main font only. Color tags refer to the normal font styles in fonts.h.
   A single format call per frame, no separate textures or cached paragraph.
   The folder prompts refer to the detected on-disk name, never a translation. */
#define WELCOME_TITLE "^03N64ever-LNR  /  LaNaveRETRO^00\n\n"
#define WELCOME_THANKS "\n\n^07¡Gracias, Bjerreman! / Thanks, Bjerreman!"
#define INTRO_BUTTONS "Press any button / Pulsa un botón"
#define WELCOME_LANGUAGE "A: Language / Idioma"
#define WELCOME_NEW WELCOME_TITLE \
    "^02Añade tu primer favorito^00\n" \
    "Pulsa Z para abrir el explorador.\n" \
    "Abre la carpeta de tus juegos con A.\n" \
    "Elige un juego y mantén pulsado B para añadirlo.\n" \
    "Pulsa START para volver a Favoritos.\n\n" \
    "^01Add your first favorite^00\n" \
    "Press Z to open the file browser.\n" \
    "Press A to open your games folder.\n" \
    "Highlight a game and hold B to add it.\n" \
    "Press START to return to Favorites." WELCOME_THANKS
#define WELCOME_FOLDER WELCOME_TITLE \
    "^02Hemos encontrado la carpeta SD:/%s/^00\n" \
    "Pulsa START para añadir sus juegos a Favoritos.\n" \
    "Si prefieres elegirlos, abre el explorador con Z.\n" \
    "Mantén B sobre cada juego y vuelve con START.\n\n" \
    "^01We found the SD:/%s/ folder^00\n" \
    "Press START to add its games to Favorites.\n" \
    "To pick individual games, press Z to browse.\n" \
    "Hold B on each game, then press START to return." WELCOME_THANKS
#endif
