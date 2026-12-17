# N64ever-LNR v0.1.1-beta.3 · SummerCart64 FULL

**Tercera beta pública · 17 de diciembre de 2026 · Jumper Pak y Expansion Pak**

[Descargar el menú FULL para SC64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip) · [Código fuente completo](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/SHA256SUMS.txt)

## Español

**Ya puedes disfrutar de la galería FULL con los 4 MiB de serie de Nintendo 64.** En nuestra prueba con SummerCart64 y Jumper Pak, al desplazarnos despacio veíamos todas las carátulas. Al mantener pulsada la cruceta para recorrer varias filas, las imágenes aparecían en distinto orden y se completaban muy rápido. La prueba describe la experiencia en la consola, sin mediciones de FPS.

### Qué cambia desde la beta.2

- **Arranque en 4 MiB.** Se evitan los dos bloqueos detectados al cargar la presentación y preparar las rutas de favoritos e historial. Con Jumper Pak se omite la presentación y su espera. El menú recuerda tu elección para cuando vuelvas a usar Expansion Pak.
- **Las filas se mantienen.** Si con tu vista caben tres filas, la falta de RAM ya no reduce la galería a dos al bajar y volver a subir. El tamaño de las casillas, los títulos y la orientación de las portadas siguen influyendo en la distribución.
- **Precarga en los dos sentidos.** Primero se atienden la selección y las casillas visibles. Cuando hay tiempo y memoria, el menú prepara una fila por arriba y otra por abajo, dando preferencia al sentido de la marcha. Si saltas varias páginas, se centra en el destino. También tiene en cuenta el paso del final al principio.
- **Con Jumper Pak**, el menú reutiliza hasta 32 copias de las casillas al tamaño al que se dibujan. La selección y la ampliación usan la imagen original. El cartucho gris vuelve a ocupar el hueco mientras llega cada carátula. El menú deja de descomprimir la misma imagen en cada fotograma y pausa las cargas de la cuadrícula al abrir Z.
- **Con Expansion Pak**, la caché conserva hasta 48 imágenes. Al llenarse puede sustituir las más alejadas para seguir anticipando las filas siguientes, sin sacrificar la página visible. Ambos límites dependen de la memoria disponible.
- **Misma calidad gráfica.** Se mantienen los 640 × 480 y los 3.160 recursos gráficos integrados, entre ellos 765 portadas frontales. Se conservan sus píxeles y su compresión. Las imágenes personalizadas de la microSD se atienden al entrar en pantalla si hay memoria suficiente.
- **Favoritos, historial y fichas.** Las listas se procesan por bloques y el guardado protege la copia anterior durante la sustitución. Se mantienen los límites de 2.048 favoritos y 64 entradas de historial. Las 445 descripciones se leen desde el propio menú al abrir una ficha con A. Se conserva la prioridad de las fichas personalizadas.
- **Salvapantallas.** La cruceta mantenida, los botones y el stick de todos los mandos conectados reinician la cuenta. Con el ajuste de un minuto se esperan 60 segundos seguidos de inactividad en la galería. Para activarlo a mano, habilítalo y mantén solo **L + R durante 1,5 segundos** en el mismo mando. Para salir, suéltalos y pulsa un botón. El salvapantallas utiliza el catálogo integrado, sin buscar imágenes en la microSD.

### Cómo actualizar

1. Descarga el archivo **N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip**. Si ya usas la r7, tienes exactamente el mismo `sc64menu.n64`. El identificador interno sigue siendo `v0.1.1-beta.3-r7-FULL`.
2. Apaga la consola y haz una copia de seguridad de `sc64menu.n64`, la carpeta `menu/` y las partidas guardadas.
3. Extrae el ZIP y sustituye **solo** `sc64menu.n64` en la raíz de la microSD. Conserva los demás archivos. Expulsa la tarjeta de forma segura, insértala en el SummerCart64 y enciende la consola.
4. Si necesitas volver atrás, restaura tu copia o descarga la [beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2).

Esta edición FULL es para SummerCart64. Evita usarla en EverDrive-64 X-Series. Incluye las imágenes de la galería y se distribuye sin juegos comerciales.

## English

**The FULL gallery now runs on a stock 4 MiB Nintendo 64 with a Jumper Pak.** In our SummerCart64 hardware test, all covers stayed visible when scrolling slowly. Fast scrolling filled the new rows quickly in varying order. These are hands-on observations. Frame rates were not measured.

### Changes since beta.2

- **4 MiB startup and navigation.** Skip the splash and its delay on Jumper Pak, retaining the preference for Expansion Pak. Allocate paths only for real entries. These changes address the two reported boot failures. Memory pressure no longer removes a row from the grid. Tile size, captions and artwork orientation still determine the layout.
- **Two-way prefetch.** Prioritize the selected game, visible tiles, then one row ahead and one behind when time and RAM allow. Changing direction, jumping pages and wrapping around the list update these priorities. The Z menu pauses gallery loads.
- **Jumper Pak.** Reuse up to 32 screen-sized tile copies and keep the original image for focus and zoom. Share a single empty-cartridge placeholder and avoid decompressing a missing tile on every redraw.
- **Expansion Pak.** Keep up to 48 native images, replacing distant entries as needed so prefetch continues even when the cache fills. Both limits depend on available memory.
- **Artwork.** Keep the original 640 × 480 display and all 3,160 integrated game artwork assets, including 765 front covers, at their original quality and compression. Custom SD images are handled on demand for visible tiles when memory permits.
- **Lists and game details.** Stream favorites and history, stage writes and protect the old file during replacement. Limits remain 2,048 favorites and 64 history entries. Load 445 built-in descriptions from ROM on demand and preserve custom metadata priority.
- **Screensaver.** Held buttons, D-pad and analog movement on all controllers reset inactivity. The one-minute setting waits for 60 uninterrupted idle seconds on the plain grid. With the saver enabled, hold only **L + R for 1.5 seconds** on one controller. Release the triggers and press a button to return. The saver reads artwork from the built-in catalog.

### Install or roll back

1. Download **N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip**. The internal build remains `v0.1.1-beta.3-r7-FULL`. If you already run r7, the menu file is identical.
2. Power off. Back up `sc64menu.n64`, the `menu/` folder and your saves.
3. Extract the ZIP and replace only `sc64menu.n64` in the microSD root. Safely eject, insert the card into SummerCart64 and power on. No additional artwork pack is required.
4. Restore your backup or use [beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2) to roll back. This FULL menu targets SummerCart64 only. Do not use it with EverDrive-64 X-Series.

## Verificación / Verification

`sc64menu.n64` · 48,693,248 bytes · SHA-256

```text
b137beba7f43fdad46a2f2e44155cad9f1068f24356563f03123551648a977b6
```

[Historial técnico / Changelog](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v0.1.1-beta.3/CHANGELOG.md) · [Pruebas / Test coverage](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v0.1.1-beta.3/BUILD-VERSIONS.md) · [Créditos y licencias / Credits and licenses](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v0.1.1-beta.3/ARTWORK.md)

N64ever-LNR by PaPer-DJ / LaNaveRETRO, based on Kunstbanause’s N64ever fork, N64ever and N64FlashcartMenu. Software under GNU AGPL-3.0. Third-party artwork and trademarks remain the property of their respective owners. No commercial games are included.
