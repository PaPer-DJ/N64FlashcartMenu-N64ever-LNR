# N64ever-LNR · Guía de la v1.4.0 estable

**LaNaveRETRO · SummerCart64 FULL · 20 de diciembre de 2026** · [English](#english) · [Recorrido del proyecto](README.md) · [Descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.4.0)

He probado la versión final en mi Nintendo 64 con un CRT, tanto con el **Jumper Pak de 4 MB** como con el **Expansion Pak de 8 MB**. En los créditos pone **v1.4.0-beta.4-FULL**. Conservar esa identificación permite distribuir exactamente el archivo que pasó las pruebas.

![Favoritos con el diseño Modern y la fuente Atkinson](screenshots/v1.4.0/modern-favoritos.png)

*Vistas de referencia a 640 × 480 generadas en PC con el código, las fuentes y los recursos de la v1.4.0. La colección, la hora, los accesorios y los FPS son ejemplos. El efecto del suavizado se aprecia en la señal de la consola.*

## Instalar o volver atrás

1. Apagad la consola y guardad en el ordenador el menú anterior, la carpeta `menu` y las partidas. Apagad también la consola antes de cambiar el Pak de memoria.
2. Descomprimid [N64ever-LNR-v1.4.0-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-FULL-SC64.zip) en el ordenador y copiad **solo `sc64menu.n64` a la raíz de la microSD**. Si ya tenéis la beta.4, estáis al día.
3. Al arrancar por primera vez, el menú busca `/menu/config-lnr.ini`. Si falta, importa los valores compatibles de `/menu/config.ini` y conserva ese archivo. Favoritos, historial y bibliotecas mantienen los nombres y rutas compartidos.
4. Si queréis regresar a una versión anterior, apagad la consola y reponed el antiguo `sc64menu.n64`. Restaurad la copia de las preferencias y de la colección únicamente si queréis recuperar su estado anterior.

La descarga incluye carátulas, sinopsis en español e inglés y dos temas musicales. Los juegos los ponéis vosotros. Para verificar el menú, comparad el SHA-256 del archivo extraído con la huella al final de esta guía. Las huellas de los paquetes están en [SHA256SUMS.txt](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/SHA256SUMS.txt).

## De la tarjeta a Favoritos

En la bienvenida, **A** cambia el idioma y **Z** abre Archivos. Entrad en la carpeta con **A**, mantened **B** sobre un juego y volved a Favoritos con **START**. Podéis cambiar de pestaña con **L/R**. En una galería, **A** abre la ficha y **START** arranca directamente.

| Un salto de página | Un salto por la inicial |
| --- | --- |
| ![Biblioteca con varias pestañas](screenshots/v1.4.0/biblioteca.png) | ![Letra G y posición en la colección](screenshots/v1.4.0/salto-az.png) |

| Control en la galería | Resultado |
| --- | --- |
| Cruceta o stick | Selección individual. |
| C ↑ / ↓ | Página anterior o siguiente conservando la posición cuando es posible. En una cuadrícula completa de 5 × 3, del juego 7 al 22 y de vuelta al 7. |
| C ← / → con Ini/Fin | Primer o último título. |
| C ← / → con A-Z | Inicial anterior o siguiente con juegos. El menú muestra la letra y la posición. |
| Mantener C | Acelera por etapas y se detiene en el extremo. |
| B en Favoritos manuales | Recoge una caja. Desplazadla con la cruceta. **B cancela** y recupera el orden original. **A o START** colocan la caja. |
| B en una biblioteca | Añade o quita la estrella. |

El pie indica el modo de navegación. A-Z funciona en Favoritos ordenados alfabéticamente y en bibliotecas cuyas iniciales ya están agrupadas en orden. Se conserva el orden de cada carpeta.

## Bibliotecas y Archivos

| Pestaña Archivos · 4 MB | Tema Retrowave · 8 MB |
| --- | --- |
| ![Archivos con tamaño, ruta y vista previa](screenshots/v1.4.0/archivos-4m.png) | ![Explorador con la hora](screenshots/v1.4.0/retrowave-archivos.png) |

- **Fijar.** Seleccionad una carpeta en Archivos y pulsad **Z → Fijar como biblioteca**.
- **Desfijar.** En su pestaña, pulsad **Z** y subid una posición desde la primera fila hasta **Desfijar biblioteca**. Revisad el nombre y elegid **Desfijar**. Se conserva la carpeta con todos sus juegos. También funciona en una biblioteca vacía.
- **Gestionar.** Sobre un fichero normal, Z muestra las operaciones directamente. Los tamaños están visibles de partida. Para ocultarlos, usad **Ajustes → Archivos y partidas → Mostrar tamaños**.
- **Volver.** B sube una carpeta. START vuelve a la galería. El menú espera a que os detengáis en un juego antes de cargar su vista previa.

[Desfijar paso a paso, gestionar ficheros y ver los mandos durante la carga](GUIA-1.3.1-beta.1.md#desfijar-una-biblioteca-desde-su-pestaña) · Vistas de referencia de la serie 1.3.1.

## Leer la cabecera

| Un mando en el CRT | Cuatro accesorios conectados |
| --- | --- |
| ![Mando sobre L y hora sobre el espacio anterior a R](screenshots/v1.4.0/crt.png) | ![Cuatro puertos con accesorios y logo centrado](screenshots/v1.4.0/cuatro-paks.png) |

Los puertos activos se iluminan en azul. El amarillo señala un Rumble Pak y el azul, un Controller Pak. Solo los puertos con accesorio necesitan sitio extra. A la derecha, gris **4M** indica Jumper Pak y rojo **8M**, Expansion Pak. La nota y el altavoz indican música y efectos.

Con el área visible al mínimo, el mando queda centrado sobre L, el recuadro del puerto 1 se alinea con Favoritos y los dos puntos del reloj permanecen sobre el hueco anterior a R. El logo de 100 × 26 deja dos líneas libres antes de las pestañas. El ajuste conserva las cinco columnas y tres filas de la galería pequeña.

Entrad en **Z → L → Ajustes → Pantalla y tema → Indicador superior derecho**. Elegid **Hora**, **FPS** o **Desactivado**. El reloj usa 24 horas cuando hay una hora válida. El contador mide el menú y desaparece al arrancar un juego.

| Hora | FPS | Desactivado |
| --- | --- | --- |
| ![Hora](screenshots/v1.4.0/pantalla.png) | ![FPS en el menú](screenshots/v1.4.0/contador.png) | ![Sin indicador](screenshots/v1.4.0/oculto.png) |

## Ajustar la imagen al televisor

En **Pantalla y tema → Calibración CRT**, desplazad la imagen con la cruceta o el stick. C izquierda/derecha estrecha o ensancha y C abajo/arriba reduce o amplía la altura. **START** restablece la vista previa centrada de 16 × 12. **A** guarda, **B** descarta. Los márgenes por lado admiten de 8 a 32 píxeles en horizontal y de 6 a 24 en vertical. [Ver retícula y controles](screenshots/v1.3.1-beta.1/crt.png).

En **Pantalla y tema → Salida de vídeo**, elegid un modo y pulsad **A**. Si veis bien la pantalla, **pulsad START antes de cinco segundos**. Si la imagen desaparece, esperad. El menú recuperará el ajuste anterior. B cancela en el acto.

| Consola | Original | Suavizado | Progresivo |
| --- | --- | --- | --- |
| NTSC | 480i | 480i | 240p |
| PAL a 50 Hz | 576i | 576i | 288p |
| PAL con Forzar PAL60 | 480i | 480i | 240p |

| Salida NTSC | Confirmar 480i suavizado |
| --- | --- |
| ![Selector de salida NTSC](screenshots/v1.4.0/ntsc.png) | ![Vista temporal de 480i suavizado](screenshots/v1.4.0/suavizado.png) |
| **PAL a 50 Hz** | **Forzar PAL60** |
| ![Modos PAL](screenshots/v1.4.0/pal.png) | ![PAL a 60 Hz](screenshots/v1.4.0/pal60.png) |

En mi LCD y en mi CRT me ha gustado especialmente el **480i suavizado**. Mezcla líneas vecinas para reducir el parpadeo y sigue siendo entrelazado. En 240p cuesta más leer las fichas. Forzar PAL60 solo aparece en consolas PAL. Los juegos y los emuladores inicializan su propia salida.

## Atkinson y las fichas

| Classic | Atkinson a 17 puntos |
| --- | --- |
| ![Perfect Dark con Classic](screenshots/v1.4.0/perfect-dark-classic.png) | ![Perfect Dark con Atkinson](screenshots/v1.4.0/perfect-dark.png) |

La nueva Atkinson se acerca al tamaño visual de Classic. En mi consola, ahora prefiero Atkinson para leer las sinopsis. Probad las dos en **Ajustes → Idioma y texto**.

En la galería aparece el título y la región se muestra aparte. Si el título es largo, empieza a desplazarse al cabo de un segundo. En la ficha se conserva el nombre real del archivo en la última línea. **C arriba/abajo** recorre la sinopsis. **A** juega y **B** vuelve.

| Wave Race 64 · Hasta dos jugadores | Donkey Kong 64 · 8 MB obligatorios |
| --- | --- |
| ![Wave Race 64](screenshots/v1.4.0/wave-race-64.png) | ![Donkey Kong 64](screenshots/v1.4.0/donkey-kong-64.png) |
| **GoldenEye 007 · Hasta cuatro** | **Edición sin dato de jugadores confirmado** |
| ![GoldenEye 007](screenshots/v1.4.0/goldeneye.png) | ![Se omite la cifra sin confirmar](screenshots/v1.4.0/sin-datos.png) |

El indicador junto a cada accesorio pertenece a ese juego. La marca verde señala compatibilidad, la cruz roja indica que el registro no la señala y la interrogación gris indica incertidumbre. La recomendación de memoria aparece bajo la sinopsis y depende de la edición. Al lanzar el juego, la pantalla de carga muestra los mandos conectados, sus accesorios, la imagen ampliada y la fecha cuando está disponible.

La cifra de jugadores indica el máximo local de algún modo de la edición identificada. Una modificación que reutilice la cabecera de otro juego puede heredar sus datos. Si falta una coincidencia fiable, se omite la cifra. [Fuentes y criterio para 779 claves de 338 títulos](docs/players-140b2.md).

## Música

Al activarla, escucháis **Andén de neón** en bucle. La siguiente pulsación pasa a **Órbita 64**, también en bucle. Después se accede a las pistas de la tarjeta. Para usar música propia, extraed la carpeta **Conversor-Windows** del FULL o descargad el [conversor Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-Conversor-Windows-x64.zip). [Formatos y carpetas](tools/lnr-music/LEEME.txt).

## Más ejemplos para comparar

- [La misma galería con Classic](screenshots/v1.4.0/modern-classic.png) y [con Atkinson](screenshots/v1.4.0/modern-favoritos.png).
- [Puertos 1 y 3 con el reloj a las 11:11](screenshots/v1.4.0/puertos.png) y [Rumble Pak a las 20:08](screenshots/v1.4.0/rumble.png).
- [Probar 240p y confirmar con START](screenshots/v1.4.0/prueba.png).
- [Super Mario 64 con 4 MB y un jugador](screenshots/v1.4.0/super-mario-64.png).

## English

**Stable v1.4.0 for SummerCart64.** The same file passed CRT testing on a Nintendo 64 with both the 4 MB Jumper Pak and the 8 MB Expansion Pak. Its credits read `v1.4.0-beta.4-FULL` to preserve the tested binary. If you already have beta.4, you are up to date.

1. Switch the console off, back up your previous menu, settings and saves, and extract the FULL ZIP on your computer. Replace only `sc64menu.n64` at the microSD root. Keep the `menu` folder. Restore the earlier binary to roll back. LNR imports compatible preferences once and saves its own `/menu/config-lnr.ini`.
2. From the welcome screen press Z to browse files. Hold B over a game to add it to Favorites and press START to return. Z on a folder pins it as a library. To unpin it, press Z inside that library and move up from the first row to the last. Confirm the library name. The folder and games stay on the card.
3. L/R switches tabs. A opens the game card. START launches directly. In manual Favorites, B picks up a box, B cancels and A or START saves. Inside a library B toggles the star. C up/down turns pages. C left/right jumps to the first or last item, or to the previous or next available initial in A–Z mode.
4. The top row shows connected devices. The game card lists supported accessories, RAM requirements, verified local player counts where available and the actual filename. Try the larger Atkinson font under Language and text.
5. Under Settings → Screen and theme, choose Clock, FPS or Off. For CRT alignment, move the frame with the D-pad and resize it with the C buttons. A saves, B discards and START resets the preview. In Video output press A to try a mode and **START within five seconds** to keep it. Otherwise the previous setting returns. Smoothed interlacing reduces flicker. Games and emulators choose their own video output.
6. Both built-in music tracks loop. The included Windows x64 converter is also a separate download. See the [complete feature tour](README.md#english) and [build instructions](ARTWORK.md#reproduce-v140).

| Screen and theme | Video output |
| --- | --- |
| ![Indicator selector](screenshots/v1.4.0/pantalla-en.png) | ![NTSC modes](screenshots/v1.4.0/ntsc-en.png) |

*PC reference renders using the menu's code and fonts. Controller, clock and FPS values are simulated.*

**sc64menu.n64 · 45,858,816 bytes · SHA-256**

`7039001944e36413359f5cf1f7e46717911d00185a768cec31799a35a769f6bd`
