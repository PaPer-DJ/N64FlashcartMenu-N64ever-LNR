# N64ever-LNR v1.1.0 · Guía para SummerCart64

**LaNaveRETRO / PaPer-DJ · 17 de diciembre de 2026**

## Preparar la tarjeta

1. Descargad el [ZIP FULL de SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.0/N64ever-LNR-v1.1.0-FULL-SC64.zip). Esta edición está pensada para el SummerCart64. Por su tamaño, evitad usarla con un EverDrive-64 X-Series.
2. Apagad la consola. Guardad una copia de vuestro `sc64menu.n64`, la carpeta `menu/` y las partidas.
3. Copiad únicamente `sc64menu.n64` del ZIP a la raíz de la microSD. Conservad las carpetas que tengáis en la tarjeta. Las 2.759 imágenes vienen dentro del menú.
4. Expulsad la tarjeta de forma segura, ponedla en el SummerCart64 y encended la consola.

En **Extra → Información del menú** veréis `v1.1.0-beta.4-FULL`. Es la compilación probada en consola y publicada sin cambios como v1.1.0. Si ya tenéis esa beta, podéis seguir jugando con ella.

## Acabo de encender la consola, ¿y ahora qué?

Dejad el mando en la mesa y veréis las cajas 3D pasando por arriba y por abajo del logo. Por el centro van los cartuchos en sentido contrario. La presentación se queda hasta que pulséis un botón o mováis la cruceta o el stick. Esa primera pulsación solo quita la presentación, incluso si mantenéis START.

Si ya tenéis favoritos, aparecerá vuestra galería. Si aún no hay favoritos ni bibliotecas fijadas, aparecerá una pequeña guía en castellano e inglés. En esa pantalla, pulsad **A** para cambiar los menús a castellano.

### Añadir un juego

1. Pulsad **Z** para abrir el explorador. Entrad con **A** en la carpeta donde tengáis vuestros juegos.
2. Situaos encima del juego. Mantened pulsado **B** y soltadlo para añadirlo a Favoritos. Una pulsación breve de B vuelve a la carpeta anterior.
3. Pulsad **START** para volver a la galería. Abrid la ficha con **A** o lanzad el juego directamente con **START**.

Si ya tenéis juegos en `/Favorites/` o `/Favourites/`, la bienvenida ofrece importarlos con **START**. Para elegirlos uno a uno, pulsad **Z**. Si queréis mantener una carpeta como biblioteca aparte, seleccionadla en el explorador y usad **Z → Fijar como biblioteca**. En la galería podéis pasar a las bibliotecas con **R**.

### Cambiar de idioma después de la bienvenida

Desde la galería con juegos, abrid **Z → Extra → Menu Settings → Language / Idioma** y pulsad **A**. En castellano lo encontraréis en **Z → Extra → Ajustes del menú**. Si estáis en la bienvenida, Z abre el explorador y otra pulsación de Z abre sus opciones. El idioma queda guardado en la microSD. Las 445 descripciones de juegos integradas siguen en inglés.

## Las tres vistas y el zoom

La nueva combinación es caja en 3D para elegir, portada frontal para leer la ficha y cartucho 2D al empezar a jugar. Si un juego carece de una imagen concreta, el menú busca otra disponible. Las preferencias de cada juego tienen prioridad sobre la selección general. Las antiguas contraportadas salen del selector y las preferencias individuales que las usaban pasan a heredar el ajuste general.

En **Z → Ajustes de galería → Zoom de selección** pulsad A para alternar entre Normal, Medio, Grande y Extragrande. La imagen se desplaza hacia dentro al llegar a los bordes. Para ver cómo queda en una tele de tubo, probad Extragrande en una esquina y abrid la ficha con A.

| Dentro de la ficha | Acción |
|---|---|
| Cruceta | Pasar de un juego a otro |
| C arriba o abajo | Desplazar una descripción personalizada larga |
| Z | Abrir las opciones del juego |
| A | Jugar |
| B | Volver a la galería |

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

Si actualizáis desde la 1.0, se mantienen los valores compatibles de `/menu/config.ini`. La antigua combinación de imágenes de fábrica se actualiza al nuevo orden. Podéis cambiar los ajustes sin borrar la carpeta `menu/`.

- **Quiero ver la presentación integrada.** Activad Logo de inicio y desactivad Inicio personalizado. Con Expansion Pak y un `/menu/n64ever/splash.png` válido, el inicio personalizado conserva la imagen de la tarjeta durante el arranque. Con Jumper Pak se usa el logo integrado. El arranque directo de una ROM conserva la prioridad.
- **Quiero ver el salvapantallas sin esperar.** En la galería, con el salvapantallas activado, mantened solo L + R durante 1,5 segundos. El temporizador cuenta desde la última acción. La opción Solo favoritos limita las imágenes a las que tengan esos juegos. Puede quedar una fila vacía si falta ese tipo de imagen 3D.
- **Quiero cambiar el tamaño de letra.** Elegid Classic o Pixel en Fuente. Pixel usa 16 puntos en el texto y 18 en la guía y los menús cortos. Si tenéis instalada una fuente personalizada, seguirá teniendo prioridad.
- **Quiero volver a la 1.0.** Apagad la consola y restaurad el menú y la configuración que guardasteis. También podéis descargar la [versión anterior](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.0.0).

Si encontráis algún problema, [contadme qué ha pasado](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues) y qué Pak, fuente y tamaño de zoom llevabais. Una foto del CRT y los pasos para reproducirlo ayudan muchísimo.
