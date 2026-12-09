# N64ever-LNR v0.1.1-beta.2 — SummerCart64 FULL

**Segunda beta pública / Second public beta · Revisión de compilación 2 / Build revision 2 · 128 KiB unified memory preflight**

## Español

### Novedades de la beta.2

> **Revisión:** esta compilación sustituye a la beta.2 inicial, que utilizaba una comprobación de 256 KiB en 4 MiB. Se mantiene la misma etiqueta de versión; el archivo VERSION.txt y las sumas SHA-256 identifican la nueva compilación.

- **Sin Expansion Pak (4 MiB):** ampliamos el techo de caché de 8 a 24 carátulas. La carga efectiva depende de la RAM disponible. Se aplica una comprobación previa de 128 KiB contiguos de memoria alineada, idéntica a la de Expansion Pak.
- **Con Expansion Pak (8 MiB):** se conservan las 48 carátulas y la comprobación previa original de 128 KiB. El resto del comportamiento de la beta.1 se mantiene.
- Las instrucciones completas de instalación están en castellano e inglés. La compatibilidad del cambio con consolas de 4 MiB todavía requiere pruebas en hardware real. La [beta.1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.1) permanece disponible.

### ¿Por qué nace N64ever-LNR?

Me encanta la idea de N64ever: convertir el menú de una Nintendo 64 original en una galería visual desde la que disfrutar de nuestra colección de juegos. Sin embargo, después de probar diferentes versiones y forks de N64ever en mi SummerCart64, ninguna terminaba de ofrecerme la fluidez y el comportamiento que buscaba con una colección grande y las carátulas integradas. Encontré cargas repetidas de imágenes, actividad persistente de la microSD, ralentizaciones y, en una de las pruebas, un error de memoria.

Por eso decidí crear **N64ever-LNR**, el fork de LaNaveRETRO: conservar lo que hace especial al proyecto original y optimizar cómo utiliza la memoria, carga las carátulas y accede al almacenamiento. El objetivo no es reinventar N64ever, sino conseguir que su interfaz sea agradable, rápida y usable en el hardware real, manteniendo las imágenes originales y compartiendo las mejoras con la comunidad.

Gracias a Bjerreman, a Kunstbanause, a jsteez47 y a todos los desarrolladores de N64FlashcartMenu y libdragon por el trabajo sobre el que se construye este fork.

### Qué aporta esta beta

- **3.160 imágenes integradas** en la ROM FULL, incluidas portadas, contraportadas, cajas 3D, cartuchos, cartuchos 3D y logotipos según la disponibilidad de cada juego.
- Carga segura de sprites integrada: comprobación del tamaño de reserva real y memoria alineada antes de descomprimir; los fallos de reserva ya no siguen la ruta de aserción fatal anterior.
- Una sola carga de carátula por paso del cargador, prioridad a la selección y a la pantalla visible y precarga acotada a las filas adyacentes.
- Caché de hasta **48 carátulas con Expansion Pak** (hasta 24 con Jumper Pak en beta.2, pendiente de validación), siempre condicionada por la memoria disponible.
- Eliminación del ciclo de expulsión y recarga de la caché observado en las primeras alphas; una imagen solo se expulsa para satisfacer una necesidad de mayor prioridad.
- Selección de la víctima de caché por prioridad, distancia a la pantalla y uso reciente; la precarga opcional no expulsa carátulas residentes.
- Reutilización de las imágenes ya cargadas al retroceder por la galería.
- Conservación de carátulas completas y resultados de consultas INI al visitar la pestaña vacía `+ Library`; restauración de la posición de Favorites si su contenido y ajustes siguen siendo los mismos.
- Caché en RAM de las consultas gráficas por juego, incluidos los INI inexistentes; los ajustes de ejecución de los juegos siguen leyéndose cuando corresponda.
- Invalidación cuando cambian la colección o los ajustes pertinentes, separación de la caché de bibliotecas reales y sincronización RSP/RDP antes de las expulsiones del cargador.

Se mantienen la resolución 640 × 480, la calidad de las imágenes y la compresión de la versión FULL anterior. No se han incorporado las propuestas pendientes de índice persistente, miniaturas reducidas o LZ4.

### Prueba en hardware real

La alpha.3 se ha probado en una Nintendo 64 japonesa original con SummerCart64 y Expansion Pak de 8 MiB. El resultado comunicado por el autor del fork: navegación muy fluida; las carátulas se muestran rápidamente; solo vuelven a cargarse al avanzar más allá de varias páginas de caché (aproximadamente tres o cuatro en su prueba), y las imágenes que permanecen en RAM se reutilizan al retroceder y al regresar del cambio de pantalla. En la alpha.2, la actividad continua de la microSD ya había desaparecido tras unos cuatro segundos en reposo. No son mediciones de FPS instrumentadas ni una garantía universal.

Esta revisión de la beta.2 parte de la alpha.3/beta.1 y modifica únicamente el techo de caché de la galería para consolas de 4 MiB, además del versionado y la documentación. La comprobación unificada de 128 KiB es previa a la carga, no una garantía de memoria libre posterior. Sigue siendo una pre-release: otras configuraciones, bibliotecas grandes, personalizaciones, 64DD y otros cartuchos necesitan pruebas adicionales.

### Instalación (SummerCart64)

1. Haz una copia de seguridad de `sc64menu.n64` y de la carpeta `menu/` de tu microSD.
2. Descarga el ZIP FULL de la release y extráelo.
3. Copia `sc64menu.n64` a la raíz de la microSD, sustituyendo el anterior. Conserva los archivos de configuración y las partidas guardadas.
4. Enciende la consola y comprueba la galería. No es necesario instalar herramientas de compilación ni copiar un paquete adicional de carátulas para las imágenes incluidas.

**Recomendado:** Expansion Pak de 8 MiB. La variante FULL está destinada a SummerCart64; no uses este binario de aproximadamente 46,41 MiB en EverDrive-64 X-series. El modo sin Expansion Pak admite hasta 24 imágenes según la RAM disponible, pero no se ha validado esta beta en dicho hardware.

## English

### New in beta.2

> **Revision:** this build supersedes the initial beta.2 build, which used a 256 KiB preflight on 4 MiB systems. The version tag is unchanged; VERSION.txt and SHA-256 identify the revised build.

- Raise the 4 MiB gallery cache ceiling from 8 to 24 covers, subject to available RAM, with the same 128 KiB aligned contiguous-memory preflight used on 8 MiB systems. This does not guarantee post-load free memory.
- Keep the 8 MiB cache ceiling at 48 and the original 128 KiB probe. All other beta.1 behavior is preserved.
- Full Spanish and English installation instructions. The Jumper Pak change remains untested on physical 4 MiB hardware; [beta.1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.1) remains available for rollback.

### Why N64ever-LNR?

I love N64ever's cover-art gallery concept. After trying different versions and forks on my original Nintendo 64 with SummerCart64, I still wasn't satisfied with responsiveness and storage access when browsing a large collection with integrated covers. Repeated image loads, persistent SD-card activity, slow navigation and an out-of-memory crash motivated me to create the LaNaveRETRO fork. The goal is to preserve the original project's strengths and make its gallery more responsive and practical on real hardware, then share those improvements with the community.

This beta builds on beta.1 and includes all 3,160 imported artwork images, allocation-safe integrated sprite loading, viewport-first scheduling, a bounded 48-cover cache on 8 MiB systems (up to 24 on 4 MiB, experimental), priority/distance/recency-aware eviction, optional prefetch without eviction, cached per-game graphical INI lookups, preservation of the Favorites cache on the empty + Library tab, restoration of the Favorites cursor and scroll position, and correct cache invalidation when data or artwork settings change. Real pinned libraries retain their separate slot ownership and may still reload covers. Original artwork quality, compression and display resolution are unchanged.

**Hardware validation:** the owner tested alpha.3 on an original Japanese Nintendo 64 with SummerCart64 and Expansion Pak. Scrolling was responsive, recently cached covers were reused when moving back and returning from the other screen, and new loads were mostly needed beyond the cached three-to-four-page range in that setup. Alpha.2 had already resolved persistent idle SD activity (about four seconds to settle in that test). These are user observations, not instrumented benchmarks.

**Installation:** back up your existing `sc64menu.n64` and `menu/` directory, extract the FULL archive, copy `sc64menu.n64` to the root of your microSD card and power on. Keep existing game settings and saves. No separate artwork package is necessary for the included images. SummerCart64 only; the large FULL image is unsuitable for EverDrive-64 X-series. Expansion Pak recommended; 4 MiB behavior remains untested.

## Downloads and source

- FULL ZIP: ready-to-use `sc64menu.n64`, version manifest, SHA-256 checksums, license and notices.
- Corresponding source archive: exact release source, pinned submodules, build scripts and imported artwork inputs.
- `SHA256SUMS.txt`: archive integrity checksums.

See [CHANGELOG.md](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/main/CHANGELOG.md), [BUILD-VERSIONS.md](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/main/BUILD-VERSIONS.md) and [ARTWORK.md](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/main/ARTWORK.md).

### Credits and licenses

N64FlashcartMenu V0.3.2 — Robin Jones (NetworkFusion), Mateusz Faderewski (Polprzewodnikowy) and contributors; N64ever — Bjerreman and contributors; upstream fork — Kunstbanause; artwork input — jsteez47/N64Ever-v2 (see ARTWORK.md for exact repository and commit); LNR modifications — PaPer-DJ / LaNaveRETRO, 2026.

Software: GNU AGPL-3.0; original and third-party notices are retained. The game's artwork remains subject to its respective rights; this release does not claim ownership of it or establish a separate license for third-party cover images. No commercial game ROMs are included. Please report issues with your hardware, version and reproduction steps at [GitHub Issues](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues).

