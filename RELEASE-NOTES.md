## N64ever-LNR v1.4.0 · Estable para SummerCart64

**[⬇ Descargar el menú FULL para 4 y 8 MB](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-FULL-SC64.zip)** · [Conversor Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-Conversor-Windows-x64.zip) · [Guía visual](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.4.0/GUIA-1.4.0.md) · [English](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.4.0/GUIA-1.4.0.md#english)

En mi tele de tubo, con el área de imagen al mínimo, aún se perdía un trocito del mando y el último dígito del reloj. Ahora cabe todo, hasta con los cuatro accesorios conectados. He probado la versión final en el CRT con **Jumper Pak y Expansion Pak**. Y si venís de la v1.3.0, probad dos cosas antes de arrancar vuestro primer juego. Poned el **entrelazado suavizado** y abrid una ficha con la nueva **Atkinson**.

| Favoritos · 5 × 3 | Perfect Dark · Ficha de juego |
| --- | --- |
| ![Favoritos y cuatro accesorios](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.4.0/screenshots/v1.4.0/cuatro-paks.png) | ![Ficha de Perfect Dark con Atkinson](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.4.0/screenshots/v1.4.0/perfect-dark.png) |

### Qué cambia desde la v1.3.0

- **Galería y mandos.** Puertos compactos, accesorios junto a cada número, logo de 100 × 26 y reloj o FPS en la esquina. El título se lee sin repetir la región. C arriba y abajo pasa páginas. C izquierda y derecha va a los extremos o salta entre letras según el orden.
- **Favoritos.** B recoge una caja, B cancela y A o START guardan la nueva posición. Desde la pestaña de una biblioteca, Z permite desfijarla sin borrar los juegos.
- **Fichas.** Atkinson a 17 puntos, compatibilidad de Rumble Pak y Controller Pak, requisitos de memoria bajo la sinopsis y máximo de jugadores locales cuando la edición está identificada. Se han contrastado 779 claves correspondientes a 338 títulos.
- **Vídeo.** Entrelazado original, suavizado y progresivo. PAL60 en consolas PAL. Probad con A y confirmad con START en cinco segundos. La calibración CRT permite desplazar y redimensionar la imagen.
- **Archivos y ajustes.** Tamaños visibles de partida, acciones directas con Z y preferencias propias en `/menu/config-lnr.ini`. La carga de juegos muestra los mandos, la fecha disponible y una imagen mayor.

| Salida de vídeo | Reloj, FPS o desactivado |
| --- | --- |
| ![Selector de vídeo](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.4.0/screenshots/v1.4.0/ntsc.png) | ![Indicador superior derecho](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.4.0/screenshots/v1.4.0/pantalla.png) |

*Vistas generadas en PC con el código y los recursos de la versión final. La hora, los FPS y los mandos son ejemplos.*

### Instalación y comprobación

Con la consola apagada, guardad una copia de vuestro menú, ajustes y partidas. Extraed el FULL y sustituid **solo `sc64menu.n64` en la raíz de la microSD**. Conservad la carpeta `menu`. En los créditos veréis **v1.4.0-beta.4-FULL** porque hemos conservado cada byte de la versión probada. Si ya tenéis esa beta, la actualización del menú está hecha.

**sc64menu.n64** · 45.858.816 bytes · SHA-256

`7039001944e36413359f5cf1f7e46717911d00185a768cec31799a35a769f6bd`

[Fuentes completas con recursos y dependencias](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-source.tar.gz) · [Huellas de las descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/SHA256SUMS.txt) · [Cómo reproducir el menú](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.4.0/ARTWORK.md#reproduce-v140)

## English

**[Download the stable FULL menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-FULL-SC64.zip)** · [Windows x64 converter](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-Conversor-Windows-x64.zip) · [Visual guide](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.4.0/GUIA-1.4.0.md#english)

The same binary passed CRT testing with the 4 MB Jumper Pak and the 8 MB Expansion Pak. This release adds smoothed interlacing, progressive output and a five-second video confirmation, CRT positioning, a larger Atkinson font, page and letter navigation, compact connected-device indicators and game cards with verified local player counts where available. B cancels a Favorites move, A or START saves. Unpin libraries with Z. Preferences now live in `/menu/config-lnr.ini`.

Power off, back up your previous menu and saves, and copy only `sc64menu.n64` to the microSD root. Credits retain **v1.4.0-beta.4-FULL** to preserve the tested bytes. Beta.4 users are already up to date. The converter is included in FULL and separately. For a reproducible build, use the [complete source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-source.tar.gz) with assets and dependencies.
