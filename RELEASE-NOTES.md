# N64ever-LNR v1.1.0 · SummerCart64 FULL

**Versión estable · 17 de diciembre de 2026 · Nintendo 64 con Jumper Pak o Expansion Pak**

[Descargar el menú para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.0/N64ever-LNR-v1.1.0-FULL-SC64.zip) · [Código fuente completo](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.0/N64ever-LNR-v1.1.0-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.0/SHA256SUMS.txt)

## Español

¡Como tengáis una tele de tubo por casa, tenéis que probar esto! 😄

Entrad en **Z → Ajustes de galería → Zoom de selección**, ponedlo en **Extragrande** y pasad de un juego a otro con la cruceta. Cuando veáis la caja en 3D ocupando ese pedazo de pantalla, pulsad **A**. Ahora sí que da gusto pararse a mirar la portada y leer la ficha del juego. En mi CRT **se ve de cojones**. Y lo que más me gusta es que he podido hacerlo tanto con el Expansion Pak como con el **Jumper Pak de toda la vida**, con los 4 MB de serie de la Nintendo 64.

### ¿Qué ha cambiado desde la 1.0?

- **Cajas 3D en la galería, portada frontal en la ficha y cartucho 2D al arrancar.** Es la nueva combinación por defecto. El zoom tiene cuatro tamaños y se desplaza hacia dentro al llegar a los bordes. De fábrica viene en Grande.
- **Una ficha que aprovecha la pantalla del CRT.** Ocupa 568 × 392 píxeles y tapa la galería. La portada dispone de hasta 272 × 296 y debajo sigue a la vista la guía de botones. Con la cruceta podéis pasar al siguiente juego sin cerrar la ficha.
- **¡Por fin en castellano!** Cambiad el idioma en **Z → Extra → Menu Settings → Language / Idioma**. Se guarda en la microSD. Las 445 descripciones de juegos siguen en inglés.
- **Estrenamos bienvenida.** Al encender la consola, las cajas y los cartuchos desfilan detrás del logo de N64ever-LNR hasta que toquéis el mando. La primera pulsación solo quita la presentación. Si aún no hay favoritos ni bibliotecas fijadas, veréis una guía en ambos idiomas. Ahí basta pulsar **A** para cambiar de idioma.
- **¡Y encima vibra el mando!** Al añadir un favorito notaréis dos toques cortitos. Al lanzar un juego, uno más largo. Hay cuatro ajustes de vibración para mandos y Rumble Pak compatibles. En Completa también se nota al recorrer el menú.
- **Botones con los colores del mando y más espacio entre las acciones.** La A y la B se leen en blanco. La fuente Pixel se queda en 16 puntos para el texto y 18 para la guía y los menús cortos. Classic sigue siendo la predeterminada.

### Cómo le sacamos partido a los 4 MB

Para exprimir los **640 × 480** de la N64 sin malgastar RAM, hemos afinado mucho qué carátulas merece la pena guardar y cuáles conviene ir cargando antes de que las pidáis. Ahí es donde se nota el trabajo que llevamos haciendo con la precarga (*prefetch*) desde las primeras betas.

Si veis 15 juegos en pantalla, el menú puede tener otras diez carátulas preparadas. Primero carga lo que tenéis delante y después da prioridad a la fila hacia la que os movéis. Si vais bajando y de repente volvéis hacia arriba, cambia la prioridad. Si mantenéis la cruceta pulsada, puede que pilléis alguna carátula cargando. En cuanto aflojáis el ritmo, se completa la fila enseguida.

Con el **Jumper Pak**, el menú guarda hasta 32 copias al tamaño al que se dibujan en la galería y usa el original al ampliar. Con el **Expansion Pak** puede conservar hasta 48 imágenes originales. Con este último el menú vuela, literalmente. Con el mando en la mano me da la sensación de ir a 60 FPS estables. Es la sensación que me da al navegar, sin haber usado un contador de FPS.

Las contraportadas, por mucho zoom que les metíamos, seguían siendo un borrón. Hemos quitado las 401 y el archivo del menú ocupa **4,5 MiB menos** que en la 1.0. Las **2.759 imágenes** que se quedan son idénticas a las de esa versión, sin reducir resolución ni volver a comprimirlas. El catálogo del salvapantallas también pasa de 15.804 a 5.759 bytes. Y, con todas las mejoras acumuladas desde la beta pública v0.1.1-beta.2, la parte fija del programa ocupa unos **546 KiB menos de RAM**.

[Qué ocupa cada cosa en RAM y cómo lo hemos comprobado](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.0/BUILD-VERSIONS.md#stable-110)

### Instalación y primera partida

1. Con la consola apagada, guardad una copia de `sc64menu.n64`, la carpeta `menu/` y vuestras partidas.
2. Descomprimid el ZIP y sustituid **solo `sc64menu.n64`** en la raíz de la microSD. Las carátulas ya van dentro.
3. Si empezáis de cero, pulsad **Z** en la bienvenida, entrad en la carpeta con **A**, mantened **B** sobre un juego y volved con **START**. Si tenéis una carpeta `Favorites` o `Favourites` en la raíz, también podéis importar sus juegos con **START** desde la bienvenida.

De fábrica están activados el logo de inicio, los efectos de sonido y el salvapantallas al minuto. El menú arranca en inglés, con Classic y vibración Normal. Se respetan los ajustes guardados compatibles. Si no veis el logo al actualizar, activad **Boot Splash** y desactivad **Custom Splash**.

**¿Por qué pone `v1.1.0-beta.4-FULL` en los créditos?** Porque es exactamente el archivo que he probado en la consola con ambos Pak. Si ya tenéis esa beta, ya tenéis el menú de la 1.1.0.

[Guía en castellano](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.0/GUIA-1.1.0.md) · [Versión anterior](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.0.0)

¡Gracias a Bjerreman por N64ever y a todos los que habéis hecho posible que estemos trasteando así con nuestra Nintendo 64 tantos años después!

**PaPer-DJ / LaNaveRETRO**

---

## English

I tested this build on a Nintendo 64 connected to a CRT, using a SummerCart64 with both the **4 MiB Jumper Pak setup** and the **8 MiB Expansion Pak**. If you have a tube TV handy, try **Z → Grid settings → Selection Zoom → Extra Large**, then press **A**. The box fills out as you move through the collection, and the front cover gets the whole left side of the game panel. It looks fantastic on my set.

### What's new since 1.0

- The default sequence is **3D box → front cover → 2D cartridge**. Choose from four zoom levels. Large is the default. The selection moves inward near screen edges.
- Inspect fills a **568 × 392** panel with room for artwork up to **272 × 296**. The D-pad switches games without closing the panel. The controller guide remains visible, with colored buttons and more room between labels.
- Switch between English and Spanish under **Z → Extra → Menu Settings → Language / Idioma**. Your choice is saved. The 445 game descriptions remain in English. Pixel now uses 16 pt for text and 18 pt for controls and short menus.
- The startup logo sits over moving 3D boxes and cartridges until you touch the controller. The first input dismisses the intro. New users see a bilingual guide with **A** to switch languages.
- Compatible controllers and Rumble Paks give different cues for navigation, favorites, launches and other actions. Choose Off, Subtle, Normal or Full.

### How the gallery keeps up

The gallery prioritizes the selected game and visible covers, then the next row in your direction of travel and the row behind. In a 5 × 3 layout it can prepare ten extra covers. Rapid scrolling may briefly show placeholders. The 4 MiB path keeps up to 32 display copies and uses the original for zoom. The 8 MiB path retains up to 48 native images. With the Expansion Pak it feels like a steady 60 FPS to me. I didn't record frame times.

Dropping 401 unreadable backs makes the menu **4.5 MiB smaller** than v1.0.0. All **2,759 remaining images** match the previous release byte for byte. The screensaver index shrank by 10,045 bytes. [Memory figures and tests](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.0/BUILD-VERSIONS.md#stable-110).

### Install or update

Power off, back up `sc64menu.n64`, `menu/` and your saves. Extract the FULL SC64 ZIP and replace **only `sc64menu.n64`** in the microSD root. Artwork is built in. Keep the existing menu folder.

On a fresh card, press **Z** on the welcome screen, open a folder with **A**, hold **B** on a game and press **START** to return. You can also import a detected `Favorites` or `Favourites` folder with START from the guide.

Fresh installs use English, Classic, Normal rumble, sound effects, Boot Splash and a one-minute screensaver. Supported saved settings take precedence. **Menu Information shows `v1.1.0-beta.4-FULL`** because the stable release ships the exact binary tested on both memory configurations.

[Complete source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.0/N64ever-LNR-v1.1.0-source.tar.gz) · [Changelog](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.0/CHANGELOG.md) · [Previous stable release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.0.0) · [Credits and licenses](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.0/ARTWORK.md)
