**[Descargar FULL SC64 / Download menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-FULL-SC64.zip)** · [Conversor / Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-Conversor-Windows-x64.zip) · [Fuentes completas / Full source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/SHA256SUMS.txt)

## Español

¡Ahora podéis ponerle vuestra propia banda sonora a la Nintendo 64 mientras elegís a qué jugar! En la galería pulsad **Z → L → Sonido y vibración → Música**. Desde Apagada, pulsad **A** una vez para escuchar **Andén de neón**, otra para pasar a **Órbita 64** y una tercera para darle paso a vuestra microSD. La cuarta apaga la música.

- **Dos temas originales integrados** que se repiten en bucle sin ocupar espacio adicional en la carpeta de música. El volumen, los efectos y la vibración se ajustan por separado.
- **LNR Music para Windows x64** convierte vuestros MP3 y WAV a WAV64. Arrastrad las canciones al programa y copiad los resultados a `/menu/n64ever/music/`. El conversor va en el ZIP FULL y también se puede descargar por separado.
- **Nuevo panel con Z** en la galería y el explorador. Cambiad entre las acciones del juego o archivo, Colección y Ajustes. Ahora podéis comparar el arte de galería, ficha y lanzamiento antes de elegir.
- **Bibliotecas y audio**. La primera visita lee carpetas por tandas. Al volver se reutiliza el catálogo de la sesión. La carga de imágenes cede tiempo al audio cuando hace falta.
- **Galería JAP**. Pequeño + Cuadrado mantiene las 5 × 3 casillas en Favoritos y bibliotecas. Las cajas japonesas verticales en tamaño Pequeño también recuperan la tercera fila. Se conservan las 2.759 imágenes y las 445 fichas bilingües.

**Instalación.** Con la consola apagada, guardad una copia de vuestro menú, la carpeta `menu` y las partidas. Sustituid únicamente **`sc64menu.n64` en la raíz de la microSD**. El conversor se queda en el PC. La música viene apagada en una instalación limpia.

He probado el menú en Nintendo 64 real con **Jumper Pak y Expansion Pak**, y también el conversor en Windows. Los dos archivos conservan sus identificadores originales porque son exactamente los que he probado. Si ya tenéis esa beta.4, la ROM es la misma.

## English

Open **Z → L → Sound and rumble → Music** in the gallery. From Off, press **A** to cycle through Andén de neón (96 s loop), Órbita 64 (30 s loop), SD music and Off. Both built-in tracks work without external files. Music volume, effects and rumble are independent.

- Drop MP3 or WAV files into **LNR Music for Windows x64**. Put the resulting WAV64 files directly in `/menu/n64ever/music/`. The converter is bundled with FULL and available separately. Direct MP3 playback is supported.
- The Z panel groups contextual actions, Collection and Settings. Preview gallery, details and launch artwork. Folder scans run incrementally and reuse the catalog on return. Cover loading yields to audio.
- Small Square and small Japanese portrait boxes fit **5 × 3** across Favorites and libraries. All 2,759 gallery images and 445 bilingual records are retained.

**Installation.** Power off and back up your previous menu, settings and saves. Replace only **`sc64menu.n64` at the microSD root**. Keep the existing menu folder. The converter runs on your PC. Music defaults to Off.

PaPer-DJ tested the menu on real N64 hardware with both memory configurations and the converter on Windows. The displayed build labels below identify the exact tested binaries shipped in this stable release.

| Archivo / File | Identificador visible / Displayed build | SHA-256 |
| --- | --- | --- |
| `sc64menu.n64` | `v1.2.0-beta.4-FULL` | `193bffc66eaf8fec26cb64d7a9e3a256f7cbbe088fb07304e7feddbfd4e421ce` |
| `LNR-Music.exe` | `1.2.0 beta 3` | `b27fc57f0bae78a0e435bb983767c50f21af7d48897acc038cbef55e47fbbe0f` |

[Guía / User guide](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.2.0/GUIA-1.2.0.md) · [Compilación / Build](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.2.0/ARTWORK.md#reproduce-v120) · [v1.1.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.2)

Usad el archivo **-source.tar.gz** para compilar con las dependencias y las imágenes. / Use the named **-source.tar.gz** asset for dependencies and artwork.
