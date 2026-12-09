# N64ever-LNR — LaNaveRETRO

**v0.1.1-beta.1 · First public beta / Primera beta pública · SummerCart64 FULL**

[Download / Descargar — GitHub Releases](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases) · [Changelog](CHANGELOG.md) · [Build history](BUILD-VERSIONS.md) · [Artwork & credits](ARTWORK.md)

<img src="screenshots/1.png" alt="Gallery" width="320"> <img src="screenshots/2.png" alt="Gallery" width="320"> <img src="screenshots/3.png" alt="Gallery" width="320">

## ¿Por qué este fork?

Me encanta la propuesta visual de N64ever: poder navegar por nuestra colección de juegos de Nintendo 64 mediante sus carátulas, como si estuviéramos ante una estantería virtual. Sin embargo, después de probar diferentes versiones y forks en mi Nintendo 64 original con SummerCart64 (SC64) y Expansion Pak de 8 MiB, ninguna terminaba de ofrecerme la fluidez, estabilidad y comodidad que buscaba con mi colección de juegos.

Así nació **N64ever-LNR (LaNaveRETRO)**. No pretende reinventar N64ever ni sustituir el excelente trabajo de sus autores, sino resolver los problemas de rendimiento que encontré en mis pruebas y compartir las mejoras con la comunidad.

### Problemas detectados y soluciones aportadas por LNR

| Problema detectado | Qué hemos solucionado |
|---|---|
| **Carátulas ausentes en las versiones LITE.** La primera compilación sin imágenes integradas era rápida, pero muchas carátulas no aparecían con mi configuración de la microSD. | Recuperamos una compilación FULL específica para SummerCart64, con **3.160 imágenes integradas** en el menú, sin necesidad de instalar un paquete adicional para las imágenes incluidas. |
| **Pantallazos azules por falta de memoria.** La primera FULL podía bloquearse con una aserción `Out of memory` al cargar los sprites, incluso con Expansion Pak. | Reescribimos la carga de sprites integrados para calcular el tamaño real del búfer de descompresión, reservar memoria alineada y gestionar los fallos de reserva sin recorrer la ruta de aserción fatal anterior. Limitamos también las cargas síncronas a una por paso del cargador. |
| **Navegación muy lenta y actividad constante de la microSD.** En la alpha.1, aunque ya no se reproducía el pantallazo azul, la galería se movía a unos 15 FPS percibidos y el LED seguía parpadeando incluso tras dos minutos sin navegar y con la música desactivada. | Sustituimos el algoritmo de precarga y expulsión que podía entrar en un ciclo de liberar y volver a cargar las mismas imágenes (*cache thrashing*). Priorizamos la selección y la pantalla visible, limitamos la precarga a las filas adyacentes y solo permitimos expulsiones que mejoren estrictamente la prioridad de las imágenes residentes. |
| **Consultas innecesarias a la microSD.** El menú buscaba el INI de presentación de cada juego cada vez que cargaba su carátula, incluso cuando el archivo no existía y con los archivos personalizados desactivados. | Almacenamos en RAM tanto las preferencias gráficas encontradas como el resultado de los INI inexistentes. Así evitamos repetir esas búsquedas al recargar carátulas, sin eliminar la lectura de la configuración necesaria para ejecutar cada juego. |
| **Recargas al retroceder por la galería.** Tras bajar un par de páginas y volver a subir, se volvían a cargar las carátulas que ya habíamos visto. | Elevamos el límite de caché a **48 imágenes con Expansion Pak** (8 sin él), condicionado por la memoria disponible. La expulsión tiene en cuenta la prioridad, la distancia y el último uso; la precarga opcional no puede expulsar imágenes residentes. Conservamos así más carátulas útiles para el desplazamiento en ambos sentidos. |
| **Pérdida de la caché y de la posición al cambiar de pestaña.** Al pasar a `+ Library` y regresar a Favorites, se eliminaban todas las carátulas, se repetían consultas y se reiniciaba el cursor. | Conservamos las carátulas ya cargadas y los resultados de las consultas INI al visitar la pestaña vacía `+ Library`, restaurando el cursor y la posición anterior si la colección y sus ajustes no han cambiado. Las bibliotecas reales con contenido distinto mantienen su propia gestión de caché mediante invalidación, evitando mostrar imágenes equivocadas. |

Además, sincronizamos las expulsiones de texturas del cargador con el RSP/RDP antes de liberar la memoria utilizada por el procesador gráfico. Mantenemos la protección frente a la presión de memoria y solo invalidamos las preferencias almacenadas cuando corresponde.

### Resultados reales en mi Nintendo 64 con SummerCart64

- **Alpha.1:** el pantallazo azul dejó de reproducirse, aunque persistían las ralentizaciones y los accesos constantes a la microSD.
- **Alpha.2:** recuperamos una navegación rápida. El LED de actividad de la microSD pasó de parpadear continuamente a apagarse tras aproximadamente **4 segundos** en reposo.
- **Alpha.3 (base de la beta pública):** las carátulas aparecen muy rápidamente. Al avanzar unas **3 o 4 páginas** de mi galería comienzan nuevas cargas, pero al retroceder se reutilizan las imágenes que siguen en RAM. También comprobé que, al cambiar de pantalla y volver a Favorites, las carátulas ya cargadas se conservaban.

**Todo ello sin reducir la resolución de pantalla de 640 × 480, sin rebajar la calidad de las imágenes y manteniendo las 3.160 imágenes integradas y su compresión original.** No hemos eliminado la funcionalidad de configuración personalizada de los juegos.

Estos resultados corresponden a mis pruebas con hardware original japonés, SummerCart64 y Expansion Pak; son observaciones de uso real, no mediciones instrumentadas de FPS. Las cifras de páginas y tiempo de carga dependen de la colección, el estilo de carátula, la microSD y la RAM disponible. La beta sigue abierta a pruebas y aportaciones de la comunidad.

Para conocer cada cambio técnico desde la primera alpha, consulta el [historial de cambios completo](CHANGELOG.md) y el [registro de compilaciones y pruebas](BUILD-VERSIONS.md).

## Why this fork?

I love N64ever's visual cover-art gallery. After trying multiple versions and forks on my original Japanese Nintendo 64 with SummerCart64 and an 8 MiB Expansion Pak, I still wanted a smoother, more stable experience with a large collection and integrated artwork. N64ever-LNR (LaNaveRETRO) preserves the original project's strengths and shares the improvements with the community.

### Problems found and fixes introduced by LNR

| Observed problem | LNR solution |
|---|---|
| Missing covers in my LITE setup | SummerCart64-specific FULL build with 3,160 integrated artwork images. |
| Out-of-memory assertion when loading baked sprites | Checked decompression-buffer sizing, aligned allocation, recoverable allocation failure, and one synchronous cover load per scheduler step. |
| Very slow Favorites navigation and persistent SD activity, even while idle | Replaced the eviction/reload loop with viewport-first scheduling, bounded prefetch and strictly higher-priority replacement. |
| Repeated SD INI probes, even for nonexistent files | In-RAM positive and negative presentation lookup cache; launch settings are still loaded when needed. |
| Reloading previously seen covers when scrolling back | Up to 48 resident covers with Expansion Pak (8 without, subject to available memory), priority/distance/recency-aware eviction and optional prefetch that cannot evict resident covers. |
| Complete cache loss and cursor reset when switching to empty + Library | Retain completed Favorites artwork and cached INI results, restore selection and scroll when collection identity matches, and invalidate correctly when data/settings change. Real pinned libraries still use isolated-by-flush caches. |

**Real hardware results:** alpha.1 stopped reproducing the memory assertion; alpha.2 restored responsive navigation and the SD activity LED settled after about four seconds in the owner's test; alpha.3 reused cached covers on backtracking and returning from the other screen, with new loading mostly needed beyond roughly three to four cached pages in that setup. These are owner observations, not instrumented FPS measurements or a guarantee for every setup.

All 3,160 artwork images, the original 640 × 480 display resolution and artwork quality/compression are preserved. For the complete development history, see [CHANGELOG.md](CHANGELOG.md) and [BUILD-VERSIONS.md](BUILD-VERSIONS.md).

## First public beta

| Feature | N64ever-LNR FULL |
|---|---|
| Target | SummerCart64 |
| Integrated artwork | 3,160 images (not 3,160 distinct games) |
| Cover cache | Up to 48 with Expansion Pak, up to 8 without, subject to available RAM |
| Display | Original 640 × 480, 16-bit |
| Artwork compression | Original Shrinkler (level 3) |
| Tested hardware | Original Japanese N64, SummerCart64, 8 MiB Expansion Pak |
| Release status | Beta; further hardware testing welcome |

Highlights: recoverable integrated-sprite allocation failures, viewport-first cover scheduling, no unbounded idle eviction/reload loop, fewer SD INI reads, distance/recency-aware eviction, retained Favorites cache on empty + Library, and restored cursor/scroll. In the author's alpha.3 hardware test, navigation was fast, previously cached covers were reused and loading became necessary mainly when moving beyond several cached pages. No measured FPS claim.

## Install / Instalar

1. Download the FULL ZIP from [Releases](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases).
2. Back up your existing `sc64menu.n64`, `menu/` directory and save files.
3. Extract the ZIP and copy `sc64menu.n64` to the root of the SummerCart64 microSD.
4. Power on. Included covers need no separate SD artwork pack.

La variante FULL está diseñada para SummerCart64. Se recomienda Expansion Pak. No utilices el binario FULL en EverDrive-64 X-series; su gran tamaño puede impedir el arranque. La compatibilidad con otros cartuchos y sistemas de 4 MiB aún no está validada.

## Development and source

- [Release notes (ES/EN)](RELEASE-NOTES.md)
- [Complete LNR alpha-to-beta changelog](CHANGELOG.md)
- [Build history and hardware evidence](BUILD-VERSIONS.md)
- [Original N64ever documentation](README-N64ever.md) and [N64FlashcartMenu documentation](README-upstream.md)
- [Artwork provenance and third-party credits](ARTWORK.md)
- [Automated builds](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions) and [issue tracker](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues)

This beta is based on the hardware-tested alpha.3 application code (`df013f6`). The public build uses the pinned upstream and SDK revisions and artwork inputs described in the source manifest. GitHub Actions builds and packages the corresponding source archive with submodules and imported artwork. See [ARTWORK.md](ARTWORK.md) for reproduction commands.

## Credits

Original [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by NetworkFusion, Polprzewodnikowy and contributors (V0.3.2); N64ever by Bjerreman and contributors; base fork [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork); artwork input [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2); LNR optimization and hardware testing by PaPer-DJ / LaNaveRETRO (2026). Thanks to the libdragon community and all contributors.

Software is licensed under GNU AGPL-3.0 ([LICENSE.md](LICENSE.md), [NOTICE](NOTICE)). Artwork and other third-party materials retain their respective rights and licenses; see [ARTWORK.md](ARTWORK.md) and the original documentation. No commercial game ROMs are distributed. This beta is provided without warranty.
