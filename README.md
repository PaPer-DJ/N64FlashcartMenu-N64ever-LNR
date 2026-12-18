# N64ever-LNR · LaNaveRETRO

![N64ever-LNR](screenshots/N64ever-LNR.png)

**v1.2.0 estable / stable · SummerCart64 FULL · Jumper Pak 4 MiB · Expansion Pak 8 MiB**

**[Descargar FULL SC64 / Download menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-FULL-SC64.zip)** · [Conversor / Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-Conversor-Windows-x64.zip) · [Fuentes completas / Full source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/SHA256SUMS.txt)

[English](#english) · [Guía paso a paso](GUIA-1.2.0.md) · [Notas de lanzamiento](RELEASE-NOTES.md) · [Cómo compilar](ARTWORK.md#reproduce-v120)

## Español

¡Ahora podéis ponerle vuestra propia banda sonora a la Nintendo 64 mientras elegís a qué jugar! En la galería pulsad **Z → L → Sonido y vibración → Música**. Desde Apagada, pulsad **A** una vez para escuchar **Andén de neón**, otra para pasar a **Órbita 64** y una tercera para darle paso a vuestra microSD. La cuarta apaga la música.

- **Dos temas originales integrados** que se repiten en bucle sin ocupar espacio adicional en la carpeta de música. El volumen, los efectos y la vibración se ajustan por separado.
- **LNR Music para Windows x64** convierte vuestros MP3 y WAV a WAV64. Arrastrad las canciones al programa y copiad los resultados a `/menu/n64ever/music/`. El conversor va en el ZIP FULL y también se puede descargar por separado.
- **Nuevo panel con Z** en la galería y el explorador. Cambiad entre las acciones del juego o archivo, Colección y Ajustes. Ahora podéis comparar el arte de galería, ficha y lanzamiento antes de elegir.
- **Bibliotecas y audio**. La primera visita lee carpetas por tandas. Al volver se reutiliza el catálogo de la sesión. La carga de imágenes cede tiempo al audio cuando hace falta.
- **Galería JAP**. Pequeño + Cuadrado mantiene las 5 × 3 casillas en Favoritos y bibliotecas. Las cajas japonesas verticales en tamaño Pequeño también recuperan la tercera fila. Se conservan las 2.759 imágenes y las 445 fichas bilingües.

**Instalación.** Con la consola apagada, guardad una copia de vuestro menú, la carpeta `menu` y las partidas. Sustituid únicamente **`sc64menu.n64` en la raíz de la microSD**. El conversor se queda en el PC. La música viene apagada en una instalación limpia.

He probado el menú en Nintendo 64 real con **Jumper Pak y Expansion Pak**, y también el conversor en Windows. Los dos archivos conservan sus identificadores originales porque son exactamente los que he probado. Si ya tenéis esa beta.4, la ROM es la misma.

| Z → L · Ajustes | Sonido y vibración |
|:---:|:---:|
| ![Panel de ajustes](screenshots/v1.2.0/settings-es.png) | ![Andén de neón integrada](screenshots/v1.2.0/music-es.png) |

*Vistas previas en PC a partir del código del menú. El texto y el acabado gráfico son aproximados.*

### De la primera carpeta a la partida

Pulsad un botón para salir del arranque animado. Si la colección está vacía, **A** cambia el idioma y **Z** abre el explorador. Entrad en la carpeta con **A**, mantened **B** sobre un juego y volved a Favoritos con **START**. En la galería, **A** abre la ficha y **START** arranca directamente. Dentro de la ficha, **A** inicia el juego y **B** vuelve.

| Al abrir la ficha | Medio segundo después |
|:---:|:---:|
| [![Caja 3D de GoldenEye 007, fuente Classic](screenshots/v1.1.2/Classic-1-box3d.png)](screenshots/v1.1.2/Classic-1-box3d.png) | [![Portada y sinopsis de GoldenEye 007, fuente Classic](screenshots/v1.1.2/Classic-2-front.png)](screenshots/v1.1.2/Classic-2-front.png) |

*Vistas previas en PC con Classic. También podéis ver [la caja](screenshots/v1.1.2/Atkinson-1-box3d.png) y [la portada](screenshots/v1.1.2/Atkinson-2-front.png) con Atkinson. Referencia de la v1.1.2.*


En un CRT, probad **Galería y carátulas → Zoom de selección → Extragrande**. Para comparar Classic y Atkinson, id a **Idioma y texto → Fuente**. Con 4 MiB se usan copias ajustadas al tamaño de la casilla y el original para la selección. Los 8 MiB permiten mantener más originales y adelantar más filas. La edición FULL está preparada para SummerCart64.

## English

Open **Z → L → Sound and rumble → Music** in the gallery. From Off, press **A** to cycle through Andén de neón (96 s loop), Órbita 64 (30 s loop), SD music and Off. Both built-in tracks work without external files. Music volume, effects and rumble are independent.

- Drop MP3 or WAV files into **LNR Music for Windows x64**. Put the resulting WAV64 files directly in `/menu/n64ever/music/`. The converter is bundled with FULL and available separately. Direct MP3 playback is supported.
- The Z panel groups contextual actions, Collection and Settings. Preview gallery, details and launch artwork. Folder scans run incrementally and reuse the catalog on return. Cover loading yields to audio.
- Small Square and small Japanese portrait boxes fit **5 × 3** across Favorites and libraries. All 2,759 gallery images and 445 bilingual records are retained.

**Installation.** Power off and back up your previous menu, settings and saves. Replace only **`sc64menu.n64` at the microSD root**. Keep the existing menu folder. The converter runs on your PC. Music defaults to Off.

PaPer-DJ tested the menu on real N64 hardware with both memory configurations and the converter on Windows. The displayed build labels below identify the exact tested binaries shipped in this stable release.

| Z → L · Settings | Sound and rumble |
|:---:|:---:|
| ![Settings panel](screenshots/v1.2.0/settings-en.png) | ![Built-in music loop](screenshots/v1.2.0/music-en.png) |

*PC previews driven by menu code. Font rendering and graphics are approximate.*

On a fresh card, press A at the welcome screen to switch language. Press Z to browse, A to enter a folder, hold B on a game to add it to Favorites and press START to return. From the gallery press A for the game card or START to launch directly. [Full instructions](GUIA-1.2.0.md#english).

| Archivo / File | Identificador visible / Displayed build | SHA-256 |
| --- | --- | --- |
| `sc64menu.n64` | `v1.2.0-beta.4-FULL` | `193bffc66eaf8fec26cb64d7a9e3a256f7cbbe088fb07304e7feddbfd4e421ce` |
| `LNR-Music.exe` | `1.2.0 beta 3` | `b27fc57f0bae78a0e435bb983767c50f21af7d48897acc038cbef55e47fbbe0f` |

## Código y documentación / Source and documentation

- [Release notes (ES/EN)](RELEASE-NOTES.md) · [Changelog](CHANGELOG.md) · [Build history and RAM figures](BUILD-VERSIONS.md)
- [Complete corresponding source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/SHA256SUMS.txt) · [Build instructions and artwork provenance](ARTWORK.md)
- [Original N64ever documentation](README-N64ever.md) · [N64FlashcartMenu documentation](README-upstream.md) · [v1.0.0 gallery screenshots](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v1.0.0/screenshots)
- [Verified builds](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/workflows/release-n64ever-stable.yml) · [Issues](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues) · [Previous stable release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.2)

The named source archive includes the artwork and pinned dependencies omitted from the automatic GitHub source snapshots.

## Créditos / Credits

Original [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by NetworkFusion, Polprzewodnikowy and contributors (V0.3.2). N64ever by Bjerreman and contributors. Base fork [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork). Artwork input [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2). [N64ever-LNR](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR) by PaPer-DJ / LaNaveRETRO (2026). Thanks to the libdragon community and all contributors.

Classic uses Firple by negset. Atkinson uses a menu adaptation of Atkinson Hyperlegible Bold by Braille Institute of America, with 59 supplemental Firple glyphs. [Font licenses and credits](ARTWORK.md#fonts).

Software is licensed under GNU AGPL-3.0 ([LICENSE.md](LICENSE.md), [NOTICE](NOTICE)). Artwork and other third-party materials retain their respective rights and licenses. See [ARTWORK.md](ARTWORK.md) and the original documentation. No commercial game ROMs are distributed. This software is provided without warranty.
