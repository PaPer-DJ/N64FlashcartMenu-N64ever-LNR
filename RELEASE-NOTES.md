# N64ever-LNR v0.1.1-beta.3 · SummerCart64 FULL

**Tercera beta pública · 17 de diciembre de 2026 · Jumper Pak y Expansion Pak**

[Descargar el menú FULL para SC64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip) · [Código fuente completo](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/SHA256SUMS.txt)

## Español

Si os soy sincero, lo que más me ha sorprendido de esta beta es lo bien que va con el **Jumper Pak**. En las primeras pruebas encendía la Nintendo 64 y, antes de llegar al menú, me encontraba con un precioso pantallazo azul. 😅

Ahora voy bajando tranquilamente por la lista de juegos y, cuando llego a la siguiente fila, ¡ya tengo ahí todas las carátulas! Si dejo la cruceta pulsada y me recorro media colección de golpe, unas aparecen antes que otras, pero cargan rapidísimo. **Y todo esto con los 4 MB de RAM de serie.**

¿Y con el **Expansion Pak**? El menú vuela, literalmente. Las carátulas cargan enseguida y va todo tan fluido que tengo la sensación de estar navegando a **60 FPS estables** en todo momento.

### ¿Cómo hemos conseguido que carguen tan rápido?

Imaginad que tenéis cinco juegos por fila y tres filas en pantalla. Vosotros veis **15 carátulas**, pero el menú puede tener **25 preparadas**. Mientras os decidís por un juego, aprovecha para cargar las cinco de la fila de abajo y las cinco de arriba.

El menú empieza por la fila hacia la que os movéis. Si saltáis varias páginas, se centra en el juego seleccionado y en los que veis en pantalla. Cuando queda poca RAM, recorta la precarga. Así, si tenéis la vista de tres filas, **ya no os quedáis con dos** al bajar y volver a subir.

- **Con Jumper Pak** guardamos hasta 32 carátulas al tamaño que ocupan en la galería. Al seleccionar un juego o ampliar la imagen, usamos la original.
- **Con Expansion Pak** podemos conservar hasta 48 imágenes originales. Antes, al alcanzar ese límite, se paraba la precarga. Ahora aprovechamos el espacio de las que ya quedan lejos para ir cargando las siguientes.

Y sí, vuelve el cartuchito gris de fondo. Usamos una sola copia para todos los huecos. Si tenéis carátulas personalizadas en la microSD, se cargan al entrar en pantalla siempre que quede memoria suficiente.

### ¿Dónde se nos iba la RAM?

Una de las cosas que más me llamó la atención fue lo que pasaba al ordenar los favoritos de la A a la Z. Aunque tuvieseis diez juegos, el menú reservaba sitio para una segunda lista de **2.048**. Pues bien, ordenándolos en la propia lista nos hemos ahorrado **96 KiB** de golpe.

| Qué hemos cambiado | RAM que hemos recuperado |
|---|---:|
| En la tabla de la galería hemos pasado de 116 a 20 bytes por juego. Hay 2.048 posiciones. | **192 KiB** |
| La versión de SummerCart64 reservaba 128 KiB para una función del EverDrive-64 X-Series. Hemos dejado esa reserva en 8 KiB. | **120 KiB** |
| Hemos eliminado la segunda lista que se usaba para ordenar los favoritos. | **96 KiB** |
| El explorador y la galería aprovechan la misma zona de memoria porque la usan en momentos distintos. | **32 KiB** |

¿Y para qué íbamos a tener en RAM las **445 descripciones** si solo leemos una cada vez? Ahora, al pulsar **A**, el menú lee directamente de la ROM el texto del juego elegido. Si tenéis fichas personalizadas, siguen teniendo prioridad.

En total, hemos reducido un **34,4 %** la cantidad de RAM que el menú ocupa de forma fija. Son **598.720 bytes menos que en la beta.2**, casi **585 KiB**. Para que os hagáis una idea, ese ahorro equivale a algo más del 14 % de toda la RAM de una Nintendo 64 de serie.

Y lo mejor es que **no hemos tenido que tocar las carátulas**. Seguimos a **640 × 480**, con las **3.160 imágenes originales** de la versión FULL, entre ellas 765 portadas frontales. No hemos bajado su resolución ni las hemos vuelto a comprimir.

### ¿Qué más hemos arreglado?

- **Los dos pantallazos azules al arrancar.** Con el Jumper Pak entráis directamente al menú. Si volvéis a poner el Expansion Pak, se respeta vuestra configuración de la pantalla de inicio. También hemos dejado de reservar memoria para las rutas de juegos que ni siquiera estaban en la lista.
- **Los tirones al movernos por los menús.** Algunas carátulas se descomprimían una y otra vez, incluso con una ventana abierta por encima. Ahora reutilizamos lo que ya está cargado y al pulsar **Z** se pausa la carga de la galería.
- **Favoritos e historial.** Leemos las listas por partes y conservamos el archivo anterior hasta que el nuevo se ha guardado correctamente. Seguís teniendo hasta 2.048 favoritos y 64 entradas de historial.
- **El salvapantallas.** ¡Por fin puedo bajar por la lista con la cruceta sin que me salte a mitad de camino! Si lo ponéis a un minuto, los **60 segundos** empiezan a contar al dejar de tocar el mando. También cuenta la actividad del stick y de los demás mandos conectados. Si queréis verlo al momento, activadlo en los ajustes y mantened solo **L + R durante 1,5 segundos** en el mismo mando. Soltadlos y pulsad cualquier botón para volver. Todas las imágenes del salvapantallas salen del propio menú.

### Cómo instalarla

Si ya tenéis la **r7**, estáis al día. El archivo `sc64menu.n64` es idéntico y por eso seguiréis viendo `v0.1.1-beta.3-r7-FULL` en los créditos.

1. Descargad el [ZIP de la beta.3 FULL para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip).
2. Con la consola apagada, sacad la microSD y haced una copia de `sc64menu.n64`, de la carpeta `menu/` y de vuestras partidas.
3. Descomprimid el ZIP y sustituid **solo** `sc64menu.n64` en la raíz de la microSD. Las carátulas ya vienen incluidas.
4. Expulsad la tarjeta de forma segura, volved a ponerla en el SummerCart64 y encended la consola. Para volver atrás, restaurad vuestra copia o descargad la [beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2).

Esta versión FULL está pensada para **SummerCart64**. Por su tamaño, evitad usarla en un EverDrive-64 X-Series.

Si la probáis, contadme qué tal os va, sobre todo los que seguís con el Jumper Pak. Me interesa saber cuántos juegos tenéis en favoritos y qué tal responde la galería al bajar varias filas de golpe y volver hacia arriba.

## English

What surprised me most about this beta was how well it ran with the **Jumper Pak**. In my first tests, I’d switch on the Nintendo 64 and get a lovely blue crash screen before I even made it to the menu.

Now I can scroll down one row at a time and the covers are already there when I get to them. If I hold the D-pad down and fly through half my collection, some covers pop in before others, but they catch up incredibly quickly. **That’s on a stock 4 MB Nintendo 64.**

And with the **Expansion Pak**? The menu absolutely flies. Covers load almost instantly and scrolling feels like a steady **60 FPS** from start to finish.

### How does the menu stay ahead of you?

Take a grid with five games per row and three rows on screen. You see 15 covers, but the menu can have **25 ready to go**. While you’re choosing a game, it loads the five covers below and the five above, starting in the direction you’re moving.

Jump several pages and the selected game and visible covers take priority. If RAM gets tight, the extra rows can wait. That fixes the issue where a three-row view would shrink to two rows and stay that way, even after scrolling back to the top.

- **Jumper Pak** keeps up to 32 covers at their on-screen size and uses the original image for selection and zoom.
- **Expansion Pak** keeps up to 48 original images. When the cache fills up, the menu can now replace distant covers and keep loading the next row.

The little grey cartridge is back, too. Every empty slot shares one copy. Custom images from the microSD load when their games come into view and memory allows.

### Where did all that RAM go?

Here’s my favorite example. Sorting ten favorites used to require setting aside enough room for a second list of 2,048 games. Sorting the existing list in place saved **96 KiB** all by itself.

| What changed | RAM saved |
|---|---:|
| Each of the 2,048 gallery records now takes 20 bytes instead of 116. | **192 KiB** |
| The SummerCart64 build reduced a buffer for an EverDrive-64 X-Series feature from 128 KiB to 8 KiB. | **120 KiB** |
| Sorting favorites no longer needs a second list. | **96 KiB** |
| File copying and gallery loading share a buffer because they use it at different times. | **32 KiB** |

The 445 game descriptions live in the menu ROM. Press **A** and the menu reads just the one you want. Custom descriptions still take priority.

Across all changes, the menu’s fixed memory footprint is **598,720 bytes smaller than in beta.2**. That’s nearly **585 KiB**, a **34.4% reduction**, equivalent to just over 14% of the RAM in a stock Nintendo 64.

We kept the **640 × 480** output and all **3,160 original FULL artwork files**, including 765 front covers, at their original resolution and compression.

### What else did we fix?

- **Two startup crashes.** Jumper Pak systems skip the splash screen. Your preference is still there if you switch back to an Expansion Pak. Empty favorites and history slots no longer allocate file paths.
- **Sluggish menus.** Some covers were being decompressed every frame, even behind an open menu. The gallery now reuses loaded images and pauses loading when you press **Z**.
- **Favorites and history.** The menu reads lists in chunks and keeps the previous file safe during a save. The limits remain 2,048 favorites and 64 history entries.
- **Screensaver.** Set it to one minute and the 60-second countdown starts when you release the controls. Holding the D-pad, moving the stick or pressing buttons on any connected controller resets it. With the saver enabled, hold only **L + R for 1.5 seconds** on one controller to start it. Release both and press any button to return. All screensaver artwork comes from the menu ROM.

### Installation

Already running **r7**? You’re up to date. The menu file is identical, so the credits still show `v0.1.1-beta.3-r7-FULL`.

1. Download the [beta.3 FULL ZIP for SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v0.1.1-beta.3/N64ever-LNR-v0.1.1-beta.3-FULL-SC64.zip).
2. Power off, remove the microSD card and back up `sc64menu.n64`, your `menu/` folder and your saves.
3. Extract the ZIP and replace **only** `sc64menu.n64` in the microSD root. Artwork is included.
4. Safely eject the card, reinsert it into SummerCart64 and power on. To roll back, restore your backup or download [beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2).

This FULL build is for **SummerCart64**. Its size makes it unsuitable for EverDrive-64 X-Series.

If you try it, especially with a Jumper Pak, let me know how many favorites you have and how the menu feels when you scroll down several rows and head straight back up.

## Verificación / Verification

`sc64menu.n64` · 48,693,248 bytes · SHA-256

```text
b137beba7f43fdad46a2f2e44155cad9f1068f24356563f03123551648a977b6
```

[Historial técnico / Changelog](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/main/CHANGELOG.md) · [Pruebas / Test coverage](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/main/BUILD-VERSIONS.md) · [Créditos y licencias / Credits and licenses](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/main/ARTWORK.md)

N64ever-LNR by PaPer-DJ / LaNaveRETRO, based on Kunstbanause’s N64ever fork, N64ever and N64FlashcartMenu. Software under GNU AGPL-3.0. Third-party artwork and trademarks remain the property of their respective owners. No commercial games are included.
