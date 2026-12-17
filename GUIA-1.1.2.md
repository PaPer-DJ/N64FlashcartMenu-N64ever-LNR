# N64ever-LNR v1.1.2 · Guía para SummerCart64

**LaNaveRETRO / PaPer-DJ · 17 de diciembre de 2026**

## Preparar la tarjeta

1. Descargad el [ZIP FULL de SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-FULL-SC64.zip). Esta edición está pensada para el SummerCart64. Por su tamaño, evitad usarla con un EverDrive-64 X-Series.
2. Apagad la consola. Guardad una copia de vuestro `sc64menu.n64`, la carpeta `menu/` y las partidas.
3. Copiad únicamente `sc64menu.n64` del ZIP a la raíz de la microSD. Conservad las carpetas que tengáis en la tarjeta. Las 2.759 imágenes vienen dentro del menú.
4. Expulsad la tarjeta de forma segura, ponedla en el SummerCart64 y encended la consola.

En **Extra → Información del menú** veréis `v1.1.2-beta.1-FULL`. Es la compilación probada en consola y publicada sin cambios como v1.1.2. Si ya tenéis esa beta, podéis seguir jugando con ella.

## Acabo de encender la consola, ¿y ahora qué?

Dejad el mando en la mesa y veréis las cajas 3D pasando por arriba y por abajo del logo. Por el centro van los cartuchos en sentido contrario. La presentación se queda hasta que pulséis un botón o mováis la cruceta o el stick. Esa primera pulsación solo quita la presentación, incluso si mantenéis START.

Si ya tenéis favoritos, aparecerá vuestra galería. Si aún no hay favoritos ni bibliotecas fijadas, aparecerá una pequeña guía en castellano e inglés. En esa pantalla, pulsad **A** para cambiar los menús a castellano.

### Añadir un juego

1. Pulsad **Z** para abrir el explorador. Entrad con **A** en la carpeta donde tengáis vuestros juegos.
2. Situaos encima del juego. Mantened pulsado **B** y soltadlo para añadirlo a Favoritos. Una pulsación breve de B vuelve a la carpeta anterior.
3. Pulsad **START** para volver a la galería. Abrid la ficha con **A** o lanzad el juego directamente con **START**.

Si ya tenéis juegos en `/Favorites/` o `/Favourites/`, la bienvenida ofrece importarlos con **START**. Para elegirlos uno a uno, pulsad **Z**. Si queréis mantener una carpeta como biblioteca aparte, seleccionadla en el explorador y usad **Z → Fijar como biblioteca**. En la galería podéis pasar a las bibliotecas con **R**.

### Cambiar de idioma después de la bienvenida

Desde la galería con juegos, abrid **Z → Extra → Menu Settings → Language / Idioma** y pulsad **A**. En castellano lo encontraréis en **Z → Extra → Ajustes del menú**. Si estáis en la bienvenida, Z abre el explorador y otra pulsación de Z abre sus opciones. El idioma queda guardado en la microSD. Las 445 sinopsis integradas se muestran en el idioma seleccionado.

## Elegir una fuente

En **Z → Extra → Ajustes del menú → Fuente**, pulsad **A** para alternar entre **Classic** y **Atkinson**. La selección se guarda. Classic viene de serie. Si antes teníais Pixel, veréis Atkinson. Para comparar, probad la última línea de Ajustes o abrid con A la ficha de un juego que tenga una descripción larga.

Si veis **Personalizada (SD)**, el menú ha encontrado una fuente en `menu/custom.font64`. Con la consola apagada, guardad ese archivo en otro lugar y volved a encenderla para recuperar las dos opciones. Si falta memoria al preparar Atkinson, el menú conserva Classic.

### Nombres en japonés

Las dos fuentes ligeras incluyen los caracteres latinos del menú, las tildes, la ñ y los símbolos de los controles. Si tenéis títulos en japonés, podéis recuperar la cobertura de la Classic de la 1.1.0. Para esta opción recomiendo **Expansion Pak** por el consumo de memoria.

1. Apagad la consola y guardad una copia de `menu/custom.font64` si ya existe.
2. Copiad `Opcional/Classic-JP.font64` del ZIP a la carpeta `menu` de la microSD y cambiad el nombre de la copia a `custom.font64`.
3. Al arrancar, la fuente de la tarjeta tendrá prioridad. Para volver a las dos ligeras, retirad la copia de `menu/custom.font64` con la consola apagada.

## Las tres vistas y el zoom

La combinación de fábrica es caja en 3D para elegir, portada frontal para leer la ficha y cartucho 2D al empezar a jugar. Si un juego carece de una imagen concreta, el menú busca otra disponible. Las preferencias de cada juego tienen prioridad sobre la selección general. Las antiguas contraportadas salen del selector y las preferencias individuales que las usaban pasan a heredar el ajuste general.

En **Z → Ajustes de galería → Zoom de selección** pulsad A para alternar entre Normal, Medio, Grande y Extragrande. La imagen se desplaza hacia dentro al llegar a los bordes. Para ver cómo queda en una tele de tubo, probad Extragrande en una esquina y abrid la ficha con A.

| Dentro de la ficha | Acción |
|---|---|
| Cruceta | Pasar de un juego a otro |
| C arriba o abajo | Desplazar una descripción personalizada larga |
| Z | Abrir las opciones del juego |
| A | Jugar |
| B | Volver a la galería |

## Un vistazo a la nueva ficha

Probad a pulsar **A** sobre *GoldenEye 007*. Lo primero que veréis es la misma caja que acabáis de seleccionar. La sinopsis de la aventura de Bond se ve desde el primer momento. Medio segundo después aparece la portada si está lista. ¡A ver quién se acuerda de la regla de oro para las partidas a cuatro!

- El título va arriba, centrado y en amarillo. Puede crecer un 25 % cuando cabe. Los títulos largos conservan el tamaño normal. El nombre del archivo sigue en la galería para distinguir las distintas versiones.
- A la izquierda se mantienen los 272 × 296 píxeles para la imagen, con sus proporciones originales. A la derecha, el texto se centra con el encabezado. Los textos largos se desplazan con **C arriba/abajo** y muestran el progreso.
- Abajo tenéis **desarrollo, género, región, tamaño de la ROM, lanzamiento y vídeo**. Las etiquetas azules y la línea separadora ayudan a encontrar cada dato. El marco de colores y la guía de botones se conservan.
- El catálogo contiene 445 fichas en inglés y castellano. Hay además textos específicos para *Master Quest* y *Smash Remix*. Seleccionad el idioma en **Z → Extra → Ajustes del menú**.

## Cómo funciona el cambio de imagen

Con los ajustes iniciales veréis **caja 3D → portada frontal**. El menú respeta la selección global y la de cada juego. Si habéis elegido la misma imagen para las dos vistas, la carátula se mantiene fija.

El menú mide 500 ms desde el primer dibujo de la imagen de galería. La primera actualización de pantalla tras ese plazo muestra la imagen de la ficha si está lista. Si tarda más, se conserva la anterior mientras esté disponible. Si abrís una ficha sin imagen de galería disponible, se usa la imagen de detalle en cuanto se puede. La transición reutiliza la caché existente.

La cruceta pasa a otra ficha sin repetir la espera. **B** vuelve a la galería, **A** o **START** lanzan el juego y **Z** abre el menú. Podéis usarlos incluso durante el primer medio segundo.

## De dónde salen los datos

La ficha usa el título del catálogo y recurre al nombre de archivo sin extensión ni etiquetas de región cuando falta. Una modificación con el código de su juego base puede heredar su título. Podéis darle un nombre propio en un JSON asociado al archivo. Las dos ediciones especiales citadas arriba se reconocen por el nombre del archivo.

La región y el formato de vídeo se deducen del código del juego. Elegir otra región para la portada solo afecta a la ilustración. El formato indicado corresponde al juego aunque forcéis otro modo de salida en la consola. La fecha pertenece al mercado de referencia del catálogo. En castellano, las fechas completas se muestran como día/mes/año. Si solo se conoce el año veréis el año. El guion indica que el dato falta. En prototipos y otros formatos, edición o plataforma pueden ocupar el lugar de género o tamaño.

El tamaño corresponde al archivo abierto, sin recorrerlo entero. Las sinopsis en castellano son adaptaciones breves para leerlas en pantalla. El catálogo original carece de campos separados de jugadores y distribuidora.

### Personalizar una ficha

Activad **Usar archivos propios**. Para una ROM de código NGEE se puede crear `menu/n64ever/gameconfigs/NGEE.meta.ini` con los datos que queráis cambiar. El ejemplo deja el resto de la ficha intacto.

~~~ini
[meta]
genre_es=Disparos
genre_en=FPS
description_es=La presa, una PP7 y cuatro mandos para el multijugador.
description_en=The dam, a PP7 and four controllers for multiplayer.
~~~

También se admiten `title`, `developer`, `release_us`, `release_eu` y `release_jp`. Las claves comunes `description` y `genre` sirven para los dos idiomas si falta la clave del idioma seleccionado.

Para sustituir los campos inferiores podéis usar `menu/n64ever/gameconfigs/<nombre sin extensión>.json` con hasta seis pares. Una etiqueta de título como `Title` o `Título` sube al encabezado y cuenta dentro de ese límite. La descripción de ese JSON, si existe, tiene prioridad. Usad etiquetas breves.

~~~json
{"fields":[{"label":"Jugadores","value":"1-4"},{"label":"Editora","value":"Nintendo"}]}
~~~

## Precarga de carátulas

Al moveros por la galería, primero se cargan la selección y los huecos visibles. Después se preparan hasta dos filas a cada lado con 4 MB o tres con 8 MB. Si avanzáis varias páginas de golpe, dadle un instante para completar las carátulas.

## Vibración

En **Extra → Ajustes del menú → Vibración**, elegid qué acciones queréis sentir en un mando compatible. También funciona con los efectos de sonido apagados.

| Ajuste | Cuándo vibra |
|---|---|
| No / Off | Se desactiva la vibración del menú. |
| Suave / Subtle | Favoritos, lanzamiento de juegos y errores. |
| Normal | Añade las carpetas, las fichas, los ajustes y el regreso al menú anterior. |
| Completa / Full | Añade el movimiento del cursor, con una pausa mínima de 150 ms entre avisos de movimiento. |

Al añadir un favorito notaréis dos toques cortos y, al lanzar un juego, uno más largo. El menú apaga el motor al ceder el control al juego. La intensidad que notéis depende del motor y del receptor.

## Ajustes de fábrica

| Opción | Primer arranque sin configuración |
|---|---|
| Idioma | Inglés |
| Fuente | Classic |
| Efectos de sonido | Activados |
| Música de fondo | Desactivada |
| Logo de inicio | Activado |
| Inicio personalizado | Desactivado |
| Salvapantallas | Activado al minuto |
| Vibración | Normal |
| Zoom de selección | Grande |

Si actualizáis desde la 1.0, la 1.1.0 o la 1.1.1, se mantienen los valores compatibles de `/menu/config.ini`. La antigua combinación de imágenes de fábrica se actualiza al nuevo orden. Podéis cambiar los ajustes sin borrar la carpeta `menu/`.

- **Quiero ver la presentación integrada.** Activad Logo de inicio y desactivad Inicio personalizado. Con Expansion Pak y un `/menu/n64ever/splash.png` válido, el inicio personalizado conserva la imagen de la tarjeta durante el arranque. Con Jumper Pak se usa el logo integrado. El arranque directo de una ROM conserva la prioridad.
- **Quiero ver el salvapantallas sin esperar.** En la galería, con el salvapantallas activado, mantened solo L + R durante 1,5 segundos. El temporizador cuenta desde la última acción. La opción Solo favoritos limita las imágenes a las que tengan esos juegos. Puede quedar una fila vacía si falta ese tipo de imagen 3D.
- **Quiero volver a la 1.1.1.** Apagad la consola y restaurad el menú y la configuración que guardasteis. También podéis descargar la [versión anterior](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.1).

Si encontráis algún problema, [contadme qué ha pasado](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues) y qué Pak, fuente y tamaño de zoom llevabais. Una foto del CRT y los pasos para reproducirlo ayudan muchísimo.

## English

Open a card with **A**. A single centered title sits above the artwork and synopsis. The lower rows show developer, genre, region, ROM file size, release date and video standard. Changing the cover region leaves the ROM information intact. Unknown data appears as a dash. File-specific JSON fields and localized INI overrides are supported.

The first frame uses the available gallery image. At 500 ms, the next frame switches to your configured detail image if ready. Later loads keep the existing image when available. Change cards with the D-pad without restarting the timer. **B** returns, **A** or **START** launches, **Z** opens the menu and **C up/down** scrolls longer descriptions. This version was tested with both the Jumper Pak and the Expansion Pak.

## Mediciones / Measurements

| Concepto | v1.1.1 | v1.1.2 |
|---|---:|---:|
| sc64menu.n64 (bytes) | 43 384 832 | 43 483 136 |
| descriptions.bin (bytes) | 80 794 | 184 289 |
| Inicio de código / Text start | 0x80000400 | 0x80000400 |
| Fin de BSS / BSS end | 0x80120A08 | 0x8011DA48 |

La ROM crece **96 KiB** y la huella estática en RAM baja **12.224 bytes**. Los títulos se mantienen accesibles en memoria. Al abrir cada ficha se lee de la ROM el registro del idioma activo en el búfer de 1 KiB ya existente. Los 2.759 recursos gráficos de juegos permanecen idénticos, al igual que las fuentes y el audio.

The linked static footprint shrinks by 12,224 bytes and the menu file grows by 96 KiB. These are binary comparisons. Peak runtime RAM and frame rates on hardware remain unmeasured. See `HOST-TESTS.txt` in the FULL ZIP. The images under `screenshots/v1.1.2` in the ZIP are host reference renders. RDP sampling, the background and CRT output may differ.
