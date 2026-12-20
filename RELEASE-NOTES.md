# N64ever-LNR v1.5.2 estable · SummerCart64

**La edición que cierra la serie 1.x.** Ahora podéis dejar la carpeta ROMS junto a Favoritos, recorrer las cajas de N64 y ver la ficha de un juego emulado antes de arrancarlo. Todo en el mismo menú FULL para Jumper Pak y Expansion Pak.

**[⬇ Descargar el menú FULL para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-FULL-SC64.zip)** · [Guía ilustrada](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/GUIA-1.5.2.md) · [Conversor musical para Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Conversor-Windows-x64.zip)

## Cómo actualizar

1. Apaga la consola y guarda una copia del menú anterior, la carpeta `menu` y tus partidas.
2. Descomprime el ZIP en el ordenador y sustituye **solo `sc64menu.n64`** en la raíz de la microSD. Conserva `/menu/config-lnr.ini` y tus carpetas. Hazlo también si tienes la beta.4.
3. Enciende la N64. En **Ajustes → Sistema y créditos → Información y créditos** verás **N64ever-LNR v1.5.2 ESTABLE**.

Hemos recompilado el menú con la identificación definitiva. Las funciones de la última beta y sus 2.778 recursos integrados se conservan. La huella del archivo ha cambiado.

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

Elige **Portada**, **Mix2**, **Wheel** o **No**. Se muestra una imagen cada vez. Para Portada y Mix2 sirve una imagen en `media` con el mismo nombre que la ROM. También se admiten `media/box2dfront`, `media/mix2` y `media/wheel`. La ficha consulta el `gamelist.xml` local e indica el emulador. En `Opcional/Ejemplo` tienes una muestra sin ROMs.

## Ajustes para cada pantalla

| Capacidad local del juego | Perfiles de pantalla |
|:---:|:---:|
| ![Ficha de GoldenEye](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/goldeneye.png) | ![Perfiles de vídeo](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.5.2/screenshots/v1.5.2/perfiles.png) |

- Guarda dos perfiles de pantalla. El menú distingue **480i** de **480i Suavizado** e incorpora iconos en Pantalla y tema.
- Los puertos de mando se agrupan a la izquierda. A la derecha van la memoria, la música, los efectos y la hora o los FPS del menú.
- La ficha de N64 indica el máximo de jugadores locales cuando se conoce para esa edición. Así se distingue de los mandos conectados.
- Frente a v1.4.0, las secciones estáticas del menú ocupan **16.192 bytes menos**. [Mediciones y entorno de compilación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/BUILD-VERSIONS.md#stable-152).

## Archivos y verificación

El ZIP FULL contiene el menú, una guía, el historial y tres carpetas. `docs` reúne las capturas y la documentación complementaria, `license` conserva los avisos y `Opcional` incluye el conversor de Windows, la fuente japonesa y el ejemplo. Los emuladores y juegos los aporta cada usuario.

- [Código fuente completo con dependencias y recursos](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-source.tar.gz) · [Cómo reproducir la compilación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/ARTWORK.md#reproduce-v152)
- [SHA-256 de las tres descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/SHA256SUMS.txt) · Las sumas de los archivos extraídos están en `docs/SHA256SUMS.txt`.
- **sc64menu.n64** · 45.875.200 bytes · SHA-256 `0d3d0f0050eb2d407f730069757659591441d8c2dc022a2589ecb08955d2a374`

## English

**v1.5.2 STABLE** closes the 1.x series. Back up your files, then replace only `sc64menu.n64` at the microSD root, even if you have beta.4. The rebuilt menu displays **N64ever-LNR v1.5.2 STABLE** under Settings → System and credits → Information and credits.

Pin folders or N64 galleries, browse emulator artwork and local metadata, search a collection, undo a move, save two display profiles and check supported local players on the game card. The same FULL build supports 4 MB and 8 MB. The Windows converter is included and available separately. [English quick start](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/GUIA-1.5.2.md#english) · [Project history](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/README.md#english)
