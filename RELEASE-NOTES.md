# N64ever-LNR v1.0.0 · SummerCart64 FULL

**Primera versión estable · 17 de diciembre de 2026 · Jumper Pak y Expansion Pak**

[Descargar el menú para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-FULL-SC64.zip) · [Código fuente completo](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/SHA256SUMS.txt)

## Español

¡Pues ya tenemos la 1.0! 😄

Cuando empecé a trastear con N64ever, lo que quería era poder recorrer mi colección en el SummerCart64 sin tener que esperar a que volviesen a cargar las carátulas que acababa de ver. Y después de unos cuantos pantallazos azules, lo que más me ha sorprendido es lo bien que va la galería FULL **con el Jumper Pak de toda la vida y los 4 MB de serie**.

En mi Nintendo 64, si voy bajando de fila en fila, las carátulas ya están ahí cuando llego. Si dejo la cruceta pulsada y me salto unas cuantas filas, unas aparecen antes que otras, pero en un momento se llena la pantalla. Con el **Expansion Pak**, el menú vuela, literalmente. Me da la sensación de ir a **60 FPS estables** todo el rato. Es la sensación que tengo con el mando en la mano, sin haber usado un contador de FPS.

### ¿Qué hay de nuevo desde la beta.3?

- **Estrenamos salvapantallas.** Las cajas 3D pasan por arriba y por abajo. Por el centro van los cartuchos 3D en sentido contrario. ¡Se acabó aquello de que apareciese de repente la parte de atrás de una caja! Hay **722 cajas y 429 cartuchos 3D** para ir alternando. También veréis las tres filas detrás de los créditos.
- **Nuevo logo de N64ever-LNR.** Fijaos en el hueco que había justo debajo de «ever». ¡Parecía hecho a medida para las letras LNR! Podéis verlo en **Extra → Menu Information** y al encender la consola si activáis **Boot Splash**, ahora también con el Jumper Pak. Con el Expansion Pak, si tenéis activado **Custom Splash** y vuestra imagen se puede cargar, se seguirá viendo la vuestra.
- **Créditos.** He añadido mi nombre, PaPer-DJ / LaNaveRETRO, y el enlace al [fork](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR). Con la cruceta podéis seguir bajando para ver a todos los que han hecho posible este menú.

Para ver el salvapantallas sin esperar, activad **Screensaver** y mantened pulsados solo **L + R durante 1,5 segundos**. Soltadlos y pulsad un botón para volver. Si elegís un minuto de espera, el menú cuenta 60 segundos seguidos sin tocar el mando.

Con poca RAM se puede repetir alguna imagen. Con **Favorite Screensaver** activado y una lista de favoritos, cada fila usa únicamente las imágenes 3D de esos juegos. Si falta un tipo de imagen en toda la lista, su fila queda vacía. Si no hay ninguna imagen 3D compatible, el salvapantallas se queda inactivo. Sin favoritos se usa el catálogo completo.

### ¿Cómo hemos conseguido que quepa todo?

La presentación antigua cargaba una imagen de 640 × 480 y casi todo era fondo negro. Ahora pintamos el fondo y centramos el logo de 242 × 78. Solo con eso hemos pasado de 614.608 a 75.728 bytes, **526,25 KiB menos mientras se muestra el logo** respecto a la presentación anterior del Expansion Pak.

La parte fija del menú ocupa **596.952 bytes menos que en la beta.2**, unos **583 KiB** o un **34,3 %**. Aquí ya están incluidos el ahorro de 192 KiB en los datos de la galería y los 96 KiB que recuperamos al ordenar los favoritos en la propia lista. El ahorro temporal del logo va aparte.

Seguimos a **640 × 480** y las **3.160 imágenes originales** conservan su resolución y compresión. La galería da prioridad a las carátulas visibles y, cuando hay margen, prepara la fila superior y la inferior por si cambiáis de dirección.

### Cómo instalarla

1. Descargad [N64ever-LNR-v1.0.0-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-FULL-SC64.zip).
2. Con la consola apagada, sacad la microSD y guardad una copia de vuestro menú, la carpeta `menu/` y las partidas.
3. Descomprimid el ZIP y sustituid **solo `sc64menu.n64`** en la raíz de la tarjeta. Dejad la carpeta `menu/` tal cual.
4. Expulsad la microSD de forma segura, volved a colocarla en el SummerCart64 y encended la consola.

En **Menu Information** veréis `v0.1.1-beta.4-r1-FULL`. Es el identificador de la compilación que probé en la consola y que he publicado tal cual como **v1.0.0 estable**. Si ya tenéis esa compilación, estáis al día. Si venís de la beta.3 pública, sí hay novedades.

Para volver atrás, restaurad la copia del menú o descargad la [beta.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3). Esta edición FULL es para SummerCart64. Por su tamaño, evitad usarla en un EverDrive-64 X-Series.

## English

**N64ever-LNR 1.0 is our first stable SummerCart64 FULL release.** I started working on this fork because I wanted to scroll back through my collection without waiting for covers I’d just seen. The biggest surprise was how well it worked with the original **4 MB and a Jumper Pak**. On my N64, the covers were already there when I moved one row at a time. Hold the D-pad down to skip ahead and they fill in quickly. With an **Expansion Pak**, scrolling felt like a steady 60 FPS. That’s my impression from playing with the menu, without a frame counter.

### What changed since beta.3?

- **Three-row screensaver.** 3D boxes scroll across the top and bottom while 3D cartridges move the other way in the middle. It picks from **722 boxes and 429 cartridges**. The same animation plays behind the credits. Flat artwork, back covers and logos remain available in the regular menu.
- **Matching boot and credits logo.** Turn on **Boot Splash** to see N64ever-LNR when the console starts, now on 4 MB too. On 8 MB, an enabled, readable custom PNG still takes priority.
- **Credits.** **Extra → Menu Information** now includes PaPer-DJ / LaNaveRETRO and the repository address. Scroll down for the original contributors and libraries.

With **Screensaver** enabled, hold only **L + R for 1.5 seconds** to start it. Release both, then press a button to return. The one-minute setting waits for 60 uninterrupted seconds of inactivity. On low memory, pictures may repeat. With **Favorite Screensaver** enabled, a nonempty favorites list limits each row to matching 3D images. A missing type leaves its row empty and the saver stays inactive if there are no eligible images. An empty favorites list uses the full catalog.

The native 242 × 78 logo needs **526.25 KiB less temporary memory** than the old full-screen boot image on 8 MB. Separately, the menu’s fixed footprint is **596,952 bytes smaller than beta.2** (about 583 KiB, or 34.3%). The display remains 640 × 480. All 3,160 original artwork files retain their resolution and compression. The gallery prioritizes visible covers, then prepares the rows immediately above and below when time and RAM allow.

### Installation

1. Download [N64ever-LNR-v1.0.0-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-FULL-SC64.zip).
2. Power off, remove the microSD and back up your menu, `menu/` folder and saves.
3. Extract the ZIP and replace **only `sc64menu.n64`** in the root of the card. Keep the existing `menu/` folder.
4. Safely eject the card, reinsert it into SummerCart64 and switch on.

**Menu Information** shows `v0.1.1-beta.4-r1-FULL`, the ID of the hardware-tested build shipped unchanged as **v1.0.0 stable**. If you have that build, you’re up to date. To roll back, restore your backup or download [beta.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3). This FULL build is for SummerCart64 and is too large for EverDrive-64 X-Series.

## Verificación / Verification

`sc64menu.n64` · 48,693,248 bytes · SHA-256

`d27cc9d6a7f0af270845ec82278f4cafe033df0f51f7c05b00a0a860dafac025`

[Historial / Changelog](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.0.0/CHANGELOG.md) · [Pruebas y RAM / Tests and memory](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.0.0/BUILD-VERSIONS.md) · [Fuentes completas / Full source with artwork and libraries](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-source.tar.gz) · [Licencia / License](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.0.0/LICENSE.md)

Gracias a Bjerreman, Kunstbanause, NetworkFusion, Polprzewodnikowy, a la comunidad de libdragon y a todos los que habéis contribuido a estos proyectos. [Créditos y procedencia de las imágenes / Credits and artwork](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.0.0/ARTWORK.md).

**PaPer-DJ / LaNaveRETRO**
