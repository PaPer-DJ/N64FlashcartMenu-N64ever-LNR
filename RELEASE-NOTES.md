# N64ever-LNR v1.5.2 estable · SummerCart64

**[⬇ Descargar el menú FULL v1.5.2 · R1 con manuales](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-FULL-SC64-Docs-R1.zip)** · [Conversor para Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Conversor-Windows-x64.zip)

[Guía rápida · 8 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Guia-Rapida.pdf) · [Manual de usuario · 52 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Manual-de-Usuario.pdf) · [LEEME en texto](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/LEEME-README.txt) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/SHA256SUMS-R1.txt)

**21 de diciembre de 2026 · Revisión documental R1.** Si ya ves **v1.5.2 ESTABLE** en la consola, puedes dejar la microSD como está. El menú es idéntico al del 20 de diciembre. Puedes descargar las guías por separado o llevarte el ZIP completo para consultarlo todo sin conexión.

- **Para empezar**, abre `LEEME-README.txt` o sigue la guía rápida desde la instalación hasta tu primera partida.
- **Para profundizar**, el manual a todo color incluye 24 capítulos, un índice por tareas, capturas y enlaces a los recursos del proyecto.
- **Para ampliar una pantalla**, descomprime el ZIP y abre `Docs/Galeria.html` en tu navegador. Hay 80 capturas organizadas por sección.

## Cómo instalar o actualizar desde una versión anterior

1. Apaga la consola y guarda una copia del menú anterior, la carpeta `menu` y tus partidas.
2. Descomprime el ZIP en el ordenador y sustituye **solo `sc64menu.n64`** en la raíz de la microSD. Conserva `/menu/config-lnr.ini` y tus carpetas. Hazlo también si tienes la beta.4.
3. Enciende la N64. En **Ajustes → Sistema y créditos → Información y créditos** verás **N64ever-LNR v1.5.2 ESTABLE**.

La compilación estable que cierra la serie 1.x conserva las funciones de la última beta y sus 2.778 recursos integrados. En R1 solo cambia la presentación de la descarga.

## Elige cómo quieres ver cada carpeta

| Guía para empezar | Fijar una carpeta como pestaña |
|:---:|:---:|
| ![Cómo añadir una colección](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/anadir.png) | ![Menú de Archivos](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/fijar-carpeta.png) |

- **Z sobre una carpeta** permite fijarla como pestaña del explorador o como galería de N64. Puedes tener hasta ocho carpetas fijadas. La guía **+ Biblioteca** desaparece al crear la primera biblioteca.
- Las ayudas de cada opción explican cómo añadir o quitar los juegos de una carpeta de Favoritos y gestionar archivos. El filtro de ocultos incluye nombres que empiezan por punto.
- **Buscar juego**, **Sorpréndeme**, accesos rápidos, orden temporal A-Z y deshacer el último movimiento de Favoritos. Puedes revisar rutas y guardar una copia de ajustes, favoritos y bibliotecas. Sigue guardando aparte las partidas.

## Tus sistemas emulados

| Portada | Mix2 | Wheel |
|:---:|:---:|:---:|
| ![Portada](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/portada.png) | ![Mix2](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/mix2.png) | ![Wheel](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/wheel.png) |

Elige **Portada**, **Mix2**, **Wheel** o **No**. Se muestra una imagen cada vez. Para Portada y Mix2 sirve una imagen en `media` con el mismo nombre que la ROM. También se admiten `media/box2dfront`, `media/mix2` y `media/wheel`. La ficha consulta el `gamelist.xml` local e indica el emulador. En `Extras/Ejemplo-EmulationStation` tienes una muestra sin ROMs.

## Ajustes para cada pantalla

| Capacidad local del juego | Perfiles de pantalla |
|:---:|:---:|
| ![Ficha de GoldenEye](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/goldeneye.png) | ![Perfiles de vídeo](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/perfiles.png) |

- Guarda dos perfiles de pantalla. El menú distingue **480i** de **480i Suavizado** e incorpora iconos en Pantalla y tema.
- Los puertos de mando se agrupan a la izquierda. A la derecha van la memoria, la música, los efectos y la hora o los FPS del menú.
- La ficha de N64 indica el máximo de jugadores locales cuando se conoce para esa edición. Así se distingue de los mandos conectados.
- Frente a v1.4.0, las secciones estáticas del menú ocupan **16.192 bytes menos**. [Mediciones y entorno de compilación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/BUILD-VERSIONS.md#stable-152).

## Archivos y verificación

En la raíz encontrarás el menú, el LEEME y la guía rápida. `Docs` reúne el manual, la galería, el historial y las sumas internas. `Tools` incluye el conversor de Windows con sus fuentes y `Extras` la fuente japonesa y el ejemplo de medios. Consulta `Licenses/CREDITOS.txt` para localizar los avisos originales, las licencias y la procedencia de los recursos. Los juegos y los emuladores los aporta cada usuario.

- [Código fuente completo con dependencias y recursos](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-source.tar.gz) · [Cómo reproducir la compilación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/ARTWORK.md#reproduce-v152)
- [SHA-256 de la edición R1 y las descargas complementarias](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/SHA256SUMS-R1.txt) · Las sumas de los archivos extraídos están en `Docs/SHA256SUMS.txt`.
- **sc64menu.n64** · 45.875.200 bytes · SHA-256 `0d3d0f0050eb2d407f730069757659591441d8c2dc022a2589ecb08955d2a374`

El ZIP del 20 de diciembre y sus sumas siguen disponibles como histórico para conservar los enlaces anteriores. Para una instalación nueva elige **FULL Docs R1**.

## English

**[Download FULL Docs R1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-FULL-SC64-Docs-R1.zip)** · [Quick guide](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Guia-Rapida.pdf) · [User manual](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Manual-de-Usuario.pdf) · [English instructions in the README](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/LEEME-README.txt)

The 21 December documentation update keeps the original v1.5.2 menu byte for byte. If you already have the stable build, keep your current installation. The illustrated PDFs are in Spanish. The text guide includes an English section.

**v1.5.2 STABLE** closes the 1.x series. Back up your files, then replace only `sc64menu.n64` at the microSD root, even if you have beta.4. The stable menu displays **N64ever-LNR v1.5.2 STABLE** under Settings → System and credits → Information and credits.

Pin folders or N64 galleries, browse emulator artwork and local metadata, search a collection, undo a move, save two display profiles and check supported local players on the game card. The same FULL build supports 4 MB and 8 MB. The Windows converter is included and available separately. [English quick start](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/GUIA-1.5.2.md#english) · [Project history](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/README.md#english)
