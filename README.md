# N64ever-LNR — LaNaveRETRO

**v0.1.1-beta.3 · SummerCart64 FULL · Jumper Pak 4 MiB / Expansion Pak 8 MiB**

**[Descargar / Download FULL SC64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip)** · [Notas / Release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3) · [Cambios / Changelog](CHANGELOG.md) · [Código completo / Full source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-source.tar.gz)

<img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v0.1.1-beta.3/screenshots/1.png" alt="Gallery" width="320"> <img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v0.1.1-beta.3/screenshots/2.png" alt="Gallery" width="320"> <img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v0.1.1-beta.3/screenshots/3.png" alt="Gallery" width="320">

## Galería FULL con la memoria de serie

En nuestra Nintendo 64 con **Jumper Pak y SummerCart64**, al bajar despacio se ven todas las carátulas. Al recorrer varias filas de golpe, las imágenes se completan rápidamente y pueden aparecer en distinto orden. La beta.3 incluye el mismo archivo de menú que probamos como **r7**.

| | Jumper Pak · 4 MiB | Expansion Pak · 8 MiB |
|---|---|---|
| Arranque | Directo al menú, sin presentación | Respeta la presentación configurada |
| Galería | Hasta 32 copias de casillas a su tamaño en pantalla y selección a resolución original | Hasta 48 imágenes originales, con sustitución de las más lejanas |
| Filas | Las determina la vista elegida | El mismo cálculo de distribución |
| Precarga | Una fila por arriba y otra por abajo si hay espacio | La misma prioridad, con más margen para conservar lo ya visto |

El menú dibuja primero la selección y la página visible. En cuanto hay tiempo, prepara la siguiente fila en el sentido de la marcha y después la del lado opuesto. En una vista de 5 × 3, eso supone 15 casillas visibles y hasta 10 preparadas. Si falta memoria, se reduce la precarga y se mantiene la distribución. El cartucho gris cubre los huecos mientras llegan las imágenes.

- Se mantienen los **640 × 480**, los **3.160 recursos gráficos** y su compresión original. Hay 765 portadas frontales, además de reversos, cajas, cartuchos y logotipos.
- La carga de favoritos e historial consume menos memoria. Las 445 descripciones se leen al abrir las fichas. Se conservan las preferencias y los archivos de usuario.
- El salvapantallas respeta la actividad de la cruceta, los botones mantenidos y el stick. Con el ajuste de un minuto espera 60 segundos seguidos de inactividad. Con el salvapantallas habilitado, mantén solo **L + R durante 1,5 segundos** para activarlo manualmente.

[Instalación](#instalación-en-summercart64-castellano) · [Pruebas con ambos tipos de memoria](BUILD-VERSIONS.md#beta3-validation) · [Créditos](ARTWORK.md)

## FULL gallery with stock Nintendo 64 memory

On a real Nintendo 64 with **Jumper Pak and SummerCart64**, slow scrolling kept covers visible. At speed, images filled in quickly in varying order. This public beta carries the exact **r7** menu. Its internal ID remains `v0.1.1-beta.3-r7-FULL`.

- Both RAM configurations follow the same grid layout. The selected game and visible covers have priority, followed by one row in the direction of travel and one behind when space and time permit. Missing tiles show the shared cartridge placeholder.
- **4 MiB** systems skip the splash and reuse up to 32 display copies with native focus and zoom. **8 MiB** systems retain up to 48 native images and recycle distant entries to keep prefetching. Actual capacity depends on the layout and available memory.
- Keep the original 640 × 480 output, 3,160 integrated artwork assets and original compression. Stream favorites and history and fetch all 445 built-in descriptions on demand.
- Held D-pad directions, buttons and filtered stick movement reset the idle timer. With the screensaver enabled, hold only **L + R for 1.5 seconds** on one controller for manual activation.

[Installation](#installation-english) · [Hardware and host tests](BUILD-VERSIONS.md#beta3-validation) · [Artwork and credits](ARTWORK.md)

## Instalación en SummerCart64 (castellano)

1. Descarga [N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip). Si ya tienes la r7, no necesitas sustituir el menú.
2. Apaga la consola, extrae la tarjeta microSD de SummerCart64 y conéctala al ordenador.
3. Haz una copia de seguridad del archivo `sc64menu.n64` que ya tienes, de la carpeta `menu/` y de tus partidas guardadas.
4. Descomprime el ZIP descargado. Copia únicamente el archivo `sc64menu.n64` a la raíz de la tarjeta microSD y sustituye el archivo anterior. No borres tus ROMs, configuraciones, favoritos ni partidas guardadas.
5. Expulsa la tarjeta de forma segura, vuelve a insertarla en SummerCart64 y enciende la Nintendo 64.
6. Si necesitas volver a la versión anterior, restaura la copia de `sc64menu.n64` o descarga la [beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2).

**No necesitas instalar herramientas de compilación ni descargar un paquete adicional de carátulas para las 3.160 imágenes incluidas.**

Esta edición FULL es exclusiva de SummerCart64. Evita usarla con un EverDrive-64 X-Series por el tamaño del menú.

## Installation (English)

1. Download [N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip). If you already run r7, your menu is identical.
2. Power off the console, remove the SummerCart64 microSD card and connect it to your computer.
3. Back up the existing `sc64menu.n64`, `menu/` directory and save files.
4. Extract the ZIP and copy only `sc64menu.n64` to the root of the microSD card, replacing the previous menu. Keep your ROMs, settings, favorites and saves.
5. Safely eject the card, reinsert it into SummerCart64 and power on.
6. To roll back, restore your backup or download [beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2).

No build tools or extra artwork downloads are required. This FULL menu is for SummerCart64 only. Its size makes it unsuitable for EverDrive-64 X-Series.


## ¿Por qué este fork?

Me encanta la propuesta visual de N64ever. Me permite navegar por nuestra colección de juegos de Nintendo 64 mediante sus carátulas, como si estuviéramos ante una estantería virtual. Sin embargo, después de probar diferentes versiones y forks en mi Nintendo 64 original con SummerCart64 (SC64) y Expansion Pak de 8 MiB, ninguna terminaba de ofrecerme la fluidez, estabilidad y comodidad que buscaba con mi colección de juegos.

Así nació **N64ever-LNR (LaNaveRETRO)**. No pretende reinventar N64ever ni sustituir el excelente trabajo de sus autores, sino resolver los problemas de rendimiento que encontré en mis pruebas y compartir las mejoras con la comunidad.

### Problemas detectados y soluciones aportadas por LNR

| Problema detectado | Qué hemos solucionado |
|---|---|
| **Carátulas ausentes en las versiones LITE.** La primera compilación sin imágenes integradas era rápida, pero muchas carátulas no aparecían con mi configuración de la microSD. | Recuperamos una compilación FULL específica para SummerCart64, con **3.160 imágenes integradas** en el menú, sin necesidad de instalar un paquete adicional para las imágenes incluidas. |
| **Pantallazos azules por falta de memoria.** La primera FULL podía bloquearse con una aserción `Out of memory` al cargar los sprites, incluso con Expansion Pak. | Reescribimos la carga de sprites integrados para calcular el tamaño real del búfer de descompresión, reservar memoria alineada y gestionar los fallos de reserva sin recorrer la ruta de aserción fatal anterior. Limitamos también las cargas síncronas a una por paso del cargador. |
| **Navegación muy lenta y actividad constante de la microSD.** En la alpha.1, aunque ya no se reproducía el pantallazo azul, la galería se movía a unos 15 FPS percibidos y el LED seguía parpadeando incluso tras dos minutos sin navegar y con la música desactivada. | Sustituimos el algoritmo de precarga y expulsión que podía entrar en un ciclo de liberar y volver a cargar las mismas imágenes (*cache thrashing*). Priorizamos la selección y la pantalla visible, limitamos la precarga a las filas adyacentes y solo permitimos expulsiones que mejoren estrictamente la prioridad de las imágenes residentes. |
| **Consultas innecesarias a la microSD.** El menú buscaba el INI de presentación de cada juego cada vez que cargaba su carátula, incluso cuando el archivo no existía y con los archivos personalizados desactivados. | Almacenamos en RAM tanto las preferencias gráficas encontradas como el resultado de los INI inexistentes. Así evitamos repetir esas búsquedas al recargar carátulas, sin eliminar la lectura de la configuración necesaria para ejecutar cada juego. |
| **Recargas al retroceder por la galería.** | El menú da prioridad a las carátulas visibles y conserva las que tiene más cerca. En la beta.3, al llenarse la caché puede reutilizar las posiciones más alejadas para seguir preparando las próximas filas. |
| **Pérdida de la caché y de la posición al cambiar de pestaña.** Al pasar a `+ Library` y regresar a Favorites, se eliminaban todas las carátulas, se repetían consultas y se reiniciaba el cursor. | Conservamos las carátulas ya cargadas y los resultados de las consultas INI al visitar la pestaña vacía `+ Library`, restaurando el cursor y la posición anterior si la colección y sus ajustes no han cambiado. Las bibliotecas reales con contenido distinto mantienen su propia gestión de caché mediante invalidación, evitando mostrar imágenes equivocadas. |

Además, sincronizamos las expulsiones de texturas del cargador con el RSP/RDP antes de liberar la memoria utilizada por el procesador gráfico. Mantenemos la protección frente a la presión de memoria y solo invalidamos las preferencias almacenadas cuando corresponde.

### Así evolucionó la galería con Expansion Pak

- **Alpha.1** · el pantallazo azul dejó de reproducirse, aunque persistían las ralentizaciones y los accesos constantes a la microSD.
- **Alpha.2** · recuperamos una navegación rápida. El LED de actividad de la microSD pasó de parpadear continuamente a apagarse tras aproximadamente **4 segundos** en reposo.
- **Alpha.3 (base de la primera beta pública)** · las carátulas aparecen muy rápidamente. Al avanzar unas **3 o 4 páginas** de mi galería comienzan nuevas cargas, pero al retroceder se reutilizan las imágenes que siguen en RAM. También comprobé que, al cambiar de pantalla y volver a Favorites, las carátulas ya cargadas se conservaban.

**Todo ello sin reducir la resolución de pantalla de 640 × 480, sin rebajar la calidad de las imágenes y manteniendo las 3.160 imágenes integradas y su compresión original.** No hemos eliminado la funcionalidad de configuración personalizada de los juegos.

Estos resultados corresponden a mis pruebas con hardware original japonés, SummerCart64 y Expansion Pak. Son observaciones de uso real sin mediciones instrumentadas de FPS. Las cifras de páginas y tiempo de carga dependen de la colección, el estilo de carátula, la microSD y la RAM disponible. La beta sigue abierta a pruebas y aportaciones de la comunidad.

Para conocer cada cambio técnico desde la primera alpha, consulta el [historial de cambios completo](CHANGELOG.md) y el [registro de compilaciones y pruebas](BUILD-VERSIONS.md).

## Why this fork?

I love N64ever's visual cover-art gallery. After trying multiple versions and forks on my original Japanese Nintendo 64 with SummerCart64 and an 8 MiB Expansion Pak, I still wanted a smoother, more stable experience with a large collection and integrated artwork. N64ever-LNR (LaNaveRETRO) preserves the original project's strengths and shares the improvements with the community.

### Problems found and fixes introduced by LNR

| Observed problem | LNR solution |
|---|---|
| Missing covers in my LITE setup | SummerCart64-specific FULL build with 3,160 integrated artwork images. |
| Out-of-memory assertion when loading baked sprites | Checked decompression-buffer sizing, aligned allocation, recoverable allocation failure, and one synchronous cover load per scheduler step. |
| Very slow Favorites navigation and persistent SD activity, even while idle | Replaced the eviction/reload loop with viewport-first scheduling, bounded prefetch and strictly higher-priority replacement. |
| Repeated SD INI probes, even for nonexistent files | In-RAM positive and negative presentation lookup cache. Launch settings are still loaded when needed. |
| Reloading covers when scrolling back | Retain useful nearby covers, prioritize the visible page and recycle distant, lower-priority slots as the window moves. |
| Complete cache loss and cursor reset when switching to empty + Library | Retain completed Favorites artwork and cached INI results, restore selection and scroll when collection identity matches, and invalidate correctly when data/settings change. Real pinned libraries still use isolated-by-flush caches. |

**Early Expansion Pak tests.** alpha.1 stopped reproducing the memory assertion. Alpha.2 restored responsive navigation and the SD activity LED settled after about four seconds in the owner's test. Alpha.3 reused cached covers on backtracking and returning from the other screen, with new loading mostly needed beyond roughly three to four cached pages in that setup. Performance was observed on the owner’s setup without an FPS counter.

All 3,160 artwork images, the original 640 × 480 display resolution and artwork quality/compression are preserved. For the complete development history, see [CHANGELOG.md](CHANGELOG.md) and [BUILD-VERSIONS.md](BUILD-VERSIONS.md).

## Development and source

- [Release notes (ES/EN)](RELEASE-NOTES.md)
- [Complete LNR alpha-to-beta changelog](CHANGELOG.md)
- [Build history and hardware evidence](BUILD-VERSIONS.md)
- [Original N64ever documentation](README-N64ever.md) and [N64FlashcartMenu documentation](README-upstream.md)
- [Artwork provenance and third-party credits](ARTWORK.md)
- [Automated builds](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions) and [issue tracker](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues)

[Complete corresponding source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-source.tar.gz) includes the pinned submodules and artwork. The generic GitHub source snapshots omit those external inputs. See [ARTWORK.md](ARTWORK.md) for the standard build and the exact binary verification procedure. [Previous beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2) remains available.

## Credits

Original [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by NetworkFusion, Polprzewodnikowy and contributors (V0.3.2). N64ever by Bjerreman and contributors. Base fork [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork). Artwork input [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2). LNR optimization and hardware testing by PaPer-DJ / LaNaveRETRO (2026). Thanks to the libdragon community and all contributors.

Software is licensed under GNU AGPL-3.0 ([LICENSE.md](LICENSE.md), [NOTICE](NOTICE)). Artwork and other third-party materials retain their respective rights and licenses. See [ARTWORK.md](ARTWORK.md) and the original documentation. No commercial game ROMs are distributed. This beta is provided without warranty.
