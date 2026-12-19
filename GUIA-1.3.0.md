# N64ever-LNR · Cuatro diseños para tu colección

**PaPer-DJ / LaNaveRETRO · SummerCart64 FULL · 19 de diciembre de 2026**

**[v1.3.0 estable](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0) · [English](#english) · [Recorrido visual](#vistas)**

Esta edición funciona con Jumper Pak y Expansion Pak. PaPer la ha probado en Nintendo 64 con ambos. Si ves `v1.3.0-beta.1-FULL` en la consola, tienes el identificador de la compilación validada. Se mantiene para conservar cada byte del menú.

## Instalación y vuelta atrás

Apaga la consola. Guarda en el PC el menú anterior, la carpeta `menu` completa y las partidas de otras carpetas. Extrae el ZIP en el PC y sustituye únicamente **`sc64menu.n64` en la raíz de la microSD**. Conserva tus datos y tu música. Para volver a la v1.2.0, apaga la consola y recupera su menú. Si necesitas restaurar los ajustes, usa la copia de `/menu/config.ini` por separado para conservar tus partidas y favoritos recientes.

## Elige el diseño

Selecciona un juego, pulsa **Z → L** y entra en **Ajustes → Pantalla y tema → Tema**. A o derecha avanza e izquierda retrocede. Cierra el panel con Z para ver el resultado. Si la colección está vacía, usa L para ir a Archivos, pulsa Z y elige Ajustes. En una instalación nueva puedes cambiar el idioma con A en la bienvenida de Favoritos.

| Tema | Aspecto de Favoritos, Bibliotecas y Archivos |
| --- | --- |
| Modern | Predeterminado. Azul oscuro, marcos finos y selección cian con esquinas amarillas. |
| Classic | Fondo negro, pestañas rectas y bordes de alto contraste. |
| Premium | Fondo cálido y estantes dorados debajo de cada fila. |
| Retrowave | Franjas moradas, líneas de horizonte, pestañas inclinadas y acentos rosas y cian. |

El nombre del tema **Classic** es independiente de la tipografía Classic. El tema **Retrowave** tampoco cambia la música. Puedes combinar los cuatro diseños con Classic o Atkinson y cualquier fuente de audio. Los ajustes y la ficha mantienen su diseño propio.

La galería **pequeña** admite 5 × 3 tanto en Favoritos como en Bibliotecas, con títulos activados o desactivados, incluso con portadas JAP. Las cajas verticales se ajustan conservando la proporción. El zoom amplía temporalmente la selección sobre parte de las vecinas. Si ya tenías el tamaño Grande, se mantiene tu preferencia. Para ver quince por página ve a **Galería y carátulas → Diseño de galería → Tamaño de las cajas → Pequeño**.

## Lee la cabecera de un vistazo

En **Pantalla y tema** puedes activar por separado **Indicadores de hardware**, **Indicadores de audio** y **FPS del menú**. Activa solo los que quieras ver.

- **Memoria y mandos.** 4M gris representa el Jumper Pak. 8M rojo representa el Expansion Pak. Los cuatro números corresponden a los puertos físicos. El halo azul indica conexión. Un accesorio aparece al lado de su número y desplaza los siguientes. El símbolo amarillo corresponde al Rumble Pak y el azul al Controller Pak de memoria.
- **Audio.** La nota indica que suena música. El altavoz indica que están habilitados los efectos. Los iconos inactivos se ven en gris. Puedes ocultarlos independientemente del hardware.
- **FPS del menú.** Apagados de inicio. Cuando se muestran ocupan el extremo derecho. El texto se refresca cada medio segundo en las vistas principales, ajustes y ficha. El juego toma el control de la consola al arrancar y el contador desaparece.
- **Calibración CRT.** El punto inicial es 16 píxeles por cada lado y 12 arriba y abajo sobre 640 × 480. Izquierda y derecha ajustan el margen horizontal entre 8 y 32. Arriba y abajo ajustan el vertical entre 6 y 24. Busca que se vean las cuatro esquinas. START recupera 16 × 12 en la vista previa. A guarda. B descarta y Z cierra sin aplicar el borrador.

## Pestañas y controles

Sin bibliotecas fijadas verás **Favoritos → + Biblioteca → Archivos**. L y R recorren el conjunto de forma circular. Desde Favoritos, L siempre lleva a Archivos. Las bibliotecas fijadas van entre Favoritos y + Biblioteca. Caben hasta ocho, con hasta 1.024 juegos por biblioteca. Si hay más pestañas de las que caben se desplazan al navegar.

| Dónde | Cómo se usa |
| --- | --- |
| Favoritos y Bibliotecas | A Ver abre la ficha. START Jugar lanza el título. C arriba y abajo cambia de página. En Favoritos con A-Z salta por letras. Z abre el panel contextual. |
| Favoritos en orden manual | Pulsa B una vez. Mueve la caja con la cruceta. A, B o START confirman. Mientras mueves, mantener R quita el favorito y conserva el archivo. |
| Favoritos con A-Z automático | El orden lo controla la clasificación. Se oculta Mover. Desactiva el orden automático si quieres colocar juegos a mano. |
| Biblioteca | B añade o quita la estrella sin salir. El pie indica la acción disponible. Con la lista llena de 2.048 favoritos se rechaza una nueva alta por este atajo. |
| + Biblioteca | Pulsa A o Z para entrar en Archivos. Sitúate sobre la carpeta, pulsa Z y elige Fijar como biblioteca. El primer acceso la analiza por lotes. |
| Archivos | A abre. B sube un nivel. En la raíz, dos pulsaciones de B vuelven a la galería. Mantén B sobre un juego compatible para cambiar su estrella, o recorre varios con B pulsado. START vuelve a la galería. R va a Favoritos y L a + Biblioteca. |
| Archivos y nombres largos | Cruceta izquierda y derecha desplaza el nombre. C arriba y abajo salta una página. Z abre la gestión y permite mostrar u ocultar tamaños. |

El explorador muestra once filas y una vista lateral. Al detenerte sobre una ROM N64 espera 240 ms y da prioridad al audio. Después consulta la cabecera, la configuración gráfica y el arte integrado en pasos separados. Si no encuentra imagen, usa un icono. No genera miniaturas de PNG personalizados ni de juegos emulados en el panel lateral. El explorador identifica, entre otros, NES, Game Boy, Game Boy Color, Super Nintendo, Master System y Game Gear. La ficha de la galería sigue siendo el lugar para consultar la sinopsis y los datos ampliados.

## Música y conversor

En Sonido y vibración → Música, desde Apagada, pulsa A para recorrer **Andén de neón → Órbita 64 → Música de la SD → Apagada**. Las dos primeras se repiten en bucle. El conversor de Windows conserva el binario de v1.2.0. Arrastra MP3 o WAV a `Conversor-Windows/LNR-Music.exe` en el PC. Copia los WAV64 sueltos en `/menu/n64ever/music/`. Se siguen admitiendo MP3 directos. Para nombres en japonés puedes instalar `Opcional/Classic-JP.font64` como `/menu/custom.font64` tras guardar la fuente anterior. Ocupa más RAM y conviene usar el Expansion Pak.

## Lo que medimos en la consola

En las pruebas de PaPer, el contador marcó **alrededor de 30 FPS con ambos Paks** casi todo el tiempo. Al bajar muy rápido por muchas carátulas nuevas llegó a **unos 20 FPS** de forma puntual. En una salida de 60 Hz cada imagen puede permanecer dos refrescos. El menú limita la cadencia a 60 FPS y el contador mide imágenes nuevas presentadas. Con 8 MB cabe más arte en caché. Los valores dependen de la carga y de la colección.

## Cómo repetir la prueba

Con la consola apagada cambia de Pak y repite la lista en 4 y 8 MiB. Usa los mismos juegos y música en las dos pasadas.

1. Comprueba el color de la memoria y los puertos con accesorios, incluidos puertos intermedios sin mando.
2. Recorre los cuatro temas. Ajusta el CRT, cancela un cambio, guarda otro y reinicia. Comprueba tema, márgenes y posición de los iconos con FPS activados y desactivados.
3. Prueba una página completa de cajas JAP y otra mixta. Cambia la fuente, los títulos y el zoom. Revisa las cuatro esquinas y la última fila.
4. Mueve con B, coloca con A y vuelve a colocar con B. Cambia la estrella en una biblioteca. Reinicia y comprueba el orden y las estrellas. Repite con A-Z activado.
5. Alterna varias veces entre Favoritos y Archivos con L/R. Recorre una carpeta grande y otra con emuladores. Comprueba que al parar aparece la imagen N64 y que al moverte desaparece la anterior.
6. Repite con las dos pistas integradas y un MP3 o WAV64 de la SD. Escucha si hay cortes al cargar imágenes. Abre una ficha, vuelve, lanza un juego y comprueba el arranque.

Si observas un fallo, anota Pak, tema, fuente, tipo de carátula, música, carpeta o juego, combinación de botones y si se repite al reiniciar. Las vistas del PC usan datos simulados y no acreditan el rendimiento de la consola.

---

<a name="english"></a>

## English · Installation and controls

Stable v1.3.0 was tested on a Nintendo 64 with both memory configurations. The tested menu still identifies itself as `v1.3.0-beta.1-FULL`. Its bytes are unchanged. Power off. Back up the old menu, the entire `menu` folder and any separate saves. Extract the ZIP on your PC. Replace only **`sc64menu.n64` at the microSD root**. To roll back, power off and restore the v1.2.0 menu. Restore `/menu/config.ini` separately if needed. Keep recent saves and favorites.

With a game selected, use **Z → L → Settings → Screen and theme → Theme**. In an empty collection press L, then Z and go to Settings. Use A or right to advance and left to go back. Close with Z to see the result. Choose Modern (default, navy), Classic (black), Premium (gold shelves) or Retrowave (purple and pink). This affects Favorites, Libraries and Files. Fonts and music are independent. Small tiles fit 5 × 3 including portrait Japanese boxes, captions on or off. Large tiles keep their own layout.

Hardware indicators show gray 4M or red 8M, blue highlights for connected ports, a yellow Rumble Pak or blue Controller Pak next to the correct number. Music and effects dim independently. Toggle hardware, audio and menu FPS separately. FPS is off by default and disappears at game launch. Adjust CRT margins with the D-pad, horizontal 8–32 and vertical 6–24. START resets the draft to 16 × 12. A saves. B cancels. Z exits without applying the draft.

| View | Controls |
| --- | --- |
| Tabs | L/R wrap through Favorites, up to eight pinned libraries, + Library and Files. L from Favorites opens Files. |
| Gallery | A views the game card. START launches. C up/down pages or jumps by letter in auto A-Z Favorites. Z opens the panel. |
| Favorites | Tap B to pick up, move with the D-pad, then press B, A or START to place. Hold R while moving to remove from Favorites. Auto A-Z disables manual movement. |
| Library | Tap B to add or remove a star. A full list rejects new entries through this shortcut. |
| + Library | A or Z opens Files. Highlight a folder and use Z → Pin as Library. |
| Files | A opens. B goes up. Double-tap B at root to return. Hold B over a supported game to toggle a star or sweep a range. START returns to the gallery. R goes to Favorites. L goes to + Library. Left/right scroll long names. Z opens file management and the size toggle. |

The browser displays eleven rows. After 240 ms at rest, it reads the selected N64 header, settings and built-in art in stages, yielding to audio. Other systems and missing art use icons. Custom PNG previews are outside this panel. From Off, Music cycles through Andén de neón, Órbita 64, SD Music and Off. Both built-in tracks loop. Drop MP3 or WAV files onto the included Windows converter. Copy WAV64 or MP3 files directly into `/menu/n64ever/music/`.

PaPer observed about **30 FPS** most of the time on both Paks and short dips to **about 20** when scrolling rapidly through uncached covers. The meter counts new frames presented by the menu. A 60 Hz signal can display one frame for two refreshes. The 60 FPS software limit is an upper bound. These observations apply to the menu only.

To repeat the test, power off before changing the Pak. Verify connected ports, retained theme and margins, 5 × 3 including Japanese art, both fonts, reorder and star persistence, large folders, audio during fast tab changes, game details and launching. Report the exact inputs, configuration and game for any issue. PC reference frames use simulated hardware and FPS values.

<a name="vistas"></a>

## Guía visual por secciones · Visual index

Abre una imagen para verla a 640 × 480. Estas vistas se han generado en PC con el código de la interfaz y recursos de la FULL. Los mandos, la tarjeta, el reloj y los FPS son de ejemplo. Puede variar el dibujo de letras y colores en la consola.

Open any view at 640 × 480. These are PC renders using the menu code and FULL resources. The controller, SD, clock and FPS readings are examples. Actual N64 video output may differ.

| Tema / Theme | Favoritos / Favorites | Archivos / Files |
| --- | --- | --- |
| Modern | [5 × 3](screenshots/v1.3.0/modern-favoritos.png) | [Explorador / Browser](screenshots/v1.3.0/modern-archivos.png) |
| Classic | [5 × 3](screenshots/v1.3.0/classic-favoritos.png) | [Explorador / Browser](screenshots/v1.3.0/classic-archivos.png) |
| Premium | [5 × 3](screenshots/v1.3.0/premium-favoritos.png) | [Explorador / Browser](screenshots/v1.3.0/premium-archivos.png) |
| Retrowave | [5 × 3](screenshots/v1.3.0/retrowave-favoritos.png) | [Explorador / Browser](screenshots/v1.3.0/retrowave-archivos.png) |

[Arranque / Intro](screenshots/v1.3.0/arranque.png) · [Salvapantallas / Screensaver](screenshots/v1.3.0/salvapantallas.png) · [Bienvenida / Welcome](screenshots/v1.3.0/bienvenida.png) · [+ Biblioteca / Add a library](screenshots/v1.3.0/anadir.png) · [Biblioteca / Library](screenshots/v1.3.0/biblioteca.png) · [Mover / Move](screenshots/v1.3.0/mover.png) · [4 MB / FPS](screenshots/v1.3.0/modern-favoritos-4m.png)

| Español | English |
| --- | --- |
| [Ficha con caja](screenshots/v1.3.0/ficha-3d.png) | [Game card with box](screenshots/v1.3.0/ficha-3d-en.png) |
| [Sinopsis y portada](screenshots/v1.3.0/ficha.png) | [Synopsis and front cover](screenshots/v1.3.0/ficha-en.png) |
| [Juego](screenshots/v1.3.0/juego.png) | [Game](screenshots/v1.3.0/juego-en.png) |
| [Colección](screenshots/v1.3.0/coleccion.png) | [Collection](screenshots/v1.3.0/coleccion-en.png) |
| [Ajustes](screenshots/v1.3.0/ajustes.png) | [Settings](screenshots/v1.3.0/ajustes-en.png) |
| [Pantalla y tema](screenshots/v1.3.0/tema.png) | [Screen and theme](screenshots/v1.3.0/tema-en.png) |
| [FPS del menú](screenshots/v1.3.0/fps.png) | [Menu FPS](screenshots/v1.3.0/fps-en.png) |
| [Calibración CRT](screenshots/v1.3.0/crt.png) | [CRT calibration](screenshots/v1.3.0/crt-en.png) |
| [Idioma y texto](screenshots/v1.3.0/idioma.png) | [Language and text](screenshots/v1.3.0/idioma-en.png) |
| [Galería y carátulas](screenshots/v1.3.0/galeria.png) | [Gallery and artwork](screenshots/v1.3.0/galeria-en.png) |
| [Carátulas por juego](screenshots/v1.3.0/por-juego.png) | [Per-game artwork](screenshots/v1.3.0/por-juego-en.png) |
| [Diseño y región JAP](screenshots/v1.3.0/japon.png) | [Layout and Japanese covers](screenshots/v1.3.0/japon-en.png) |
| [Opciones del juego](screenshots/v1.3.0/opciones.png) | [Game options](screenshots/v1.3.0/opciones-en.png) |
| [Orden de Favoritos](screenshots/v1.3.0/orden.png) | [Favorites order](screenshots/v1.3.0/orden-en.png) |
| [Carpeta](screenshots/v1.3.0/carpeta.png) | [Folder](screenshots/v1.3.0/carpeta-en.png) |
| [Archivo](screenshots/v1.3.0/archivo.png) | [File](screenshots/v1.3.0/archivo-en.png) |
| [Gestión de archivos](screenshots/v1.3.0/gestionar.png) | [File management](screenshots/v1.3.0/gestionar-en.png) |
| [Inicio y salvapantallas](screenshots/v1.3.0/inicio.png) | [Startup and screensaver](screenshots/v1.3.0/inicio-en.png) |
| [Carpeta de inicio](screenshots/v1.3.0/carpeta-inicio.png) | [Startup folder](screenshots/v1.3.0/carpeta-inicio-en.png) |
| [Sonido y vibración](screenshots/v1.3.0/musica.png) | [Sound and rumble](screenshots/v1.3.0/musica-en.png) |
| [Música de la SD](screenshots/v1.3.0/musica-sd.png) | [SD music](screenshots/v1.3.0/musica-sd-en.png) |
| [Archivos y partidas](screenshots/v1.3.0/partidas.png) | [Files and saves](screenshots/v1.3.0/partidas-en.png) |
| [Sistema y créditos](screenshots/v1.3.0/sistema.png) | [System and credits](screenshots/v1.3.0/sistema-en.png) |
| [Consola y accesorios](screenshots/v1.3.0/accesorios.png) | [Console and accessories](screenshots/v1.3.0/accesorios-en.png) |
| [Mantenimiento](screenshots/v1.3.0/mantenimiento.png) | [Maintenance](screenshots/v1.3.0/mantenimiento-en.png) |
