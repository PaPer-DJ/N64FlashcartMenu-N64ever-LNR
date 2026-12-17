# N64ever-LNR v1.1.1 · SummerCart64 FULL

**Versión estable · 17 de diciembre de 2026 · Nintendo 64 con Jumper Pak o Expansion Pak**

**[Descargar el menú para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-FULL-SC64.zip)** · [Guía de uso](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.1/GUIA-1.1.1.md) · [Código fuente](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/SHA256SUMS.txt) · [English](#english)

## Español

¡Menudo cambio ha pegado el menú con el **Jumper Pak**! 😄

La prueba que más ganas tenía de hacer era llenar la galería de carátulas, entrar en Ajustes y cambiar de fuente una y otra vez. En la 1.1.0, al volver de Pixel a Classic, me llevé un buen pantallazo azul. Esta vez he podido alternar entre las dos todas las veces que he querido y, al volver a la galería, ahí seguían mis juegos con sus carátulas.

Y lo que más me ha sorprendido es lo rápido que se mueve **todo el menú con los 4 MB de serie**. Si tenéis el SummerCart64, probad a bajar unas filas y a subir de golpe. ¡Ya veréis la diferencia!

### ¿De dónde ha salido tanta RAM?

- **Classic se ve igual.** Mantiene el tamaño, el contorno y el dibujo exacto de los 339 caracteres que conservamos. Al ajustar el repertorio, la reserva para cargarla baja de 774,6 a **64,7 KiB**.
- **Atkinson Hyperlegible Bold sustituye a Pixel.** En mi tele se lee muchísimo mejor. Probadla en **Z → Extra → Ajustes del menú → Fuente**. Si teníais Pixel guardada, ya arrancaréis con Atkinson. Classic sigue siendo la predeterminada.
- **Las dos juntas ocupan 114,9 KiB en datos de fuente.** Ahorramos unos **660 KiB** frente a tener cargada la antigua Classic. El menú las prepara al arrancar. Al alternar entre ellas conserva las carátulas en memoria.

### Qué se nota al jugar con cada Pak

| | Jumper Pak · 4 MB | Expansion Pak · 8 MB |
|---|---|---|
| Filas que puede dejar preparadas | Hasta 2 arriba y 2 abajo | Hasta 3 arriba y 3 abajo |
| Capacidad de la caché de la galería | Hasta 40 imágenes al tamaño de la casilla | Hasta 56 imágenes originales |
| Al pulsar A para ver la ficha | Puede verse la caja 3D un instante mientras llega la portada | Normalmente aparece la portada directamente |

Primero se carga el juego seleccionado y se completan los huecos visibles. Después el menú aprovecha la RAM disponible para preparar las filas cercanas, empezando por la dirección en la que os movéis. Si vais a toda pastilla, alguna carátula puede terminar de aparecer al parar.

**Con el Expansion Pak el menú vuela.** Donde más lo noto es en la suavidad del zoom y al recorrer muchas carátulas seguidas. Con el mando en la mano, las animaciones me dan esa sensación de pasar de 30 a 60 FPS al poner la expansión. Es mi impresión en consola, sin contador de FPS.

Las **2.759 imágenes** siguen siendo idénticas a las de la 1.1.0. El archivo del menú ocupa **576 KiB menos**. [Cifras y pruebas de la versión](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.1/BUILD-VERSIONS.md#stable-111).

### Actualizar

1. Con la consola apagada, guardad una copia de `sc64menu.n64`, la carpeta `menu/` y vuestras partidas.
2. Descomprimid el [ZIP FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-FULL-SC64.zip) y copiad **solo `sc64menu.n64`** a la raíz de la microSD. Conservad las carpetas que ya tengáis.
3. En **Extra → Información del menú** veréis `v1.1.1-beta.1-FULL`. He publicado exactamente el archivo que probé en mi Nintendo 64 con ambos Paks. Si ya tenéis esa beta, estáis al día.

**Para nombres en japonés**, el ZIP incluye la Classic completa anterior en `Opcional/Classic-JP.font64`. Recomiendo usarla con Expansion Pak. La [guía](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.1/GUIA-1.1.1.md#nombres-en-japonés) explica cómo activarla y volver a las fuentes ligeras.

¡Gracias a Bjerreman, a los autores de N64FlashcartMenu y a todos los que estáis probando el menú en vuestras consolas!

**PaPer-DJ / LaNaveRETRO**

## English

**[Download the SummerCart64 FULL ZIP](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-FULL-SC64.zip)** · [Complete source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/SHA256SUMS.txt)

I tested this build on my Nintendo 64 with both memory configurations. The whole menu feels much quicker with the standard **4 MB**. I could switch fonts repeatedly with a populated gallery and return to my covers without the blue screen I had seen in 1.1.0. The **Expansion Pak** still gives the smoothest zoom and fast scrolling. The 30 vs 60 FPS comparison is how the animations felt to me. I didn't record frame rates.

- **Classic** preserves the exact metrics and pixels of all 339 retained characters. **Atkinson Hyperlegible Bold** replaces Pixel and picks up its saved preference. New installs use Classic. Choose **Z → Extra → Menu Settings → Font**.
- Both built-in font buffers together take 114.9 KiB, saving about **660 KiB** over the previous Classic buffer alone. Switching reuses the loaded fonts and keeps the cover cache.
- The gallery prioritizes selected and visible games. With enough memory it can prepare two rows on each side on 4 MB, or three on 8 MB. The cache holds up to 40 display-sized images or 56 originals respectively. On 4 MB you may see the 3D box briefly as Inspect opens. On 8 MB the front cover usually appears straight away.
- All 2,759 images match 1.1.0 byte for byte. The menu file is 576 KiB smaller. The previous full Classic is included as an optional font for Japanese filenames. See `LEEME.txt` for instructions.

Power off, back up your menu, settings and saves, then replace **only `sc64menu.n64`** in the microSD root. **Menu Information** still shows `v1.1.1-beta.1-FULL` because this stable release ships the exact binary tested on hardware. If you're already running that build, you're up to date. This FULL package targets SummerCart64.

[Source and credits](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v1.1.1) · [Report a problem](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues) · [Previous stable release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.0)
