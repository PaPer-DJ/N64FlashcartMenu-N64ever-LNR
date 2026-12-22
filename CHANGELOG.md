# Changelog — N64ever-LNR

## v2.0.0-beta.2 · 22 de diciembre de 2026

- **Nitidez de los juegos con Expansion Pak.** Prueba Original, Mejorada y Máxima desde Pantalla y tema o desde las opciones de cada juego. Hay 112 perfiles experimentales para ediciones concretas. Comprueba tu copia sin conexión con Docs/Vistas.html. Los trucos manuales tienen prioridad. El ajuste es independiente de 480i Suavizado.
- **Fichas y arranque.** La región se muestra como USA, EUR, JAP y otras abreviaturas según la ROM. Se mantiene la fecha de su edición. Hay aviso de Expansion Pak obligatorio también con START, correcciones de vídeo al arrancar, Datel, CIC 5101 y una opción avanzada de limpieza de RDRAM.
- **Controller Pak y partidas.** Lectura de capacidad, nombres recuperables al restaurar notas, progreso al crear partidas y protección de la copia .bak.
- **Explorador.** Mejoras de decodificación de PNG y JPEG. Algunas carátulas grandes siguen tardando al cargarse desde la tarjeta. Se incluyen dos imágenes de prueba. El reproductor de Archivos lee etiquetas ID3 y permite probar FLAC. La música de fondo sigue usando MP3 y WAV64.
- **Opciones experimentales.** Configuración de emuladores con /menu/emulators.ini y detección de extensiones de MSX y ZX Spectrum con emulador externo. Intercambio de discos 64DD solo con N64 NTSC, 8 MB, discos compatibles y lista .swap explícita. Usa duplicados de los discos.

[Instalación, requisitos y descargas](RELEASE-NOTES.md)


## v1.5.2 · Revisión documental R1 · 21 de diciembre de 2026

- [Paquete FULL organizado](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-FULL-SC64-Docs-R1.zip) con el mismo `sc64menu.n64` de la v1.5.2 estable. Quien tenga esa versión puede dejar la microSD como está.
- [Guía rápida · 8 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Guia-Rapida.pdf) · [Manual de usuario · 52 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Manual-de-Usuario.pdf) · [LEEME en texto](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/LEEME-README.txt).
- Galería local con 80 capturas en `Docs`, conversor en `Tools`, fuente japonesa y ejemplo en `Extras` y avisos revisados en `Licenses`.
- [Sumas de la revisión R1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/SHA256SUMS-R1.txt). Se conservan las descargas originales para que los enlaces anteriores sigan funcionando.

## v1.5.2 · 20 de diciembre de 2026

**Edición estable de cierre de la serie 1.x para SummerCart64.** Reúne las mejoras de las betas 1.5.0 y muestra la versión estable en la primera línea de créditos.

### Explorar la microSD

- Fija hasta ocho carpetas como pestañas independientes. Cada una tiene el icono de Archivos. Las bibliotecas de N64 conservan sus galerías de carátulas.
- La guía **+ Biblioteca** aparece mientras no haya bibliotecas de N64. Explica las dos opciones del menú Z y desaparece al fijar la primera biblioteca.
- Elige **Portada**, **Mix2**, **Wheel** o **No** para las ROMs de emuladores. Al abrir la ficha se muestra una imagen, el emulador y los metadatos locales disponibles en `gamelist.xml`.
- Con Portada y Mix2, el menú busca primero una imagen con el mismo nombre que la ROM en la raíz de `media`. Wheel da prioridad al logotipo.
- Ocultar los elementos protegidos oculta también los archivos y carpetas que empiezan por un punto. Las ayudas de Z explican cómo añadir o quitar juegos de Favoritos y gestionar archivos.

### Colección, imagen y fichas

- Busca en la galería activa, deja que **Sorpréndeme** elija un juego, ordena temporalmente tus favoritos o deshaz el último movimiento.
- Guarda accesos rápidos, comprueba rutas y crea una copia de la colección. Hay un diagnóstico para revisar la galería en 4 y 8 MB.
- Guarda dos perfiles de pantalla. **Pantalla y tema** tiene iconos y distingue 480i de 480i Suavizado.
- Los puertos aparecen a la izquierda. A la derecha van memoria, música, efectos y hora o FPS.
- La ficha de N64 indica el máximo de jugadores locales verificado para esa ROM, con independencia de los mandos conectados.

### Distribución

- Se ha recompilado el menú como **v1.5.2 ESTABLE**. La compilación conserva los recursos de la beta.4.
- El ZIP FULL original del 20 de diciembre dejaba a mano solo el menú, el README y este historial. Las capturas actuales y la documentación complementaria están en `docs`, los avisos en `license` y el conversor de Windows, la fuente japonesa y el ejemplo de medios en `Opcional`.

[Guía de la v1.5.2](GUIA-1.5.2.md) · [Descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.2) · [Compilación](ARTWORK.md#reproduce-v152)

## v1.5.0-beta.3 · Beta pública / Public pre-release · 2026-12-20

[Guía y capturas](GUIA-1.5.0-beta.3.md) · [Notas y descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.0-beta.3)

- Carátulas de emuladores permite elegir Portada, Mix2, Wheel o No desde Archivos y Ajustes. Se muestra una imagen por vista. El lector conserva la prioridad de las imágenes sueltas para Portada y Mix2. Wheel busca primero el logotipo. La ficha consulta el XML bajo demanda.
- Se pueden fijar hasta ocho carpetas, ocultar elementos que empiezan por punto y acceder a las bibliotecas directamente desde las pestañas. Se retira el separador entre memoria y reloj.
- Búsqueda, Sorpréndeme, vista temporal A-Z, deshacer un movimiento, revisión de rutas, accesos rápidos, copia de la colección y diagnóstico de galería.
- Perfiles de imagen, iconos en Pantalla y tema y etiqueta 480i Suavizado.

**English.** Single-image artwork previews and launch cards for emulated ROMs, local XML, pinned folders, hidden dotfiles, collection search, backup, diagnostics and video profiles.

## v1.4.0 · Estable / Stable · 2026-12-20

[Guía y capturas](GUIA-1.4.0.md) · [English](GUIA-1.4.0.md#english) · [Notas y descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.4.0)

**Desde la última estable v1.3.0.** Integra la serie pública 1.3.1 y los ajustes de las cuatro pruebas 1.4.0. PaPer-DJ ha validado el mismo archivo en CRT con los dos Paks. Se conserva `v1.4.0-beta.4-FULL` en los créditos.

- Galería 5 × 3 con títulos limpios, desplazamiento de nombres largos y botones C para páginas, extremos o iniciales. B cancela un movimiento y A o START colocan.
- Mandos compactos junto a sus accesorios, memoria a la derecha y selector de hora, FPS o ninguno. Alineación con L y R para evitar cortes en CRT. Logo ampliado.
- Atkinson a 17 puntos. Fichas con compatibilidad de accesorios, RAM, nombre de archivo y jugadores locales en ediciones contrastadas.
- Entrelazado suavizado, progresivo, PAL60 en consolas PAL, confirmación temporal y calibración CRT en ambos ejes.
- Desfijar desde la biblioteca, tamaños y gestión directa en Archivos, preferencias en `config-lnr.ini` y nueva pantalla de carga.

**Since v1.3.0.** All public 1.3.1 improvements plus the CRT-tested dashboard, larger Atkinson, page and letter jumps, clearer game cards with player counts when verified, and the same FULL binary on both RAM configurations. Full source and Windows converter remain separate downloads.

## v1.3.1-beta.3 · Beta pública / Public pre-release · 2026-12-19

[Guía y capturas / Visual guide](GUIA-1.3.1-beta.3.md) · [Notas / Release notes](RELEASE-NOTES.md)

- En Favoritos con orden manual, **B** recoge la carátula. Otra pulsación de **B** cancela y restaura el orden, la selección y la fila visible. **A** o **START** colocan y guardan.
- Durante la vista previa solo se desplazan índices. Se aplaza el guardado de metadatos de carátulas. Si falla la escritura, el menú conserva el orden anterior y permite reintentar o cancelar.
- Mantener R para quitar, B para cambiar la estrella en una biblioteca y el bloqueo de A-Z conservan su comportamiento.
- PaPer-DJ ha validado la ROM con ambos Paks. La beta conserva su identificador de prueba `v1.3.1-b2-move.1-FULL` y los ajustes de vídeo existentes.

**English** · In Favorites, B picks up a game and B again cancels, restoring the original selection and scroll. A or START places the cover. Failed writes can be retried or cancelled. PaPer-DJ tested this exact menu with both Paks. The public pre-release retains its internal build label.

## v1.3.1-beta.2 · Beta pública / Public pre-release · 2026-12-19

[Guía y capturas / Visual guide](GUIA-1.3.1-beta.2.md) · [Notas / Release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.1-beta.2)

- **Vídeo del menú**. Ajustes → Pantalla y tema → Salida de vídeo permite probar entrelazado original, entrelazado suavizado y progresivo. NTSC y PAL-M usan 480i o 240p. PAL ofrece 576i o 288p a 50 Hz y 480i o 240p con Forzar PAL60, ahora en esa misma pantalla.
- **Confirmación**. A inicia la prueba. START guarda en `config-lnr.ini` durante cinco segundos. B, Z, el fin de la cuenta atrás o un error de escritura restauran el modo anterior. Los juegos y emuladores gestionan su propia señal.
- **Lectura**. Iconos L/R de 16 × 16 con contraste fijo en Ajustes y las pestañas principales. Mismas dimensiones de la galería 5 × 3, temas y fuentes.
- **Pruebas**. Simulaciones de las cuatro combinaciones de sistema y frecuencia con los tres modos, comprobación del temporizador y de la persistencia, capturas bilingües en PC y pruebas pendientes en consola con ambos Paks.

**English** · Test original interlaced, smoothed interlaced or progressive in Video output. PAL60 moved into this panel on PAL systems. A starts a trial, START saves within five seconds, and B, Z, timeout or write failure restores the previous mode. High-contrast L/R graphics work across both fonts and four themes. Physical console checks remain pending.

## v1.3.1-beta.1 · Beta pública / Public pre-release · 2026-12-19

[Guía visual y pruebas por Pak / Illustrated test guide](GUIA-1.3.1-beta.1.md) · [Notas / Release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.1-beta.1)

- **Bibliotecas** — Z permite desfijar la pestaña activa. La confirmación identifica la biblioteca y empieza en Cancelar. Las pestañas vacías permiten revisar la carpeta y retirar el acceso.
- **Archivos** — Tamaños visibles al estrenar la beta. Acciones directas en Z para ficheros normales. Se mantienen los menús de juegos y carpetas y la confirmación de borrado.
- **CRT** — Desplazamiento horizontal y vertical con la cruceta o el stick. Los botones C ajustan dimensiones y START recupera 16 × 12 centrado.
- **Carga de N64** — Imagen proporcional de hasta 224 × 196, reloj, información de P1 a P4 y progreso. La misma interfaz se usa desde Archivos y la galería.
- **Ajustes** — Importación inicial desde `config.ini` a `config-lnr.ini`, guardado verificado y respaldo. Las listas de la colección continúan compartidas.

English · Unpin from the active tab, including empty libraries. File sizes default to visible and regular files open their actions directly. Move and resize the CRT frame. Review larger artwork, the date and connected accessories on game launch. Preferences migrate once to a dedicated LNR file. The stable channel remains v1.3.0 pending hardware tests.

## v1.3.0 · Cuatro temas y Archivos / Four themes and Files · 2026-12-19

**Estable · SummerCart64 FULL** · [Guía / Guide](GUIA-1.3.0.md) · [Novedades / Release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0) · [Pruebas / Checks](BUILD-VERSIONS.md#stable-130)

- Modern de serie, Classic, Premium y Retrowave en Favoritos, bibliotecas y Archivos. Galería de 5 × 3 en Pequeño con cualquier formato y títulos opcionales.
- Pantalla y tema reúne los ajustes nuevos. Memoria 4M/8M, puertos y accesorios, música y efectos, FPS opcionales y calibración CRT con punto de partida 16 × 12.
- Archivos cierra el recorrido circular de pestañas. Muestra once filas y una vista lateral que espera 240 ms y cede prioridad al audio. + Biblioteca permanece accesible.
- A Ver, START Jugar, B Mover con una pulsación en orden manual y B para cambiar el favorito en bibliotecas. En Archivos, B sube y mantener B cambia la estrella.
- PaPer-DJ ha validado en consola los dos Paks. Mismo binario que v1.3.0-beta.1-FULL. El conversor y los 2.778 recursos de DragonFS se conservan respecto a la v1.2.0.

**English.** Four gallery and Files themes, CRT adjustment, separate status indicators and an optional menu FPS meter. Files has its own tab and deferred N64 previews. Tap B to reorder manual Favorites or toggle a library star. The original hardware-tested menu and Windows converter are byte-identical to their test builds.

## v1.2.0 · Música y nueva navegación / Music and navigation · 2026-12-18

**Estable · SummerCart64 FULL** · [Guía / Guide](GUIA-1.2.0.md) · [Novedades / Release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.2.0) · [Pruebas / Checks](BUILD-VERSIONS.md#stable-120)

- Dos temas originales en bucle, Andén de neón y Órbita 64. Reproducción externa MP3 y WAV64, listas mixtas, volumen y selección persistentes. LNR Music para Windows x64 incluido y por separado.
- Panel Z contextual, tres vistas de arte configurables, seis grupos de ajustes y confirmaciones con Cancelar preseleccionado.
- Lectura incremental de bibliotecas y reutilización del catálogo en la sesión. La carga de carátulas da prioridad al audio. Se mantienen los favoritos y el historial.
- Pequeño + Cuadrado conserva 5 × 3. Corregida la pérdida de la tercera fila con cajas japonesas verticales en Pequeño. Grande conserva sus dimensiones.
- PaPer-DJ confirma el menú en Nintendo 64 con ambos Paks y el conversor en Windows. Los identificadores internos de las pruebas se conservan.

**English.** Added two built-in loops, SD music, a standalone and bundled Windows converter, a contextual Z menu, incremental scans and audio-aware cover loading. Fixed small Japanese boxes losing the third row. Both RAM configurations and the Windows converter were tested by PaPer-DJ.

## v1.1.2 · La ficha de juego / Inspect (2026-12-17)

**Stable · SummerCart64 FULL.** [Español / English](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.2) · [Guía](GUIA-1.1.2.md) · [Checks](BUILD-VERSIONS.md#stable-112)

- Show one centered title, scaling the existing font by 1.25 when space allows. Preserve the 272 × 296 picture area, border, zoom, footer, original images and menu fonts.
- Keep the selected gallery image for the first 500 ms when available. Switch to the configured Inspect view once ready. Game changes, back, launch and options cancel the timer. Existing prefetch and image loading policies stay in place.
- Add a Spanish adaptation for each of the 445 base entries and two file-specific editions. Show the selected language, bilingual genre, developer, ROM market and video, regional release date and file size with localized captions. Respect file overrides. Scroll long text with C up/down and show progress when needed.
- Package localized details in DragonFS. The FULL menu keeps IDs, titles and offsets in the search index and loads the active record in the existing 1 KiB buffer. Compared with v1.1.1, the linked static footprint falls by 12,224 bytes and the menu file grows by 96 KiB. PaPer-DJ tested this build with both the Jumper Pak and the Expansion Pak. The stable binary retains its internal identifier `v1.1.2-beta.1-FULL`.

## v1.1.1 — Classic, Atkinson and a faster gallery on 4 MB (2026-12-17)

**Stable · SummerCart64 FULL.** [Español / English](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.1) · [Guía](GUIA-1.1.1.md) · [Measurements](BUILD-VERSIONS.md#stable-111)

- Keep both bundled fonts and their styles resident. Switching updates the active font and invalidates text measurements without allocating a replacement font or dropping covers. Save a changed choice only after a successful switch. Fall back to Classic if the optional second face cannot be loaded at startup.
- Preserve the exact pixels and metrics of all 339 retained Classic characters. Replace both Pixel sizes with a 14 pt Atkinson Hyperlegible Bold adaptation with 59 supplemental Firple glyphs. Map existing Pixel selections to Atkinson. Preserve the default Classic setting and SD override priority. Provide the previous full Classic for Japanese filenames as a separate optional file.
- Reduce combined built-in font buffer requirements to 117,664 bytes, down 675,504 bytes from Classic alone in 1.1.0. Keep native selection and zoom images on both memory configurations.
- Raise gallery cache limits from 32 to 40 display copies on 4 MiB, and from 48 to 56 originals on 8 MiB. Fill the nearest pair of rows before the next, preferring the current direction. Check memory headroom, prioritize visible gaps and avoid recycling the selected tile during recovery. Maximum look-ahead is two rows in each direction on 4 MiB and three on 8 MiB.
- Retain all 2,759 artwork sprites byte for byte. The SC64 menu shrinks by 589,824 bytes. The two memory configurations keep their existing Inspect order. A brief 3D box can precede the front on 4 MiB.
- PaPer-DJ confirmed repeated font switching on hardware without the earlier blue screen and faster navigation on 4 MiB. The distributed binary is identical to `v1.1.1-beta.1-FULL`. Automated tests include 40,000 font switches, memory pressure, configuration compatibility and a pixel comparison against the previous Classic.

## v1.1.0 — SummerCart64 FULL, Spanish menus and a CRT-friendly gallery (2026-12-17)

**Stable.** PaPer-DJ tested the final menu on a Nintendo 64 with a SummerCart64, Jumper Pak and Expansion Pak. The distributed `sc64menu.n64` matches `v1.1.0-beta.4-FULL` byte for byte. [Release notes in Spanish and English](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.0) · [Guía de uso](GUIA-1.1.0.md) · [Memory and verification](BUILD-VERSIONS.md#stable-110)

### Changes from v1.0.0

- Show 3D boxes in the gallery, front covers in Inspect and 2D cartridges at launch by default. Allow four selection zoom levels. Keep the glow within the safe area of a 640 × 480 display. Give Inspect the full safe width, preserve D-pad navigation, expand artwork and description space, and hide the gallery behind the panel.
- Add an animated boot screen, bilingual first-use guide, saved English/Spanish switch, colored controller hints and intermediate Pixel sizing. The guide offers a manual import of Favorites or Favourites. Fresh installs use Classic, sound effects, a one-minute screensaver and Boot Splash. Respect compatible settings and keep credits under Extra.
- Add four Rumble Pak modes with distinct cues and an independent motor stop. Repair the duplicated F-Zero X Expansion Kit description. Keep the 445 built-in descriptions in English.
- Remove 401 box backs and retain all 2,759 other images at identical resolution and compression. The menu file shrank from 48,693,248 to 43,974,656 bytes. Index only 3D boxes and cartridges for the screensaver. Reuse 1.0's direction-aware prefetch, prioritize visible covers, share existing images with Inspect where possible and remember failed lookups while the panel stays open.
- Verify the executable, fonts, descriptions and screensaver catalog against the tested binary. Include complete sources, original media inputs, dependency revisions and checksums. The development notes below describe intermediate builds. The final settings and hardware result above supersede their earlier defaults and test status.

## v1.1.0-beta.4 — Animated startup, bilingual menus and a new Pixel size (2026-12-17)

Development build for SummerCart64 FULL.

- Keep the built-in N64ever-LNR logo on screen over the moving rows of boxes and cartridges until controller input. Wait for release so a held button cannot launch a game, open a menu or import a folder. Free the intro resources before loading the gallery. Preserve the Boot Splash switch, custom PNG path on 8 MiB systems and ROM boot priority.
- Show a short bilingual guide when Favorites is empty and there are no pinned libraries. Keep the thank-you to Bjerreman and the full credits under Extra. Offer START for an explicit folder import when available. Z always opens the browser on this page. Preserve read protection for unavailable favorites.
- Switch between English and Spanish with A on the empty Favorites page or Language / Idioma in Menu Settings. Save the choice in config.ini. Localize the menu, dialogs, file browser, hardware tools, errors and control hints. Retain the original 445 game descriptions in English.
- Default to English, Classic, sound effects on, Boot Splash on and a one-minute idle screensaver. Keep music off and Rumble Feedback on Normal. Load previously saved choices as before.
- Set Pixel text to 16 pt and the guide and short menus to 18 pt. Include Spanish glyphs. Decoded Pixel files now total 234,472 bytes, down 90,408 bytes from beta 3. Classic is unchanged. Code, data and BSS together grew by 31,456 bytes. These are build sizes, not measurements of peak RAM during play.
- Retain the same 43,974,656-byte menu size and all 2,759 encoded game images. Two clean builds were byte-identical. Host tests exercised 17 inputs on each of four virtual ports, held buttons, language persistence, 21 button guide layouts with each font, both welcome variants, all descriptions and 4/8 MiB cache models. The subsequent hardware check passed with both memory configurations.

## v1.1.0-beta.3 — Full-width Inspect, larger Pixel text and longer Rumble Pak cues (2026-12-17)

Development build for SummerCart64 FULL.

- Replace the gallery while Inspect is open. The 568 × 392 panel and its 4 px glow span the safe screen width. Leave 4 px before the button guide. Skip the hidden tab and tile passes while keeping the selection, scroll position and shortcuts.
- Increase artwork bounds from 200 × 220 to 272 × 296. Preserve the native artwork, aspect ratio and cache. Even the largest fully zoomed grid cell has less room in both dimensions. Increase the description area to 270 × 296 and the metadata strip to 71 px. All 445 built-in descriptions fit with both fonts, including the longest hyphenated word.
- Extend each motor pulse by one video field, about 16.7 ms at 60 Hz and 20 ms at 50 Hz. Read the actual video timing to handle PAL60. Preserve cue priorities, 60 ms pauses, the 150 ms cursor rate limit, the four modes and the stop on exit.
- Draw the B label in white on its green button. Preserve the other button colors. Keep at least 10 px between actions in the tested Pixel layouts and 29 px with Classic.
- Increase the bundled Pixel face from 12 to 20 pt for filenames, descriptions and dense lists. Use a second 24 pt face for the button guide and short ASCII menus. The small extra face contains only the 95 printable ASCII characters and the ellipsis. Keep Classic and the user font override unchanged.
- Fit 15 rows in the Pixel file browser and 19 in Classic. Adjust room for filenames, region markers and file sizes. Keep the last settings row selectable. Expand the height of history rows for Pixel and fit both lines of the text guide.
- Relative to beta 2, the menu file grows by 65,536 bytes. The two decoded Pixel font files total 324,880 bytes, up from 145,952 bytes. The original decoded Classic file is 791,224 bytes. These figures exclude runtime bookkeeping and cover caches.
- Rebuilt twice with identical output. All 2,759 game images, Classic, descriptions, screensaver catalog, audio and logos match beta 2 byte for byte. Test coverage includes both font layouts, all 445 descriptions, 95,256 grid draws, 4 and 8 MiB host models, 50/60 Hz motor timing and repeated settings changes. Feedback from console testing led to the Pixel adjustments in beta 4.

## v1.1.0-beta.2 — 3D shelves, front covers, 2D carts and Rumble Pak (2026-12-17)

Development build for SummerCart64 FULL.

- Default to 3D Box in the grid, Front in Inspect and Cart on the launch screen. Recognize the previous factory combination on read. Preserve other supported global choices and per-game overrides. Retire ID 1 without renumbering existing choices. Former per-game Back values inherit the global preference.
- Remove all 401 box backs from the FULL payload, art selectors, metadata display and SD export. Preserve the 2,759 remaining compiled images byte for byte. Every retired back had a matching regional front and 3D box. Keep alternatives for games without a given format.
- Use only the 722 boxes and 429 cartridges in the 3D screensaver index. Keep the two outside rows of boxes and the center row of cartridges. The index falls from 15,804 to 5,759 bytes, reducing the temporary allocation by 10,045 bytes.
- Keep Normal at 8 pixels of growth per edge. Raise Medium, Large and Extra Large to 20, 32 and 40. Fit the frame to the artwork and keep the glow inside the usable screen. Large is the default.
- Reuse the loaded grid art when possible. Cache failed Inspect lookups for the open panel, keep headroom for the menu on low-memory systems and release the detail image before loading launch art.
- Measure the footer text with the selected font. Reuse a single 288-byte circle texture for controller-colored button labels. The gap between Inspect and B in the favorites grid measures 29 pixels in Classic and 54 in Pixel.
- Add Rumble Feedback under Z → Extra → Menu Settings. Off, Subtle, Normal and Full change which actions vibrate. Normal is the default. Route cues to the active compatible controller, independent of sound. Limit movement cues to one per 150 ms, time pulses during long loads and stop the motor before handing control to the game.
- The SC64 menu shrinks from 48,693,248 to 43,909,120 bytes versus beta 1. The DragonFS table saves 6,416 bytes of RAM. The static image through the end of BSS grows by 4,656 bytes including alignment, leaving 1,760 bytes saved across those two items. Live free memory varies.
- Two clean builds matched byte for byte. The host tests cover simulated 4 and 8 MiB operation, missing resources, settings migration, zoom, labels, descriptions, marquee, credits, boot and rumble. The tester confirmed menu operation and Rumble Pak feedback with an Expansion Pak on hardware.

## v1.1.0-beta.1 — Selection Zoom and expanded game details (2026-12-17)

Private SummerCart64 FULL test build based on v1.0.0.

- Open Z → Grid settings → Selection Zoom and press A to cycle through Normal, Medium, Large and Extra Large. The selected frame grows by 8, 16, 24 or 32 pixels per edge. The default is Large. The menu saves grid_selection_zoom in the menu section of config.ini. Missing or invalid values select Large.
- Shift the selected frame inward at the viewport edges. Keep the existing animation, glow, aspect ratio, gallery row count and original texture cache. Regular and popup backgrounds use the same drawing path.
- Expand the A-button Inspect panel to 480 × 312 with a 200 × 220 artwork area, a 248 × 220 description and a 61-pixel metadata strip. Keep the per-game artwork overrides and the D-pad controls.
- Measure wrapped text with the loaded font, scroll by full lines with C up/down and show a margin scrollbar when needed. Use the existing temporary decode buffer during rendering. The focused image has its own separate buffer.
- Repair the duplicated, incomplete F-Zero X Expansion Kit description. All 445 built-in descriptions fit with either bundled font in the host layout checks.
- Verified 68,040 zoom draws, settings persistence, long text and all original artwork assets. The tester reported successful use on console. The published v1.0.0 release is unchanged.

## v1.0.0 — First stable SummerCart64 FULL release (2026-12-17)

The first stable release promotes the console-tested `v0.1.1-beta.4-r1-FULL` menu byte for byte. [Archived release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.0.0) · [Build and memory figures](BUILD-VERSIONS.md#stable-100)

- Add PaPer-DJ / LaNaveRETRO, the fork URL and its contribution to Extra → Menu Information. Preserve the upstream credits and cache the text layout only while this popup is open.
- Draw the approved white LNR glyphs below the original red “ever” when loading the shared 242 × 78 sprite. Show the same centered logo on boot when enabled on 4 or 8 MiB. Keep optional custom PNGs on 8 MiB. The native built-in logo allocation is 75,728 bytes instead of 614,608 for the old 8 MiB splash.
- Show 3D boxes, 3D cartridges and 3D boxes in that order. Partition the existing ROM index after applying the favorites filter. Never substitute flat art, back covers or logos. Keep all other gallery, Inspect and loader artwork options available.
- Use the two idle gallery buffers first, then up to 16 optional native buffers. Recycle only off-screen pictures, with a maximum of one decode per frame. Share images under pressure. No changes to the timer, input rules, gallery prefetch, save format or integrated images.
- Host regression tests cover 206,868 simulated marquee frames, repeated menu visits and 32 boot combinations. The SC64 ELF occupies 1,145,380 bytes of text, data and BSS, up 1,768 bytes from beta.3. The owner confirmed the tested build works on the console.

## v0.1.1-beta.3 — FULL gallery on 4 MiB and 8 MiB (2026-12-17)

This public beta promotes the exact SummerCart64 menu tested as `v0.1.1-beta.3-r7-FULL`. The internal label stays the same so the ROM can be verified byte for byte. [Archived beta.3 release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3) include installation and rollback.

The fixed memory footprint fell from 1,742,332 bytes in the public beta.2 build to 1,143,612 bytes in beta.3. That saves **598,720 bytes (584.7 KiB, 34.4%)** before dynamic allocations. [Build logs and memory breakdown](BUILD-VERSIONS.md#memory-comparison).

### Gallery and scrolling

- Calculate visible rows from the actual layout on both memory configurations. Earlier 4 MiB test builds could permanently lose a row after scrolling. Reclaim off-screen buffers first and leave a placeholder for an unavailable image without shrinking the grid.
- Prioritize focus, visible covers, the next row in the direction of travel and then the row on the opposite side. Re-evaluate the window on direction changes, wrapping and layout changes. Hold off speculative loads during rapid navigation, moves and transitions. Pause while the Z menu, confirmations, scans and other blocking views are active.
- Schedule work after presenting the frame. Header lookup, focus preparation and a new cover share the work budget. An uncached tile can no longer force a fresh decode during every draw of the grid or of a menu using it as a backdrop.
- **Jumper Pak, 4 MiB.** Use two 50 KiB decode areas to separate focused artwork from preparation of the next tile. Keep up to 32 display copies at their actual drawing size, omit redundant border pixels and reuse outgoing buffers. Retain the native source for selection, zoom and inspection. Prepare the original 170 × 136 grey cartridge once per layout and share it across waiting tiles. Retry a missing display copy only when an off-screen buffer is available.
- **Expansion Pak, 8 MiB.** Keep up to 48 native images. Allow the adjacent row to replace a more distant, lower-priority image when the cache is full. Preserve useful recently viewed covers for reverse scrolling. Check for 128 KiB of contiguous space before native loads and recheck after eviction.
- Cache limits are ceilings. A 5 × 3 view needs 25 positions to keep both extra rows ready. Custom SD images and fallback lookups can wait until the game becomes visible. A fast jump can show partially populated rows while the visible covers catch up.
- Keep the 640 × 480 display, original asset formats and compression. The public binary retains all 3,177 DragonFS files from r6 byte for byte, including 3,160 game artwork sprites, the cartridge photo, sounds and the screensaver index. The only new file is `descriptions.bin`.

### Startup, memory and saved lists

- Skip the splash and its wait on 4 MiB to avoid the reported allocation failure in the background loader. Preserve the setting, load at most one splash when enabled on 8 MiB and release it after use. Avoid restoring an old cached background during startup.
- Allocate paths only for populated entries and linked disks that actually exist. This addresses the second startup assertion in `path_resize`. Process INI lists incrementally and sort without duplicating an entire collection. Keep the existing file formats and limits of 2,048 favorites and 64 history entries.
- Block writes to a list after a failed read during that session. Write to a temporary file before swapping, retain a recovery copy during replacement and handle an interrupted swap. A missing migration marker alone no longer clears the lists.
- Shrink the 2,048 gallery records from 116 to 20 bytes each, saving 192 KiB in that array. Sorting favorites in place removes another 96 KiB array.
- Reclaim 120 KiB from the EverDrive X-Series buffer in the SC64 FULL build only. Share 32 KiB of scratch space between file copying and the gallery. The two live favorites and history arrays also use 16.5 KiB less heap space after shrinking their entries from 48 to 40 bytes.
- Optimize secondary views, archive code and PNG support for size. Store the 445 original long descriptions in an 80,998-byte indexed ROM file and fetch them on demand. Retain title, developer, date, region and custom metadata behavior. Static ELF text + data + BSS fell from 1,304,916 bytes in r6 to 1,143,612 in r7, a reduction of 161,304 bytes. This figure excludes dynamic allocations.

### Screensaver and controller input

- Count consecutive neutral samples on the plain gallery. Read held and newly pressed buttons, D-pad, filtered analog directions and navigation actions independently of auto-repeat across all four ports. A direction on the deadline wins. Handle counter rollover locally, accumulate time in 64 bits and restart after gaps longer than one second.
- With the saver enabled, hold only L + R on one controller for 1,500 ms. Other buttons, directions or another active controller cancel the shortcut. Ignore the remaining trigger release on that controller only. Any other input wakes the gallery. Suppress activation during dialogs, inspection, moving, sorting and scanning.
- Generate an exact ROM-only artwork index with 3,160 entries. Honor Favorites filtering with cached game codes. Cancel the pending gallery PNG decode on entry and avoid SD image, fallback and INI searches in the saver. A build without integrated images leaves the saver inactive.
- Account for retained Favorites when entering the saver. Its own shared budget is 24/48 tiles with up to two/three moving rows on 4/8 MiB respectively. This is separate from the visible gallery layout. Recycle textures only after graphics synchronization, clean up on exit and retain recent gallery art where possible. Limit new loads to one per frame and delay failed retries by 750 ms.

### Verification

On my Nintendo 64 with SummerCart64 and Jumper Pak, scrolling a row at a time kept the covers in view. Holding the D-pad down made covers pop in at different times, but they filled in quickly. With the Expansion Pak, the whole menu felt like a steady 60 FPS. I also checked the one-minute screensaver setting on that system. It kicked in after 60 seconds of inactivity. [Console observations and automated tests](BUILD-VERSIONS.md#beta3-validation).

## v0.1.1-beta.2 — 4 MiB cache experiment

- Raise the 4 MiB gallery cover-cache ceiling from 8 to 24. The 8 MiB Expansion Pak ceiling stays at 48.
- Use the original 128 KiB aligned contiguous-memory preflight on both 4 MiB and 8 MiB systems. This is a pre-load check, not a guaranteed post-load reserve. Actual integrated-sprite allocation is still checked. The initial beta.2 build used a stricter 256 KiB probe on 4 MiB; the revised beta.2 replaces that build under the same version/tag.
- Keep the strict-priority eviction rules, optional prefetch without eviction, Favorites cache retention and per-game INI cache from beta.1.
- No changes to the renderer, original 3,160 artwork images, compression, or non-gallery cover-loading probes.
- Provide complete Spanish and English installation instructions on the main README and in the release package.
- At the time of beta.2, 4 MiB hardware verification was pending. The 8 MiB behavior was unchanged.

## v0.1.1-beta.1 — First public beta (2026-12-09)

Promotes the hardware-tested alpha.3 application code to a public SummerCart64 FULL beta. No new runtime optimization or artwork change is included in this promotion; only release version metadata, documentation and distribution automation. The original source and notices remain available.

## v0.1.1-alpha.3 — Retained cache

- Raised the cache ceiling from 32 to 48 covers on 8 MiB systems, keeping the 8-cover ceiling on 4 MiB and the aligned-memory guard.
- Eviction prioritizes lower-importance entries, then distance from the viewport (including wrapping) and last-visible age.
- Optional adjacent-row prefetch uses spare capacity only; it cannot evict resident covers.
- Preserve completed Favorites covers and INI lookup results on the empty `+ Library` tab, cancel only a pending PNG decode when parking the cache.
- Save and restore Favorites selection and scroll when the collection identity matches, including return from real library tabs.
- Check cache identity using item paths/order, disk pairing, per-game region and relevant artwork settings; invalidate on changes. Real library slot caches remain isolated by flushing on owner changes.
- Synchronize queued RSP/RDP texture reads before flushing retained cache buffers.
- **Hardware result:** original Japanese N64 / SummerCart64 / 8 MiB Expansion Pak; fast artwork display and scrolling, covers mostly loaded when moving beyond about 3–4 cached pages, recently resident covers reused on backtracking and on the reported return from the other screen. Further regression tests remain pending.

[Alpha.3 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/df013f6f00b889c75f84b99160278418fc30ece4) · [Build #4](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48208314916)

## v0.1.1-alpha.2 — Cache stability

- Reduced initial 8 MiB artwork count ceiling from 80 to 32; retained the 4 MiB ceiling of 8.
- Replaced unrestricted outward preloading with selected/visible/adjacent-row scheduling. Removed unconditional low-memory eviction that could cause repeated eviction and reloading.
- Require strictly higher priority to replace a resident cover, so a stationary viewport converges instead of churning.
- Check aligned allocation capacity only when there is pending artwork work; keep the prior allocation safety fix.
- Cache per-game grid image-view overrides, including absent/default INIs, in RAM; invalidate on relevant explicit changes, list rebuilds or tab switches as appropriate.
- Wait for queued graphics reads before freeing a texture in the background scheduler.
- Persist newly discovered game codes once the current loading window settles, even when optional prefetch is blocked.
- **Hardware result:** the owner reported recovered navigation speed and SD activity settling after about four seconds. The individual optimization contributions were not isolated.

[Alpha.2 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/f37ae266a1b248ed24b073ec6cd4d9dc1152bd73) · [Build #3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48130254883)

## v0.1.1-alpha.1 — Memory fix

- Replaced fatal baked sprite loading with a checked file-based path: query actual decompression buffer requirement (including margin), allocate aligned RAM explicitly, load into that buffer and mark sprite ownership correctly.
- Distinguish missing artwork from allocation pressure; do not fall back to SD metadata PNG merely because an existing integrated sprite cannot be allocated.
- Use a 32-byte-aligned contiguous-memory probe.
- Enforce one synchronous selected cover load per background-loader invocation.
- Added versioned CI artifact names, VERSION.txt, source manifest and SHA-256 checksums.
- **Hardware result:** original out-of-memory blue screen no longer occurred in the reported test, but Favorites navigation remained slow (~15 FPS by eye) and SD activity remained persistent. This prompted the alpha.2 scheduler change.

[Alpha.1 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/198abdc089379c8107fbb88ec46e6c63b30984d3) · [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48124095041) · [Versioned build #2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48126564253)

## v0.1.0 — Reproducible baselines

- Pinned Kunstbanause's upstream revision `ca63e0d67dfe321c69fb3119792436aa60420eed` and libdragon `5cb976aab11eb30622c33b112c120a1107eedb5e`.
- Established automated Docker/GitHub Actions builds; LITE `BAKE_BOXART=0` first validated on real hardware.
- Added SC64 FULL `BAKE_BOXART=1` import of 3,160 PNGs from pinned jsteez47/N64Ever-v2 source, compiled to integrated sprites. Original FULL output validated at 48,660,480 bytes (46.41 MiB).
- Verified ROM header, image counts and source/binary integrity manifests.
- **Hardware result:** LITE was quick but had incomplete artwork with the owner's SD setup; FULL covered the collection much more fully but reproduced the `asset_load` allocation failure.

[Original LITE build](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48115093768) · [Original FULL build](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48119248882)

---

## N64ever — based on N64FlashcartMenu V0.3.2

This is the **N64ever** release of N64FlashcartMenu — a fork of upstream **V0.3.2** that
reworks the front-end, bringing:

- a **cover-art, Grid-based GUI** — a Favorites Grid as the home screen, not a file list
- **pinned library tabs** — pin any folder from the File Browser to give it its own tab on the
  grid (`L`/`R` to switch), alongside Favorites; read-only galleries with automatic filename
  captions to tell apart ROM hacks that share their base game's box art
- a breadth of **game-metadata support**, including a filename-keyed box-art fallback for
  homebrew/ROM hacks with no matching Game-Code art directory
- a **unified popup UI** — Inspect, a universal "More" menu, and full file management
  (Copy/Move/Rename/Create-folder via an on-screen keyboard), all over the grid
- **64DD disc linking**, an idle **cover-art screensaver**, **ROM boot** countdown, new font and much more

**Controls note:** the universal "More"/options menu is on `Z` everywhere (moved off `R` to make
room for `L`/`R` grid-tab switching); `L` alone is the remaining `L`/`Z` context actions
(combined-boot, save-changes, etc.).

[README.md](README.md) · [FULL build instructions](ARTWORK.md#reproduce-the-full-build)

### Based on N64FlashcartMenu V0.3.2
- Upstream **V0.3.2** release notes: <https://github.com/Polprzewodnikowy/N64FlashcartMenu/releases/tag/V0.3.2>
- Upstream project & full upstream changelog: <https://github.com/Polprzewodnikowy/N64FlashcartMenu>

Licensed under the GNU AGPL-3.0 — see [LICENSE.md](LICENSE.md) and [NOTICE](NOTICE).
