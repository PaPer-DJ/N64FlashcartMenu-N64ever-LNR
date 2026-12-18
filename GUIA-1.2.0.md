# N64ever-LNR v1.2.0 · SummerCart64 FULL

[English](#english) · [Descargas / Downloads](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.2.0) · [Conversor / Converter](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-Conversor-Windows-x64.zip)

## Español

### Instalación y vuelta atrás

1. Apaga la consola. Guarda en el PC una copia de `sc64menu.n64`, la carpeta `menu` completa y cualquier partida ubicada fuera de ella.
2. Descomprime el ZIP FULL en el PC. Copia únicamente **`sc64menu.n64` en la raíz** de la microSD. Conserva los archivos que ya tenías. El conversor, sus fuentes y las guías se quedan en el PC.
3. Expulsa la tarjeta de forma segura. Enciende la N64 y pulsa un botón para salir de la presentación. En **Sistema y créditos → Información y créditos** verás `v1.2.0-beta.4-FULL`. Esa es la compilación validada de la estable.
4. Si necesitas volver, apaga la consola y recupera el menú guardado o la [v1.1.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.2). Para recuperar tus preferencias anteriores, restaura también `menu/config.ini` desde la copia. Mantén las partidas y listas que hayas actualizado desde entonces.

### Mandos y panel Z

| Dónde | Cómo se usa |
| --- | --- |
| Bienvenida sin juegos | A alterna el idioma. Z abre el explorador. |
| Explorador | A entra en carpetas o ejecuta juegos. Mantén B sobre un juego para añadirlo a Favoritos. START vuelve a la galería. |
| Galería | Cruceta para moverte. A abre la ficha. START lanza el juego. Z abre el panel. L y R cambian de pestaña donde se indica. |
| Ficha | Cambia de juego con la cruceta, desplaza la sinopsis con C arriba/abajo, juega con A o vuelve con B. |
| Panel Z | L/R o izquierda/derecha cambian de pestaña. A entra o cambia. B vuelve. Z cierra. Dentro de los ajustes puedes cambiar valores con izquierda y derecha. |
| Salvapantallas | Mantén L + R durante 1,5 s si está habilitado. Una entrada lo cierra. |

Con juegos en la galería, **Z → L** lleva a Ajustes. Si la galería está vacía, pulsa Z para abrir el explorador y otra vez Z para ver el panel. La primera pestaña depende de la selección. En **Colección** se agrupan Favoritos, Biblioteca, Historial, explorador, orden y revisión de biblioteca.

| Ajustes | Qué puedes cambiar |
| --- | --- |
| Idioma y texto | Castellano o inglés, Classic o Atkinson. En inglés entra en Language and text → Idioma / Language. |
| Galería y carátulas | Vista de galería, ficha y lanzamiento, zoom de selección y diseño. |
| Sonido y vibración | Música, reproducción, pista, volumen, efectos y Rumble Pak. |
| Inicio y salvapantallas | Presentación, personalización, espera y filtro de favoritos. |
| Archivos y partidas | Carpetas, elementos ocultos, recursos propios, partidas y trucos. |
| Sistema y créditos | Datos de la consola y accesorios, estadísticas del audio, PAL60, créditos y mantenimiento. |

### Cómo activar la música

Abre **Sonido y vibración → Música**. Con una instalación nueva la música está apagada y el volumen inicial es del 30 %. Se respeta la selección guardada al actualizar. Desde Apagada usa A o derecha. Con izquierda retrocedes.

| A | Fuente | Reproducción |
| --- | --- | --- |
| 1 | Andén de neón | Retrowave integrado, bucle de 96 s |
| 2 | Órbita 64 | Ambiente integrado, bucle de unos 30 s |
| 3 | Música de la SD | En orden, Aleatorio o Repetir una |
| 4 | Apagada | Los efectos y la vibración siguen sus propios ajustes |

![Música en el menú, vista previa en PC](screenshots/v1.2.0/music-es.png)

Cada tema integrado se repite hasta cambiar la selección. El volumen se ajusta entre el 10 y el 100 %. Para escuchar un archivo concreto, elige **Música de la SD → Reproducción → Repetir una → Pista**. Sal con B o Z para guardar.

### LNR Music para Windows x64

1. Extrae **Conversor-Windows** en una ubicación con permiso de escritura. Ejecuta `LNR-Music.exe`. Se mantiene el título «1.2.0 beta 3» de la herramienta probada.
2. Si quieres, cambia el destino. Por defecto es `music` junto al programa. Arrastra MP3, WAV o carpetas completas. Utiliza el original de mayor calidad. El programa recorre las subcarpetas, conserva los originales y numera los nombres repetidos.
3. Revisa los resultados y pulsa **Abrir destino**. Copia los archivos `.wav64` sueltos a **`/menu/n64ever/music/`**. Evita anidar carpetas o empezar los nombres con punto o espacio.
4. El perfil compatible es WV64 v6 VADPCM estéreo a 22.050 Hz sin Huffman. Tres minutos ocupan unos 4,47 MB. Renombrar un WAV normal no lo convierte. [Conversión por lotes y opciones](tools/lnr-music/LEEME.txt).

Para MP3 directo recomendamos **96 kbps CBR, 22.050 Hz y estéreo**. Puedes usar MP3 de más calidad como entrada del conversor. En la consola, los MP3 más exigentes pueden retrasar la carga de carátulas.

En orden se empieza por el primer MP3 por nombre de `music` si lo hay. A partir de ahí la lista mixta avanza por nombre y vuelve al principio. Se mantiene la carpeta antigua `/menu/n64ever/bgm/`. Si el nombre y la extensión coinciden tiene prioridad `music`. La demo WAV64 de la beta anterior es opcional. Si sigue en la tarjeta se incluirá en la lista externa.

**Si suena Órbita en lugar de tu pista**, consulta el nombre real en la cabecera y el aviso. El menú intenta recuperar el tema integrado cuando falla un archivo o falta memoria. Comprueba el directorio, prueba a convertir el original y revisa **Sistema y créditos → Consola y accesorios → RAM de audio** antes de cambiar de canción. A reinicia la muestra. El intervalo máximo y las cargas aplazadas sirven para diagnosticar el comportamiento, no para contar cortes audibles.

### Galería, bibliotecas y región japonesa

En **Galería y carátulas** compara la caja 3D, la portada y el cartucho de lanzamiento. Ajusta cada vista por separado. Desde las acciones de un juego puedes elegir carátulas para ese título o recuperar los ajustes generales.

![Diseño de galería con Japón, vista previa en PC](screenshots/v1.2.0/japan-es.png)

En **Diseño de galería** elige Pequeño + Cuadrado para ver cinco columnas y tres filas cuando haya al menos 15 juegos. También caben tres filas de cajas verticales japonesas en Pequeño. La preferencia regional se aplica cuando hay arte compatible y puede usarse una alternativa disponible. El tamaño Grande conserva su distribución. La opción de títulos se comparte entre Favoritos y las bibliotecas.

La primera entrada explora la carpeta por tandas. Al volver se reutiliza el catálogo de la sesión, aunque las imágenes pueden cargarse otra vez. Si cambias el contenido, usa **Colección → Revisar biblioteca**. Se admiten hasta ocho bibliotecas de 1.024 juegos, 2.048 favoritos y 64 entradas de historial.

Para caracteres japoneses en los nombres puedes copiar `Opcional/Classic-JP.font64` como `/menu/custom.font64` tras guardar la fuente que hubiera. Esta fuente tiene prioridad y ocupa más RAM. Se recomienda Expansion Pak. Para volver a las internas retira el archivo personalizado con la consola apagada.

## English

### Install and navigate

Power off. Back up the current menu, the entire `menu` folder and any separate saves. Extract the FULL ZIP on your PC. Replace only `sc64menu.n64` at the card root. To roll back, restore the previous menu with the power off. Preserve recent saves and favorites. Restore the old config separately if needed.

Press a button to leave the splash. At the empty welcome screen, A switches languages. Z opens the browser. Enter a folder with A, hold B on a game to add it to Favorites, then press START to return. Use the D-pad to browse, A for details and START to launch. On a game card, use C up/down to scroll, A to play and B to return.

Z opens contextual actions, Collection and Settings. L/R change tabs. From a populated gallery press Z then L for Settings. Select Language and text for Classic or Atkinson. Hold L + R for 1.5 s to start the enabled screensaver. Visit System and credits to check the build and audio statistics.

### Music and conversion

From **Sound and rumble → Music**, A or Right cycles from Off to Andén de neón, Órbita 64, SD music and Off. Left goes back. Each built-in track loops independently. Music defaults to Off at 30% volume. B or Z saves the selection. Effects and rumble are independent.

Extract the bundled or standalone Windows x64 converter. Drop original MP3 or WAV files or folders onto `LNR-Music.exe`. Use Cambiar destino to change the output directory and Abrir destino to open it. Copy the resulting WAV64 files directly to **`/menu/n64ever/music/`**. Keep the originals. The target profile is stereo VADPCM WV64 v6, 22,050 Hz without Huffman. For direct MP3 use 96 kbps CBR, 22,050 Hz stereo. Higher-rate MP3 playback can slow artwork loading.

Ordered playback starts with the first MP3 by name in music if available, then follows the mixed list. The legacy bgm folder remains supported. The music folder wins exact filename conflicts. Select Shuffle or Repeat one → Track for other playback modes. If a file fails, check the header for fallback to Órbita 64.

### Gallery and libraries

Under **Gallery and artwork → Gallery layout**, use Small + Square for 5 × 3. Small portrait boxes also fit three rows with Japan selected. Toggle titles for all tabs. Large keeps its previous geometry. The first visit scans a folder in batches. The session reuses the catalog on return and may reload artwork. Use Collection → Rescan library after changing files. To display Japanese filenames, back up any existing custom font and install `Opcional/Classic-JP.font64` as `/menu/custom.font64`. Expansion Pak is recommended for the full font.

![Gallery layout, PC preview](screenshots/v1.2.0/japan-en.png)

### Verified files

The stable release preserves both tested binaries, including the original build labels. Screenshots above are PC previews with approximate font rendering.

| Archivo / File | Identificador visible / Displayed build | SHA-256 |
| --- | --- | --- |
| `sc64menu.n64` | `v1.2.0-beta.4-FULL` | `193bffc66eaf8fec26cb64d7a9e3a256f7cbbe088fb07304e7feddbfd4e421ce` |
| `LNR-Music.exe` | `1.2.0 beta 3` | `b27fc57f0bae78a0e435bb983767c50f21af7d48897acc038cbef55e47fbbe0f` |
