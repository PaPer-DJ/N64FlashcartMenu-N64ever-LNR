# N64ever-LNR · LaNaveRETRO

![N64ever-LNR](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.1.2/screenshots/N64ever-LNR.png)

**v1.1.2 estable / stable · SummerCart64 FULL · Jumper Pak 4 MB · Expansion Pak 8 MB**

**[Descargar / Download FULL SC64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-FULL-SC64.zip)** · [English](#english) · [Guía de uso](GUIA-1.1.2.md) · [Novedades / Release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.2) · [Source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-source.tar.gz)

## ¡Las 445 fichas de juegos ya están en castellano!

Si tenéis un **SummerCart64**, probad a pulsar **A** sobre *GoldenEye 007*. La caja que habéis seleccionado se queda en pantalla medio segundo y da paso a la portada. Mientras tanto, ya podéis leer la sinopsis, pasar al siguiente juego o darle otra vez a **A** para jugar. ¡Y eso de prohibir a Oddjob en las partidas a cuatro seguro que a más de uno le suena! 😄

| Al abrir la ficha | Medio segundo después |
|:---:|:---:|
| [![Caja 3D de GoldenEye 007, fuente Classic](screenshots/v1.1.2/Classic-1-box3d.png)](screenshots/v1.1.2/Classic-1-box3d.png) | [![Portada y sinopsis de GoldenEye 007, fuente Classic](screenshots/v1.1.2/Classic-2-front.png)](screenshots/v1.1.2/Classic-2-front.png) |

*Vistas previas en PC con Classic. También podéis ver [la caja](screenshots/v1.1.2/Atkinson-1-box3d.png) y [la portada](screenshots/v1.1.2/Atkinson-2-front.png) con Atkinson. Las capturas de consola están más abajo.*

Ahora el nombre del juego va una sola vez, arriba y en amarillo. Debajo de la imagen y la sinopsis tenéis el estudio, el género, la región, el tamaño, el lanzamiento y el formato de vídeo. El nombre del archivo se mantiene en la galería para distinguir las versiones. Las sinopsis siguen el idioma del menú. *Master Quest* y *Smash Remix* también tienen sus propios textos.

He probado esta versión en la Nintendo 64 con **Jumper Pak y Expansion Pak**. Va de lujo con los dos. Con el de serie, cada KiB cuenta. Al cargar solo la ficha que estáis leyendo hemos conseguido ahorrar **12.224 bytes de RAM estática** respecto a la v1.1.1.

Y si tenéis la consola conectada a una **tele de tubo**, entrad en **Z → Ajustes de galería → Zoom de selección**, elegid **Extragrande** y pulsad **A** sobre vuestro juego favorito. Entre la caja 3D, la portada a lo grande y la ficha aprovechando la pantalla, en mi CRT se ve de cojones. 😄

### Dos fuentes y unos 660 KiB de RAM recuperados

Todo empezó con un pantallazo azul al pasar de Pixel a Classic con el Jumper Pak. Al revisar qué se estaba cargando, vimos que **solo la antigua Classic necesitaba casi 775 KiB**. ¡En una consola con 4 MB!

Ahora Classic mantiene el tamaño y el dibujo exacto de los 339 caracteres que hemos conservado. Y **Atkinson Hyperlegible Bold** sustituye a Pixel. A mí me gusta muchísimo más cómo se lee, sobre todo en Ajustes y en las fichas. Probad las dos en **Z → Extra → Ajustes del menú → Fuente**.

Entre ambas reservan **114,9 KiB para los datos de las letras**. Se preparan al arrancar, así que al cambiar de una a otra se mantienen las carátulas en memoria. He repetido el cambio un montón de veces en la consola sin que volviera el pantallazo.

[Qué ha cambiado en la 1.1.2](RELEASE-NOTES.md#español) · [Mediciones y pruebas](BUILD-VERSIONS.md#stable-112) · [Fuente opcional para nombres japoneses](GUIA-1.1.2.md#nombres-en-japonés)

### Capturas de la consola

Mirad cómo queda el arranque con las cajas en 3D arriba y abajo y los cartuchos pasando por el centro. ¡A ver cuántos juegos reconocéis antes de pulsar un botón! 😄

| Arranque con Mario Kart 64 | Otra vuelta del salvapantallas |
| :---: | :---: |
| [![Logo de N64ever-LNR entre las cajas de Mario Kart 64 y otros juegos de Nintendo 64](screenshots/v1.1.0/inicio.webp)](screenshots/v1.1.0/inicio.webp) | [![El logo con otra selección de juegos, entre ellos Donkey Kong 64 y Yoshi’s Story](screenshots/v1.1.0/inicio-cajas.webp)](screenshots/v1.1.0/inicio-cajas.webp) |
| **Vuestro primer favorito** | **El explorador en castellano** |
| [![Guía en castellano e inglés para añadir el primer juego a Favoritos](screenshots/v1.1.0/bienvenida.webp)](screenshots/v1.1.0/bienvenida.webp) | [![Menú de carpetas del explorador con los botones del mando en color](screenshots/v1.1.0/explorador.webp)](screenshots/v1.1.0/explorador.webp) |

<p align="center">
  <strong>Ajustes en castellano</strong><br>
  <a href="screenshots/v1.1.0/ajustes.webp"><img src="screenshots/v1.1.0/ajustes.webp" alt="Ajustes de N64ever-LNR con la fuente Classic, vibración normal y el salvapantallas al minuto" width="480"></a>
</p>

Estas cinco capturas son de la v1.1.0 con Classic. Pulsad en cualquiera para verla a tamaño completo.

### Instalación en SummerCart64

1. Descargad [N64ever-LNR-v1.1.2-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-FULL-SC64.zip). Con la consola apagada, guardad una copia de `sc64menu.n64`, la carpeta `menu/` y vuestras partidas.
2. Descomprimid el ZIP y copiad **solo `sc64menu.n64`** a la raíz de la microSD. Si actualizáis, conservad la carpeta `menu/`. Las imágenes ya van integradas.
3. Expulsad la microSD de forma segura, ponedla en el SummerCart64 y encended la consola.

En los créditos veréis **`v1.1.2-beta.1-FULL`**. Es el archivo que he probado en la consola y lo he publicado tal cual como **v1.1.2 estable**. Si ya tenéis esa compilación, podéis seguir usándola.

### Del logo a vuestra primera partida

- **Al arrancar**, las cajas 3D pasan por arriba y por abajo y los cartuchos por el centro, detrás del logo de N64ever-LNR. Tocad el mando cuando queráis entrar. La primera pulsación solo quita la presentación.
- **Si aún no hay favoritos ni bibliotecas fijadas**, veréis la guía en castellano e inglés. Pulsad **A** para cambiar de idioma. Con **Z** abrís el explorador, con **A** entráis en la carpeta y manteniendo **B** sobre un juego lo añadís a Favoritos. Volved con **START**.
- **Si ya tenéis una colección**, podéis cambiar el idioma en **Z → Extra → Menu Settings → Language / Idioma**. La selección se guarda. Las sinopsis también cambian de idioma.

| En la galería | Qué hace |
|---|---|
| Cruceta | Selecciona un juego. Su caja 3D se amplía al deteneros. |
| A | Abre la ficha. Pasad de un juego a otro con la cruceta y desplazad los textos largos con C arriba o abajo. |
| A en la ficha / B | Arranca el juego mostrando el cartucho 2D / vuelve a la galería. |
| START | Lanza directamente el juego seleccionado. |
| Z → Ajustes de galería → Zoom de selección | Normal, Medio, Grande o Extragrande. Grande viene de serie. |
| Z → Extra → Ajustes del menú | Idioma, fuente, sonido, vibración, logo de inicio y salvapantallas. |
| L + R durante 1,5 segundos | Activa el salvapantallas si está habilitado. Mantened solo esos dos botones. |

### Para disfrutarlo en un CRT

**La ficha.** El panel ocupa 568 × 392 píxeles. La galería queda oculta mientras consultáis el juego y la portada dispone de hasta 272 × 296 píxeles. La guía de abajo sigue a la vista. Los botones tienen los colores del mando y ya hay sitio de sobra entre A y B con ambas fuentes.

**El mando.** Si tenéis un Rumble Pak o un mando compatible, probad a entrar en una carpeta, añadir un favorito y lanzar un juego. Cada acción se siente distinta. En **Vibración** podéis elegir entre No, Suave, Normal y Completa. En Completa vibra hasta al mover el cursor.

**El primer arranque.** El menú viene en inglés y con la fuente Classic. De serie tendréis efectos de sonido y logo de inicio activados, música de fondo apagada, vibración Normal y salvapantallas al minuto. Si teníais Pixel guardada, veréis Atkinson al arrancar. Si venís de otra versión, se conservan los ajustes compatibles. Para ver la presentación integrada, activad **Boot Splash** y desactivad **Custom Splash**.

### ¿Y con el Expansion Pak?

Ahí **el menú vuela**. Con los 4 MB de serie hemos recortado muchísimo la diferencia al entrar y salir de los menús. Donde más sigo notando los 8 MB es en la suavidad del zoom y al recorrer un montón de juegos sin tener que esperar a que aparezcan las carátulas.

| Galería | Jumper Pak · 4 MB | Expansion Pak · 8 MB |
|---|---|---|
| Imágenes en caché | Hasta 40 copias al tamaño de la casilla | Hasta 56 originales |
| Precarga máxima | 2 filas arriba y 2 abajo | 3 filas arriba y 3 abajo |
| Al abrir la ficha con A | Imagen de galería durante 0,5 s y luego la de la ficha cuando esté lista | La misma transición de 0,5 s |

Por ejemplo, si tenéis **cinco juegos por fila y tres filas a la vista**, estáis viendo 15 carátulas. Mientras elegís, el menú puede preparar **otras 20 con el Jumper Pak** o **30 con el Expansion Pak**. Primero completa lo que se ve. Luego carga las filas más cercanas, empezando por la dirección en la que vais. Si cambiáis de sentido, cambia la prioridad. La cantidad real depende del espacio disponible y del tamaño de cada imagen.

Con 4 MB se guarda una copia de cada caja al tamaño al que se dibuja y se recupera el original para el zoom. Con 8 MB se pueden mantener más originales listos para usarlos. Si mantenéis pulsada la cruceta para saltaros varias páginas, algunas imágenes pueden terminar de aparecer al parar.

Las **2.759 imágenes** siguen idénticas a las de la 1.1.0, con 765 portadas, 722 cajas 3D, 428 cartuchos 2D, 429 cartuchos 3D y 415 logotipos. El catálogo bilingüe aumenta el tamaño del menú **96 KiB** respecto a la v1.1.1. Las fuentes y el audio se conservan intactos. [Cómo lo hemos comprobado](BUILD-VERSIONS.md#stable-112).

[Guía de uso y ajustes](GUIA-1.1.2.md) · [Versión anterior](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.1) · [Contadme qué tal os va](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues)

---

## English

**N64ever-LNR** is LaNaveRETRO's fork of N64ever for Nintendo 64. I tested this FULL build on a SummerCart64 with a Jumper Pak and an Expansion Pak. My favorite way to show it off is on a CRT. Set **Z → Grid settings → Selection Zoom → Extra Large**, pick a 3D box, then press **A**. The front cover gets room to breathe and the controller guide stays in view.

[See all five console screenshots](#capturas-de-la-consola), with the animated startup screen, the bilingual welcome guide, the file browser and the settings menu.

### Install and play

1. Download [N64ever-LNR-v1.1.2-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-FULL-SC64.zip). Power off and back up `sc64menu.n64`, the `menu/` folder and your saves.
2. Replace **only `sc64menu.n64`** in the microSD root. Artwork is built in. Safely eject the card and put it back in your SummerCart64.
3. Touch the controller to dismiss the animated logo. If you have no favorites or pinned libraries, the bilingual guide lets you switch language with **A**. Press **Z** to browse, **A** to open a folder, hold **B** on a game to add it, then press **START** to return. You can also import a detected `Favorites` or `Favourites` folder with START from the guide.
4. In the gallery, **A** opens Inspect. Move between games with the D-pad. **B** goes back, **A** starts the game and **START** launches directly from the gallery.

Use **Z → Extra → Menu Settings** to choose English or Spanish, Classic or Atkinson, sound effects, Boot Splash, rumble and the screensaver. Fresh installs start in English with Classic, sound effects and the built-in intro on, music off, Normal rumble and a one-minute idle timer. Saved preferences take priority. To try the built-in intro, turn Boot Splash on and Custom Splash off. Hold **L + R** alone for 1.5 seconds to show the enabled screensaver.

### What's new in 1.1.2

- All 445 catalog entries now have English and Spanish synopses. The redesigned Inspect view shows a single centered title, large cover, developer, genre, region, ROM file size, release date and video standard. Two special editions have separate descriptions. Use C up/down to scroll longer descriptions.
- With both memory configurations the selected gallery image stays visible for 500 ms before the detail image replaces it when ready. You can play, go back or change games immediately. Switching games within Inspect skips the timer.
- The linked program uses **12,224 fewer bytes of static RAM** than v1.1.1. The menu file grows by 96 KiB. All 2,759 images, both fonts and audio match v1.1.1 byte for byte.
- [Classic preview](screenshots/v1.1.2/Classic-2-front.png) · [Atkinson preview](screenshots/v1.1.2/Atkinson-2-front.png) · Both are PC renders using the menu assets.

### Jumper Pak and Expansion Pak

The entire menu feels much faster on 4 MB. Gallery animations and long runs through my collection still feel smoother on 8 MB. These are impressions from my console. See the [build and test report](BUILD-VERSIONS.md#stable-112) for the measured figures.

The grid fills the selection and visible gaps first, then the nearest rows in both directions. The current direction wins ties. A **Jumper Pak** can keep up to 40 display-sized copies and prepare two rows on each side. The selected game uses the original for zoom. An **Expansion Pak** can hold up to 56 original images and prepare three rows on each side. Available memory and layout determine the actual count.

Both built-in fonts fit in 114.9 KiB and stay in memory. For Japanese filenames you can install the optional full Classic on an Expansion Pak. Back up any existing `menu/custom.font64` and copy `Opcional/Classic-JP.font64` under that name. Remove the override while powered off to restore the bundled fonts.

**Menu Information shows `v1.1.2-beta.1-FULL`** because the stable release ships the exact menu tested on hardware. If you already have that build, you're up to date. This FULL package targets SummerCart64. It's too large for the EverDrive-64 X-Series.

## Código y documentación / Source and documentation

- [Release notes (ES/EN)](RELEASE-NOTES.md) · [Changelog](CHANGELOG.md) · [Build history and RAM figures](BUILD-VERSIONS.md)
- [Complete corresponding source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/SHA256SUMS.txt) · [Build instructions and artwork provenance](ARTWORK.md)
- [Original N64ever documentation](README-N64ever.md) · [N64FlashcartMenu documentation](README-upstream.md) · [v1.0.0 gallery screenshots](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v1.0.0/screenshots)
- [Verified builds](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/workflows/release-n64ever-stable.yml) · [Issues](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues) · [Previous stable release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.1)

The named source archive includes the artwork and pinned dependencies omitted from the automatic GitHub source snapshots.

## Créditos / Credits

Original [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by NetworkFusion, Polprzewodnikowy and contributors (V0.3.2). N64ever by Bjerreman and contributors. Base fork [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork). Artwork input [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2). [N64ever-LNR](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR) by PaPer-DJ / LaNaveRETRO (2026). Thanks to the libdragon community and all contributors.

Classic uses Firple by negset. Atkinson uses a menu adaptation of Atkinson Hyperlegible Bold by Braille Institute of America, with 59 supplemental Firple glyphs. [Font licenses and credits](ARTWORK.md#fonts).

Software is licensed under GNU AGPL-3.0 ([LICENSE.md](LICENSE.md), [NOTICE](NOTICE)). Artwork and other third-party materials retain their respective rights and licenses. See [ARTWORK.md](ARTWORK.md) and the original documentation. No commercial game ROMs are distributed. This software is provided without warranty.
