# N64ever-LNR build history

LNR version numbers are independent of upstream N64ever's build number. LITE and FULL are build variants, not different source versions. A successful CI build is not equivalent to a hardware-validated release.

<a name="stable-152"></a>
## v1.5.2 · SummerCart64 FULL · stable · 2026-12-20

[Official downloads](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.2) · [Reproduction](ARTWORK.md#reproduce-v152) · [Guide](GUIA-1.5.2.md#english)

This fresh build closes the 1.x line. The final v1.5.0-beta.4 introduced the local player labels, updated top bar, folder guidance and contextual help. Console testing reported for the candidate predates this release rebuild. From that candidate, only the version selection and credits identification changed in the menu. The embedded DragonFS image is byte-identical.

| Measurement | v1.5.2 FULL |
|---|---|
| Console label in Spanish | `N64ever-LNR v1.5.2 ESTABLE` |
| Console label in English | `N64ever-LNR v1.5.2 STABLE` |
| SHA-256 of sc64menu.n64 | `0d3d0f0050eb2d407f730069757659591441d8c2dc022a2589ecb08955d2a374` |
| ROM | 45,875,200 bytes |
| ELF text + data + BSS | 962,068 + 19,792 + 238,056 = 1,219,916 bytes |
| Static allocation relative to v1.4.0 / v1.5.0-beta.4 | −16,192 / −8 bytes |
| Assets | 2,778 resources, including 2,759 artwork sprites |

The release workflow verifies the rebuilt ROM before packaging. The runtime heap and free memory vary with use. The full source archive records the release commit, dependencies and host checks in `BUILD-SOURCE.txt` and `HOST-TESTS.txt`.

## v1.5.0-beta.3 · SummerCart64 FULL · public pre-release

- Base `v1.4.0` at `db1461f718db34d1010eb3bf89d4a025277e9c32`. The menu identifies as `v1.5.0-beta.3-FULL`.
- `sc64menu.n64` is 45,875,200 bytes. SHA-256 `11e9db63d3244c72bb642f865f96f2cd6346b618a4107f05f6ef4dcfb0b54102`.
- MIPS text + data + BSS total 1,218,732 bytes. This is 17,376 bytes below v1.4.0. It measures static sections only. All 2,778 DragonFS entries match v1.4.0 byte for byte.
- Rebuild using [the full sources and fixed toolchain](ARTWORK.md#reproduce-v150-beta3). Run `bash tests/run_150.sh` for direct artwork, Wheel priority, single-image decoding, XML, fallback, cancellation and collection backup checks. Hardware feedback is welcome on both RAM configurations.

<a name="stable-140"></a>

## v1.4.0 · Estable / Stable · 2026-12-20

[Guía visual](GUIA-1.4.0.md) · [Reproducción](ARTWORK.md#reproduce-v140) · [Publicación](.github/workflows/release-n64ever-stable.yml)

PaPer-DJ confirmó en el CRT el encuadre completo con Jumper Pak y Expansion Pak. El ZIP estable conserva el menú **v1.4.0-beta.4-FULL** y la fecha interna fijada al 20 de diciembre de 2026, 01:00 CET. La verificación compara la huella del archivo extraído con la de la prueba física.

| SummerCart64 FULL | ROM bytes | ELF text | ELF data | ELF BSS | Sum | DragonFS files |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.3.0 | 45,826,048 | 751,480 | 185,444 | 271,896 | 1,208,820 | 2,778 |
| 1.3.1-beta.3 | 45,842,432 | 765,592 | 188,940 | 272,360 | 1,226,892 | 2,778 |
| 1.4.0-beta.3 | 45,858,816 | 943,420 | 19,904 | 270,392 | 1,233,716 | 2,778 |
| **1.4.0** | **45,858,816** | **945,804** | **19,912** | **270,392** | **1,236,108** | **2,778** |
| Change vs 1.3.0 | +32,768 | +194,324 | −165,532 | −1,504 | +27,288 | 0 |

La diferencia de las secciones fijas frente a la v1.3.0 es de 27.288 bytes. La última corrección de cabecera añade 2.392 bytes respecto a la beta.3 privada y conserva idénticos los 2.778 recursos de DragonFS. La textura del logo forma parte del ejecutable. Las medidas estáticas excluyen listas y cachés dinámicas.

**Verification.** Both memory configurations passed real CRT tests using the same beta.4 binary. The local builds matched byte for byte. The host checks cover 8,192 dashboard states and 1,440 times per font, 4,890,188 gallery page steps and 779 player-count keys across 338 titles. Simulated FPS values in the previews are examples.

| Artifact | SHA-256 |
| --- | --- |
| sc64menu.n64 | `7039001944e36413359f5cf1f7e46717911d00185a768cec31799a35a769f6bd` |
| N64FlashcartMenu.elf.stripped | `6a564df2ffef718c98228e2c37fd391a5ef9a9f6bc07389971ccb2c0bd475c69` |
| N64FlashcartMenu.elf.sym | `628c7a819468e557ea323563f475cf8b5a1fe9da835c56e1aeac74ef0ab37aed` |
| N64FlashcartMenu.dfs | `66ac4bfff2cde781b0c122f8b65ed972c963a55617fa86ba33bf5976adc891e0` |

## v1.3.1-beta.3 · Public pre-release · 2026-12-19

[Guía y capturas](GUIA-1.3.1-beta.3.md) · [Reproducción](ARTWORK.md#reproduce-v131-beta3) · [GitHub Actions](.github/workflows/release-n64ever-131-beta.yml)

PaPer-DJ ha probado el mismo `sc64menu.n64` en una Nintendo 64 con Jumper Pak y Expansion Pak. La etiqueta pública es `v1.3.1-beta.3`. Se mantienen la identificación interna `v1.3.1-b2-move.1-FULL` y la marca de compilación `2026-12-19 15:24:00 +01:00`. La versión estable sigue siendo v1.3.0.

| SummerCart64 FULL | ROM bytes | ELF text | ELF data | ELF BSS | Sum | DragonFS files |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.3.1-beta.2 | 45,842,432 | 765,240 | 188,972 | 272,352 | 1,226,564 | 2,778 |
| 1.3.1-beta.3 | 45,842,432 | 765,592 | 188,940 | 272,360 | 1,226,892 | 2,778 |
| Change | 0 | +352 | −32 | +8 | +328 | 0 |

**Favoritos.** El arrastre utiliza la tabla de índices existente y conserva la posición y la fila de partida. Las secciones fijas del programa (`size --format=gnu`) suman 328 bytes adicionales. Las pruebas incluyen 2.000 secuencias de 40 movimientos, listas con huecos y 2.048 posiciones ocupadas, B sin desplazamiento, cambio de página, recuperación de la selección y las carátulas, A y START, fallo al renombrar el archivo, reintento y cancelación. El ZIP FULL incluye el registro `HOST-TESTS.txt`.

**English.** This public beta reproduces the exact binary tested on a Nintendo 64 with both Paks. A preview rotates the existing slot indices and leaves the saved list intact. Tests cover 80,000 preview moves, cancellation, cached artwork, saving, retry, and library behavior. The ROM size and all 2,778 DragonFS entries are unchanged from beta.2.

| Build artifact | SHA-256 |
| --- | --- |
| `sc64menu.n64` | `6c38056a0dbb79a5026f81e8032472330b7ea8fb295439eb07d5549c94c3b3ae` |
| `N64FlashcartMenu.elf.stripped` | `f4f421885cecc543b1959ef6899e3dbaa44437243f0c1c4f02e1bb797dd790fc` |
| `N64FlashcartMenu.elf.sym` | `4be1aa7d89449917d1bbeab3e8eddbadce1249f32d0c3a8f2587f867874f31a8` |
| `N64FlashcartMenu.dfs` | `0aebf9aee49bd43345cd43c644fe6556baa79860584d461b3a242db6b410ed57` |

## v1.3.1-beta.2 · Public pre-release · 2026-12-19

[Guía de pruebas](GUIA-1.3.1-beta.2.md) · [Compilación reproducible](ARTWORK.md#reproduce-v131-beta2) · [GitHub Actions](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.2/.github/workflows/release-n64ever-131-beta.yml)

| SummerCart64 FULL | ROM bytes | ELF text | ELF data | ELF BSS | Sum | DragonFS files |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.3.1-beta.1 | 45,826,048 | 761,944 | 187,324 | 272,352 | 1,221,620 | 2,778 |
| 1.3.1-beta.2 | 45,842,432 | 765,240 | 188,972 | 272,352 | 1,226,564 | 2,778 |
| Change | +16,384 | +3,296 | +1,648 | 0 | +4,944 | 0 |

**Memoria y señal.** Las secciones del ELF (`size --format=gnu`) suman 4.944 bytes adicionales. Los dos búferes de 16 bits reservan además una línea de protección de 1.280 bytes cada uno para el filtrado. Se reutilizan al cambiar de modo. La interfaz mantiene sus 640 × 480 y la galería 5 × 3. El modo suavizado y el progresivo activan el remuestreo de la VI con un desfase vertical de media línea de origen. La cifra del ELF excluye la memoria dinámica. El pico de RAM, los FPS y la calidad de vídeo requieren mediciones en consola.

**Validación.** Dos compilaciones locales han dado el mismo archivo. Se comprueban cabecera, etiquetas ES/EN, 2.778 recursos idénticos a v1.3.0, 2.759 imágenes y 445 fichas bilingües. Las seis suites de PC incluyen los 12 casos de señal y modo, fase de muestreo, guardado de los tres ajustes, fallo de escritura, cancelación, cambio de ciclo del contador, START a los 4.999 ms y recuperación a los 5.000 ms. Los registros de la interfaz de vídeo se simulan. Se necesitan pruebas en una N64 con cada Pak.

**English.** The ROM grew by 16 KiB. Fixed ELF sections grew by 4,944 bytes. Two extra guard rows add 2,560 bytes to display allocations. Video changes reuse both existing buffers. Host tests use a mock VI. Actual sync, image quality, peak RAM and frame rate still need hardware tests. The FULL ZIP includes the test log in `HOST-TESTS.txt`.

| Build artifact | SHA-256 |
| --- | --- |
| `sc64menu.n64` | `1396574bba16e6f747287c1a5ef677cb6c783797f76b2fc91d25de1beb5f8ce9` |
| `N64FlashcartMenu.elf.stripped` | `fba5b1c8ee601e6ea2e3721e6aea8268df02dec0f8c3a55e6103ecbdb8ed6917` |
| `N64FlashcartMenu.elf.sym` | `4c6a22461432bc56fc618112a323b6ba65815838e87f982c6a36646d231c9da0` |
| `N64FlashcartMenu.dfs` | `0aebf9aee49bd43345cd43c644fe6556baa79860584d461b3a242db6b410ed57` |

## v1.3.1-beta.1 · Public pre-release · 2026-12-19

[Guía y validación de hardware](GUIA-1.3.1-beta.1.md) · [Compilación reproducible](ARTWORK.md#reproduce-v131-beta1) · [GitHub Actions](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.1/.github/workflows/release-n64ever-131-beta.yml)

| SummerCart64 FULL | ROM bytes | ELF text | ELF data | ELF BSS | Sum | DragonFS files |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.3.0 | 45,826,048 | 751,480 | 185,444 | 271,896 | 1,208,820 | 2,778 |
| 1.3.1-beta.1 | 45,826,048 | 761,944 | 187,324 | 272,352 | 1,221,620 | 2,778 |
| Change | 0 | +10,464 | +1,880 | +456 | +12,800 | 0 |

El programa suma 12,5 KiB adicionales en las secciones fijas. El consumo dinámico y los FPS necesitan medición en consola. El panel de carga escala la superficie ya decodificada y toma una sola lectura de los mandos. El binario y la v1.3.0 tienen el mismo tamaño. Los 2.778 recursos se comparan byte a byte con los de la estable.

**Validación en PC.** El registro `HOST-TESTS.txt` del ZIP reúne las comprobaciones del contenido y las seis suites. Incluyen 6.642.000 posiciones de desplazamiento en la galería pequeña, forma horizontal, vertical y mixta, con y sin rótulos, seis ajustes de tamaño y cinco posiciones. Se prueban la importación, la recuperación del INI, el aislamiento de ajustes, el fallo de escritura al quitar una biblioteca, el reloj, los accesorios y las acciones de Z.

**Console testing pending.** Host checks cover both RAM models. The fixed section sum increases by 12,800 bytes. No new on-console FPS or free-heap measurements are claimed for this build. The v1.3.0 observations below belong to that earlier binary.

| Artifact | SHA-256 |
| --- | --- |
| `sc64menu.n64` | `1e1745c1c2cdf67f43d5f067408c8556c120c429f8d0230939d19089c908f0d5` |
| `N64FlashcartMenu.elf.stripped` | `d59852e0d1c7ab2c8f4f4a2e988db06c57ef64a447224a6b8cbeccccecaea208` |
| `N64FlashcartMenu.elf.sym` | `0cd96b18e6ce010c0c04c5d3c9e977b8ccabe527f8ce5baa59491dac98676b6f` |
| `N64FlashcartMenu.dfs` | `0aebf9aee49bd43345cd43c644fe6556baa79860584d461b3a242db6b410ed57` |

## Stable 1.3.0

[SummerCart64 FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0) · 2026-12-19 · [Reproduction](ARTWORK.md#reproduce-v130) · [Workflow](.github/workflows/release-n64ever-stable.yml)

**Prueba en consola.** PaPer-DJ confirma que todas las pruebas de la beta.1 terminaron satisfactoriamente con Jumper Pak y Expansion Pak. El contador del menú marcó alrededor de 30 FPS en ambos y unos 20 puntualmente al bajar muy rápido cargando carátulas. Es un resultado observado en consola. Las vistas de PC utilizan valores de ejemplo.

The stable release keeps the exact `v1.3.0-beta.1-FULL` menu. A 60 FPS ceiling in `src/menu/menu.c` and the video refresh rate are separate from the presentation rate measured by libdragon's `display_get_fps()`. The meter samples that estimate every 500 ms. No measurement of game FPS or peak heap usage is implied.

| FULL build | ROM bytes | ELF text | ELF data | ELF BSS | Sum | DragonFS files |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.2.0 | 45,809,664 | 733,784 | 178,324 | 271,392 | 1,183,500 | 2,778 |
| 1.3.0 | 45,826,048 | 751,480 | 185,444 | 271,896 | 1,208,820 | 2,778 |
| Change | +16,384 | +17,696 | +7,120 | +504 | +25,320 | 0 |

The fixed ELF section sum is 533,512 bytes below 1,742,332 in LNR v0.1.1-beta.2 FULL (30.6%). The DragonFS payload matches v1.2.0. All 2,778 entries were compared. The Windows utility remains the tested v1.2.0 companion.

| File | SHA-256 |
| --- | --- |
| `sc64menu.n64` | `78f729970b0d1ffdfe5a9955139dd1b8db0df9ed98abc3d91156112a358f3b8b` |
| `LNR-Music.exe` | `b27fc57f0bae78a0e435bb983767c50f21af7d48897acc038cbef55e47fbbe0f` |

Host regressions cover 1,328,400 grid positions under six margin settings, 3,840 menu state and language combinations, 180 SD action cases, library navigation, reorder persistence, SD write failures and preview timing. Both fonts, audio scheduling, the converter and rumble are covered. The PC views use sample files and hardware states. Their purpose is to show layout and controls. The tested firmware and the PC rasterizer are separate builds.

## Stable 1.2.0

[SummerCart64 FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.2.0) · 2026-12-18 · [Reproduction](ARTWORK.md#reproduce-v120) · [Workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.2.0/.github/workflows/release-n64ever-stable.yml)

PaPer-DJ confirma que la última compilación funciona en Nintendo 64 con Jumper Pak y Expansion Pak y que ha probado el conversor de Windows. La beta.3 ya resolvía los cortes observados durante la carga de carátulas y los cambios de sección. La beta.4 integra Andén de neón y corrige la geometría japonesa.

| Build | ROM bytes | End of BSS | DragonFS | Changes |
| --- | ---: | --- | ---: | --- |
| 1.1.2 | 43,483,136 | 0x8011DA48 | 2,777 | Previous stable |
| 1.2.0 beta 1 | 43,630,592 | 0x8011F388 | 2,777 | Órbita 64 and MP3 |
| 1.2.0 beta 2 | 43,630,592 | 0x801201A8 | 2,777 | Z panel and audio scheduling |
| 1.2.0 beta 3 | 43,630,592 | 0x80120FA8 | 2,777 | WAV64, converter and incremental scans |
| 1.2.0 beta 4 → 1.2.0 | 45,809,664 | 0x801211A8 | 2,778 | Andén de neón and small Japanese tiles |

The ROM grows by 2,326,528 bytes over 1.1.2. The end of BSS advances by 14,176 bytes over the same base. Peak heap usage and on-console frame rate were not instrumented. The two built-in songs share a single streaming decoder. The external WAV64 reader budgets 8 or 16 KiB for input and 6 KiB for mixing before overhead.

Host checks include 221,400 scroll positions across nine tabs, 164 cover memory/layout cases, 100 alternations between the two built-in tracks, simulated audio timing, SD error recovery, converter tests, 5,340 detail layouts, 40,000 font switches and two matching clean menu builds. The PC previews use the menu's layout and strings with approximate rendering. See HOST-TESTS.txt in the FULL package for the automated run.

| Archivo / File | Identificador visible / Displayed build | SHA-256 |
| --- | --- | --- |
| `sc64menu.n64` | `v1.2.0-beta.4-FULL` | `193bffc66eaf8fec26cb64d7a9e3a256f7cbbe088fb07304e7feddbfd4e421ce` |
| `LNR-Music.exe` | `1.2.0 beta 3` | `b27fc57f0bae78a0e435bb983767c50f21af7d48897acc038cbef55e47fbbe0f` |

## Stable 1.1.2

**[v1.1.2 · SummerCart64 FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.2) · 2026-12-17** · [Source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-source.tar.gz) · [Reproduction](ARTWORK.md#reproduce-v112) · [Workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.2/.github/workflows/release-n64ever-stable.yml)

PaPer-DJ ha confirmado el buen funcionamiento de la ficha en una Nintendo 64 con SummerCart64, tanto con el Jumper Pak como con el Expansion Pak. La versión estable mantiene el identificador `v1.1.2-beta.1-FULL`. La comprobación de SHA-256 garantiza que la ROM publicada coincide con la que probó en la consola.

| Medición / Measurement | v1.1.1 | v1.1.2 |
|---|---:|---:|
| `sc64menu.n64` (bytes) | 43,384,832 | 43,483,136 |
| `descriptions.bin` (bytes) | 80,794 | 184,289 |
| `__text_start` | `0x80000400` | `0x80000400` |
| `__bss_end` | `0x80120A08` | `0x8011DA48` |
| Artwork assets | 2,759 | 2,759 |

La diferencia entre los símbolos de los dos ejecutables da **12.224 bytes menos de RAM estática**. El archivo del menú crece **96 KiB**. El índice de la galería conserva códigos, nombres y posiciones. Al abrir la ficha se lee de DragonFS el registro del idioma activo en el búfer de 1 KiB existente. El temporizador de la transición ocupa ocho bytes y reutiliza las imágenes disponibles.

**Host verification.** The 12,224-byte reduction covers the linked code and data through BSS. Peak heap usage, frame rate and on-console latency remain unmeasured. The host checks cover 445 entries × 2 languages × 3 region inputs × 2 bundled fonts, or 5,340 layouts. Each language fits all 445 built-in descriptions in the allotted area with either font. Custom text can scroll. The 500 ms timer tests include counter wrap, slow loads and early exit. Two clean application builds yielded the same SHA-256. Only `descriptions.bin` differs among the 2,777 DragonFS entries. The four images in `screenshots/v1.1.2` are PC previews.

SHA-256 of `sc64menu.n64` is `71444a0fb4e802bc890869f5669abfc06c626130284091b226d3c6d1d233a5d4`.

## Stable 1.1.1

**[v1.1.1 · SummerCart64 FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.1) · 2026-12-17** · [Source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-source.tar.gz) · [Reproduction](ARTWORK.md#reproduce-v111) · [Workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.1/.github/workflows/release-n64ever-stable.yml)

Probada en Nintendo 64 con SummerCart64, Jumper Pak y Expansion Pak. Con 4 MB, PaPer-DJ pudo cambiar de fuente repetidamente sin volver a ver el pantallazo y notó una mejora en todo el menú. Con 8 MB, las animaciones de zoom y los desplazamientos largos siguen resultando más fluidos. La comparación con 30 y 60 FPS es una impresión de uso. Ambas configuraciones comparten el límite de 60 FPS. Las pruebas de ordenador que figuran aquí miden tamaños y comportamiento de la caché.

The stable ROM is byte-identical to `v1.1.1-beta.1-FULL`. SHA-256 of `sc64menu.n64` is `1de6863efbf5df54c17a107f2880b37cb1ac430447835b9dbb6755314158b73e`. The startup timestamp and internal version stay fixed to match the hardware-tested build.

### Datos de las fuentes / Font buffers

| Font assets | Buffer bytes including load margin and alignment | KiB |
|---|---:|---:|
| v1.1.0 full Classic | 793,168 | 774.6 |
| v1.1.0 Pixel, both sizes | 235,184 | 229.7 |
| v1.1.1 Classic 15 pt | 66,224 | 64.7 |
| v1.1.1 Atkinson 14 pt | 51,440 | 50.2 |
| **v1.1.1 pair** | **117,664** | **114.9** |

Las dos fuentes juntas requieren **675.504 bytes menos (659,7 KiB)** que la antigua Classic. El tamaño de la reserva de Classic por separado baja un 91,7 %. Las cifras incluyen el margen que pide el cargador para la descompresión. Las tablas de estilos, los bloques de dibujo, otras reservas del menú y las carátulas tienen un coste adicional. El uso total de RAM varía con la navegación. La fuente opcional de la tarjeta sustituye a las dos integradas.

These figures compare the loader's required buffers. The earlier 791,224-byte figure below is the decoded Classic payload alone. Heap use also depends on rendering structures and gallery contents. The saving gives the cache room to grow. It is not a measurement of free RAM at the end of startup.

### Compilación y galería / Build and gallery

| Measurement | 1.1.0 | 1.1.1 |
|---|---:|---:|
| SC64 menu file, bytes | 43,974,656 | 43,384,832 |
| ELF text + data + BSS, bytes | 1,183,084 | 1,181,540 |
| Encoded game images | 2,759 | 2,759 |
| DragonFS entries | 2,778 | 2,777 |
| Gallery image limit, 4 / 8 MiB | 32 / 48 | 40 / 56 |
| Max rows prepared per side, 4 / 8 MiB | 1 / 1 | 2 / 3 |

The file shrank by 576 KiB. ELF text, data and BSS are 715,480, 193,412 and 272,648 bytes respectively. Their sum fell by 1,544 bytes. Keep storage size, fixed sections and runtime font buffers separate.

En una cuadrícula de 5 × 3, 15 imágenes visibles más 2 filas por lado suman 35 imágenes. Con 3 filas por lado suman 45. La caché puede retener imágenes adicionales. Antes de seguir con la precarga se comprueba que haya un bloque de 128 KiB contiguos. El tamaño y la distribución de las carátulas influyen en cuántas caben. Al abrir la ficha, el modo de 4 MiB dibuja primero con la imagen disponible y después prepara la portada. El modo de 8 MiB solicita la portada antes del primer dibujo.

### Verificación de la 1.1.1 / Checks

- The release build compares the complete binary to the tested digest and checks each of the 2,759 sprites against v1.1.0. Only the font assets differ inside DragonFS.
- Host tests simulate 40,000 switches across both starting choices and memory profiles, allocation failures and the SD override. The retained Classic glyphs have identical metrics and IA8 pixels. Layout tests cover both languages, the controller guide and all 445 built-in descriptions.
- Gallery tests include 140 single-row moves per memory profile in a 5 × 3 grid, 164 memory and layout combinations, 18 stops per combination and 366,480 idle or popup frames. Tests also cover startup, rumble, screensaver and Inspect. See `HOST-TESTS.txt` in the SC64 ZIP. These PC tests do not measure console frame rates.

## Stable 1.1.0

**[v1.1.0 · SummerCart64 FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.0) · 2026-12-17** · [Source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v1.1.0) · [Verification workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.0/.github/workflows/release-n64ever-stable.yml)

Probada en Nintendo 64 real con SummerCart64, Jumper Pak y Expansion Pak. La galería, el zoom y las fichas se han comprobado en un televisor de tubo. La sensación de 60 FPS con el Expansion Pak es una impresión de uso. Las pruebas automáticas que figuran más abajo se ejecutan en ordenador.

The owner confirmed the menu on hardware with both memory configurations. The tested binary carries the internal label `v1.1.0-beta.4-FULL`. SHA-256 of `sc64menu.n64` is `e5bd03fe887d47b8f8766dc535307fa6337f414dd8aea63a92acb9f55305ca0d`. The internal version, timestamp and debug paths stay fixed so the complete ROM can be matched against the console build.

### RAM fija / Fixed program memory

| SummerCart64 FULL | Text | Data | BSS | Total bytes |
|---|---:|---:|---:|---:|
| v0.1.1-beta.2 | 719,032 | 256,116 | 767,184 | 1,742,332 |
| v1.0.0 | 696,120 | 174,740 | 274,520 | 1,145,380 |
| **v1.1.0** | **716,856** | **193,324** | **272,904** | **1,183,084** |

Desde la beta pública v0.1.1-beta.2, la parte fija del programa ha bajado **559.248 bytes (546,14 KiB, un 32,1 %)**. La ordenación en la propia lista ahorró 96 KiB y reducir cada ficha interna de 116 a 20 bytes en 2.048 posiciones recuperó 192 KiB. Ambos cambios ya están incluidos en esa comparación. Frente a la versión estable 1.0, las nuevas funciones suponen **37.704 bytes más** en esta parte del programa.

The table adds the ELF text, data and BSS figures. The total is down 559,248 bytes from the old public beta.2 and up 37,704 bytes from 1.0. It excludes live heap allocations, framebuffers and the number of images actually resident. None of these figures measures peak free RAM.

### Archivo del menú y recursos / ROM and resource sizes

| Qué medimos / Measurement | v1.0.0 | v1.1.0 | Cambio / Change |
|---|---:|---:|---:|
| `sc64menu.n64` in bytes | 48,693,248 | 43,974,656 | −4,718,592 (4.5 MiB) |
| Game images | 3,160 | 2,759 | −401 backs |
| DragonFS entries | 3,178 | 2,778 | −400 including the new PixelUI face |
| DragonFS entry table in bytes, excluding the fixed header | 50,848 | 44,448 | −6,400 |
| Screensaver catalog, including four-byte header | 15,804 | 5,759 | −10,045 |
| Decoded Classic font in bytes | 791,224 | 791,224 | 0 |

Las 401 traseras sumaban 4.752.319 bytes de imágenes codificadas. Al contar los cambios de código, fuentes, catálogos y alineación, el archivo final baja exactamente 4,5 MiB. El catálogo del salvapantallas contiene 722 cajas y 429 cartuchos 3D. Su tabla temporal se reduce en 10.045 bytes. Los dos archivos de Pixel descomprimidos suman 234.472 bytes, frente a los 324.880 de la prueba privada v1.1.0-beta.3. Son **90.408 bytes menos con Pixel** en esa comparación concreta. Estas cantidades corresponden a recursos distintos y no se suman como RAM libre.

The release reuses the 2,759 retained game sprites exactly. The 4.5 MiB reduction is the net file size change. The two decoded Pixel faces are 90,408 bytes smaller than in the private v1.1.0-beta.3 test. The colored button guide shares a single 288-byte circle texture.

### Precarga y comprobaciones / Prefetch and checks

Con cinco juegos por fila, una vista de tres filas necesita 15 carátulas. Tener listas las dos filas vecinas requiere otras diez posiciones. La precarga heredada de la 1.0 se adapta al sentido de navegación. Si os movéis muy rápido, el trabajo pendiente se dedica a lo que se ve. La caché se ajusta al espacio disponible. El Jumper Pak permite hasta 32 copias de pantalla y mantiene dos zonas separadas de 50 KiB. El Expansion Pak admite hasta 48 imágenes originales.

- The host gallery model covered 132 layout and memory configurations, 18 stops each and 297,120 settled or popup frames. It recorded zero recurring cover reads, waits or evictions during those settled checks. In a separate 5 × 3 test, all 15 visible covers were ready at each of 140 single-row moves on each memory model. This allows time for prefetch between moves.
- Image tests compared 2,759 original sprites in both decode areas. The largest required 50,080 of 51,200 bytes. Other tests included 95,256 zoom draws, 206,868 screensaver model frames, 100 credits visits and 32 boot configurations.
- Both bundled fonts fit all 445 built-in descriptions in the 270 × 296 area. Across 21 English and Spanish controller layouts, the smallest gap between actions was 21 pixels in Classic and 26 in Pixel. The checks also covered accents, saved preferences, settings migration, four controller ports, long button holds and simulated rumble at 50 and 60 Hz.
- [Exact replay instructions](ARTWORK.md#reproduce-v110) · [Host suite](tests/run_beta2.sh) · [Full change history](CHANGELOG.md)

## Stable 1.0.0

**[v1.0.0 · SummerCart64 FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.0.0) · 2026-12-17**

[Source tag](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v1.0.0) · [Verification and publication](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/49963564697)

Esta es la primera versión estable del fork. He probado en mi Nintendo 64 el archivo que ahora publicamos como v1.0.0. Veréis `v0.1.1-beta.4-r1-FULL` en los créditos porque se ha conservado la compilación que usé en la consola. La versión anterior con distribución pública fue la beta.3.

The release ships the hardware-tested **v0.1.1-beta.4-r1-FULL** menu unchanged. The SHA-256 of `sc64menu.n64` is `d27cc9d6a7f0af270845ec82278f4cafe033df0f51f7c05b00a0a860dafac025` (48,693,248 bytes). The workflow rebuilds the executable and checks this digest before packaging. The named source archive includes the original artwork and the pinned dependencies.

| SummerCart64 FULL | Text | Data | BSS | Fixed total in bytes |
|---|---:|---:|---:|---:|
| beta.2 | 719,032 | 256,116 | 767,184 | 1,742,332 |
| beta.3 | 695,256 | 174,228 | 274,128 | 1,143,612 |
| **v1.0.0** | **696,120** | **174,740** | **274,520** | **1,145,380** |

- The stable build uses 1,768 more bytes of fixed memory than beta.3 and **596,952 fewer bytes than beta.2** (582.96 KiB or 34.26%).
- The old 8 MiB built-in splash allocation was 614,608 bytes. The new shared logo uses 75,728 bytes on either system, saving **538,880 bytes (526.25 KiB)** during that presentation. This is separate from the fixed figures. The 4 MiB beta.3 skipped the splash.
- The one-time native logo composition adds 1,382 white and gray pixels inside the blank area of the original logo. Both screens use the same drawing path. All 3,178 DragonFS files match beta.3 byte for byte, including the 3,160 game images.
- Host tests covered 206,868 simulated screensaver frames with 2 to 18 native buffers, 100 credits visits, 32 boot scenarios, failure handling, favorites filtering and the gallery and timer regression suite. The hardware result and simulated checks are recorded separately. See [the presentation tests](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.0.0/tests/run_presentation.sh).

## Baselines and experimental builds

| LNR version | Variant | Source commit | CI build | Hardware status |
|---|---|---|---|---|
| v0.1.0 | LITE | `ca63e0d` | [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48115093768) | Boot and menu operation confirmed by owner on original Japanese N64 / SummerCart64 |
| v0.1.0 | FULL | `ca63e0d` | [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48119248882) | Failed on hardware with out-of-memory assertion while loading baked box art |
| v0.1.1-alpha.1 | FULL | `198abdc` | [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48124095041) | Boot confirmed without OOM assertion; persistent SD activity and slow Favorites navigation on 8 MiB N64 |
| v0.1.1-alpha.2 | FULL | `f37ae26` | [Build #3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48130254883) | Hardware test confirmed by owner: smooth Favorites navigation; SD activity LED settles after approximately four seconds on original Japanese N64 / SummerCart64 / 8 MiB Expansion Pak. Full regression testing remains pending. |
| v0.1.1-alpha.3 | FULL | `df013f6` | [Build #4](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48208314916) | Hardware test confirmed by owner: responsive navigation; recently resident covers reused when scrolling back and returning from other screen; new loads mainly beyond ~3–4 pages in tested layout. |
| v0.1.1-beta.1 | FULL | `5f15812` | [Published release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.1) · [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48317672493) | CI and publication successful; runtime code identical to tested alpha.3; wider hardware validation pending. |
| v0.1.1-beta.2 | FULL | `212cb6b` | [Published release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2) · [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48362498696) | 24/48 cover ceilings, unified 128 KiB preflight. Revised publication verified. 4 MiB testing was pending at the time. |
| v0.1.1-beta.3 | FULL | [Release tag](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v0.1.1-beta.3) | [Public beta](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3) · [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/49954160292) | The public menu matches r7 byte for byte. Tested on SummerCart64 with Jumper Pak and Expansion Pak. |

The first three artifacts predate this naming convention. Their LNR version assignments above are retrospective; the original binary and artifact names have not been changed.

## Beta.3 validation

### Pruebas en mi Nintendo 64 / Console tests

**Jumper Pak, 4 MB.** Con el SummerCart64, al bajar de fila en fila tengo las carátulas en pantalla cuando llego a ellas. Si mantengo pulsada la cruceta para ir más rápido, unas aparecen antes que otras y enseguida se completa la fila.

**Expansion Pak, 8 MB.** El menú vuela, literalmente. Las carátulas cargan enseguida y va todo tan fluido que tengo la sensación de estar navegando a **60 FPS estables** en todo momento. También comprobé que, al configurar el salvapantallas a un minuto, se activaba al cabo de 60 segundos sin tocar el mando.

On my SummerCart64, moving one row at a time with the Jumper Pak kept the covers in view. During fast scrolling they filled in quickly in varying order. With the Expansion Pak, the menu felt like a steady 60 FPS throughout. I also checked the one-minute screensaver setting on the 8 MB system. It started after 60 seconds of inactivity.

*Los 60 FPS describen la sensación de fluidez con el mando en la mano. No usé un contador de fotogramas.*

*The 60 FPS figure describes how the menu felt to me. I didn’t record frame times.*

### Memory comparison

Comparando las dos betas públicas FULL para SummerCart64, el menú ocupa **598.720 bytes menos de RAM fija**. Eso equivale a **584,69 KiB**, un **34,36 %** de lo que ocupaba esa parte del menú en la beta.2. La memoria que queda libre al navegar también depende de la colección, de la vista y de las imágenes cargadas.

The two public FULL builds report the following sizes in bytes for `N64FlashcartMenu.elf`. The total is the sum of text, data and BSS. It excludes dynamic allocations, such as the live artwork cache.

| Build | Text | Data | BSS | Total |
|---|---:|---:|---:|---:|
| [beta.2 · 212cb6b](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48362498696/job/148512560425) | 719,032 | 256,116 | 767,184 | **1,742,332** |
| [beta.3 · f9be221](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/49954160292/job/153973105210) | 695,256 | 174,228 | 274,128 | **1,143,612** |
| Reduction | 23,776 | 81,888 | 493,056 | **598,720** |

Selected changes below explain part of that total. The individual figures refer to specific buffers and arrays. The overall reduction above already accounts for the new code and data.

| Allocation | beta.2 | beta.3 | Difference |
|---|---:|---:|---:|
| Gallery records, 2,048 × `sizeof(grid_entry_t)` | 232 KiB | 40 KiB | 192 KiB |
| EverDrive X-Series transfer buffer in the SC64 FULL build | 128 KiB | 8 KiB | 120 KiB |
| Second array of 2,048 favorites for A–Z sorting | 96 KiB | Sorted in place | 96 KiB |
| Dedicated temporary file-copy buffer | 32 KiB | Shared with gallery | 32 KiB |

On the N64 target, each gallery record went from 116 bytes to 20. The old sorting array held 2,048 records of 48 bytes each. The new implementation reorders the existing list. Browser copies borrow the gallery’s scratch space while it is idle.

The live favorites and history records are a separate allocation. Their size fell from 48 to 40 bytes per record. Across 2,048 favorites and 64 history entries, the two arrays save a further **16.5 KiB** in the heap-allocated menu structure. The 445 descriptions now live in an 80,998-byte ROM file and are read on demand. The size of that file is not a separate RAM saving.

### Host regression tests

| Test | Result and scope |
|---|---|
| Gallery, 5 × 3, 600 entries | With enough simulated time and capacity, all 15 visible tiles were ready at each of 140 single-row moves per memory mode, 70 down and 70 back. |
| Reuse and prefetch | Peak 25 slots with 700 buffer reuses in the 4 MiB scenario. Peak 48 slots with continued prefetch in the 8 MiB scenario. |
| Rapid jumps, wrapping, limited capacity and overlays | 132 layout and capacity combinations × 18 stops. No repeated cover reads, waits or evictions across 297,120 settled or popup frames in the model. |
| Original assets | 3,160 sprites compared pixel for pixel in both decode areas. 765 fronts. Largest native workspace requirement 50,080 bytes out of 51,200. Cartridge image 170 × 136. |
| Metadata | All 445 built-in descriptions, titles, developers, dates and custom override priority checked. |
| Lists | 2,048 favorites and 64 history entries. Round trips, failed allocation and read handling, interrupted saves, legacy data and path operations. |
| Screensaver | Held and newly pressed input, D-pad movement, timer wrap and sampling gaps, exact L + R gesture, cancellation and wake behavior. |

The tests exercise the real scheduler with simulated I/O, memory limits and graphics timing. They measure ordering and work counts. Actual timing depends on hardware, view, SD card and collection. For a useful report, include the RAM configuration, gallery layout, direction and speed of scrolling, and whether custom artwork is enabled.

### Development record

| Revision | Milestone |
|---|---|
| Initial beta.3 and r2 | Integrated screensaver catalog, controller gesture, continuous idle timing and safer splash startup. |
| r3 | On-demand paths, streamed favorites and history, recovery around failed reads and writes. |
| r4 and r5 | Investigated missing covers and memory limits. Restored native image handling for focus and zoom. Intermediate reduced-quality experiments are excluded from the public menu. |
| r6 | Moved decoding out of the draw path. Reused the cartridge placeholder and recovered static RAM. A temporary row limit under pressure was still visible on 4 MiB. |
| r7 · public beta.3 | Removed RAM-driven row changes, added two-way prefetch, recycled distant covers at capacity, and moved long metadata text into ROM. |

### Build identification

The public release tag is `v0.1.1-beta.3`. The console displays `v0.1.1-beta.3-r7-FULL` because the binary was promoted unchanged. The SHA-256 of `sc64menu.n64` is `b137beba7f43fdad46a2f2e44155cad9f1068f24356563f03123551648a977b6`. The distribution ZIP includes its internal checksum, manifest and release commit. The separate checksum file covers both the ZIP and complete source archive.

## Versioning convention

Stable releases start at **v1.0.0**. A compatible fix increments the patch number (for example **v1.0.1**). A compatible new feature increments the minor number (for example **v1.1.0**). A breaking change increments the major number. Prereleases of a feature may use **v1.1.0-beta.1** before **v1.1.0**.

- LNR uses `vMAJOR.MINOR.PATCH` with `-alpha.N`, `-beta.N` or `-rc.N` for prereleases. Development revisions may append `-rN` before the build variant.
- FULL includes integrated artwork and targets SummerCart64. LITE expects SD artwork. The SummerCart64 boot filename remains `sc64menu.n64`.
- Public releases use permanent tags and their own distribution archives. Temporary CI artifacts expire. For source with submodules and imported PNGs, download the named source archive attached to the release. Refer to [ARTWORK.md](ARTWORK.md) for provenance and build steps.
