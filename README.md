<p align="center">
  <img src="screenshots/N64ever-LNR.png" width="242" alt="N64ever-LNR">
</p>

# N64ever-LNR · LaNaveRETRO para SummerCart64

> **[Beta pública v1.3.1-beta.3 para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.1-beta.3)** · [Descargar FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.3/N64ever-LNR-v1.3.1-beta.3-FULL-SC64.zip) · [Guía visual](GUIA-1.3.1-beta.3.md) · [English](GUIA-1.3.1-beta.3.md#english)
>
> En Favoritos, **B** recoge la caja y otra pulsación de **B** cancela. **A** o **START** guardan la nueva posición. La ROM probada con los dos Paks conserva el identificador `v1.3.1-b2-move.1-FULL`. Se mantienen los [ajustes de vídeo](GUIA-1.3.1-beta.2.md) y las [mejoras de bibliotecas y archivos](GUIA-1.3.1-beta.1.md). El recorrido general también muestra la estable v1.3.0.

**[⬇ Descargar FULL v1.3.0 estable](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-FULL-SC64.zip)** · [Conversor Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-Conversor-Windows-x64.zip) · [Guía de uso](GUIA-1.3.0.md) · [Novedades](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0) · [English](#english)

¿Os acordáis de cuando ibais al videoclub y os tirabais media tarde mirando cajas? Pues eso quería para mi Nintendo 64. Encender la consola y elegir juego viendo las carátulas en la tele de tubo.

**GoldenEye 007 seleccionado en los dos menús.** ¿A que en la de la derecha ya habéis fichado otros dos para después? 😄

| Antes · Lista de archivos | Ahora · Galería de favoritos |
| :---: | :---: |
| [![Explorador original · N64FlashcartMenu V0.3.2](screenshots/recorrido/archivos-original.png)](screenshots/recorrido/archivos-original.png) | [![Favoritos · N64ever-LNR FULL](screenshots/v1.3.0/modern-favoritos.png)](screenshots/v1.3.0/modern-favoritos.png) |

*Comparativa recreada en PC con una colección de ejemplo. A la izquierda, el [explorador de N64FlashcartMenu V0.3.2](https://github.com/Polprzewodnikowy/N64FlashcartMenu/blob/6407ab15f6c19d1bf9ded5104c1c8b3c36471379/src/menu/ui_components/file_list.c). A la derecha, el diseño 5 × 3 calculado por el [código de N64ever-LNR](src/menu/views/games_grid.c), con las cajas de la edición FULL. Pulsad en las imágenes para ampliarlas.*

**Una sola descarga para la Nintendo 64 con Jumper Pak y con Expansion Pak.** He probado las dos configuraciones en mi Nintendo 64 japonesa con mod RGB y SummerCart64. Podéis disfrutar de la galería a **640 × 480**, con **2.759 imágenes integradas**, **445 fichas en castellano e inglés** y música de fondo, incluso con los **4 MB de serie**.

[Cómo instalarlo](#instalacion) · [Recorrido por los menús](#pantallas) · [Los cuatro temas](#temas) · [Mandos y CRT](#indicadores) · [Jumper Pak frente a Expansion Pak](#paks) · [Fallos corregidos y memoria recuperada](#memoria) · [Código y créditos](#codigo)

## ¿Por qué me metí en este fregado?

El explorador de **N64FlashcartMenu** me recordaba a los menús de toda la vida tipo EverDrive. Entrabas en una carpeta, recorrías la lista de archivos y cargabas el juego. Cuando descubrí **N64ever**, de Bjerreman y colaboradores, me encantó la idea de navegar por una galería de favoritos, fijar carpetas como bibliotecas y consultar la información de cada juego.

Entonces me puse a probarlo en casa. Con la versión LITE me faltaban un montón de carátulas. Con la primera FULL que compilamos las carátulas venían dentro del menú… ¡y me comí un pantallazo azul por falta de memoria hasta con el Expansion Pak!

Cuando conseguimos que arrancara, bajaba un par de páginas, volvía hacia arriba y tocaba esperar a que cargase otra vez las mismas cajas. **¡Pero si acabo de pasar por ahí!** Y con el mando encima de la mesa y la música apagada, el LED de la microSD seguía parpadeando varios minutos después.

Así empezó **N64ever-LNR**. Quería arreglar aquello, poder usar la FULL en una Nintendo 64 de serie y aprovechar el Expansion Pak para ir todavía más rápido. Por el camino hemos terminado metiéndole mano al arranque, las fichas, las fuentes, los controles, el sonido y prácticamente todos los menús.

<details>
<summary><strong>Ver las tres etapas del proyecto y las pantallas originales</strong></summary>

| Proyecto | Qué aportó |
| --- | --- |
| [N64FlashcartMenu](README-upstream.md) | El explorador, la carga de juegos, los guardados, la configuración del cartucho y las herramientas de consola. Ya admitía imágenes de juegos. |
| [N64ever](README-N64ever.md) | Galería de favoritos con carátulas, bibliotecas por pestañas, metadatos, fichas, menús emergentes y salvapantallas. |
| **N64ever-LNR** | Optimización de la FULL en 4 y 8 MB, carga anticipada, arranque y salvapantallas LNR, zoom y vistas por juego, nuevo diseño de fichas, castellano, fuentes ligeras, ayudas en color, vibración, panel Z, música, cuatro temas, explorador con vista previa y calibración para CRT. |

| Menú de opciones original | Información de un juego en el original |
| :---: | :---: |
| [![Menú de opciones original](docs/images/main-context-menu.png)](docs/images/main-context-menu.png) | [![Información de un juego en el original](docs/images/rom-info-NZSE.png)](docs/images/rom-info-NZSE.png) |

| N64ever · La galería de partida | N64ever · La ficha de partida |
| :---: | :---: |
| [![N64ever · La galería de partida](screenshots/1.png)](screenshots/1.png) | [![N64ever · La ficha de partida](screenshots/2.png)](screenshots/2.png) |

*Imágenes de la documentación de N64FlashcartMenu V0.3.2 y del fork N64ever del que partimos. Aquí tenéis también [su explorador sobre la galería](screenshots/3.png).*

</details>

<a name="instalacion"></a>

## Del ZIP a vuestra primera partida

1. Descargad el **[ZIP FULL para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-FULL-SC64.zip)**. Apagad la consola y haced una copia del menú anterior, la carpeta `menu` y las partidas.
2. Descomprimidlo en el ordenador y copiad **solo `sc64menu.n64` a la raíz de la microSD**. Conservad vuestra carpeta `menu`. Las imágenes y las dos canciones ya van dentro.
3. Encended la consola y pulsad un botón para salir de la presentación. En la bienvenida, **A** cambia el idioma y **Z** abre el explorador. Entrad en la carpeta con **A**, mantened **B** sobre un juego y volved a Favoritos con **START**.
4. Si tenéis toda la colección en una carpeta, seleccionadla en el explorador y pulsad **Z → Fijar como biblioteca**. ¡Ya podéis recorrerla con **L** y **R** sin añadir los juegos de uno en uno!

Si en la consola leéis **v1.3.0-beta.1-FULL**, es la identificación interna de la [v1.3.0 estable](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0). Conservamos el menú exacto que probé con los dos Paks.

Si ya teníais favoritos, podéis ponerlo en castellano desde **Z → L → Language and text → Idioma / Language**. Para jugar directamente desde la galería, pulsad **START**. Con **A** abrís la ficha.

> La edición FULL está preparada para **SummerCart64**. Necesitaréis vuestros propios juegos. Para actualizar desde una versión anterior, consultad la [guía de instalación y vuelta atrás](GUIA-1.3.0.md).

<a name="pantallas"></a>

## Un paseo por N64ever-LNR

Las vistas de **v1.3.0** se han generado en PC a 640 × 480 con las funciones de dibujo del menú, sus fuentes y sus imágenes. Los archivos, mandos, accesorios y FPS que veis en ellas son ejemplos. [Aquí tenéis el índice de pantallas en español e inglés](GUIA-1.3.0.md#vistas).

### El arranque y el salvapantallas

Las cajas en 3D pasan por arriba y por abajo y los cartuchos se cruzan en sentido contrario por el centro. A ver cuántos reconocéis antes de pulsar un botón. Si queréis enseñárselo a alguien, mantened **L + R durante 1,5 segundos** con el salvapantallas activado. También podéis hacer que salgan solo vuestros favoritos.

| Presentación · Pulsa un botón | Salvapantallas · Cajas y cartuchos |
| :---: | :---: |
| [![Inicio de N64ever-LNR](screenshots/v1.3.0/arranque.png)](screenshots/v1.3.0/arranque.png) | [![Carrusel de carátulas y cartuchos](screenshots/v1.3.0/salvapantallas.png)](screenshots/v1.3.0/salvapantallas.png) |

<details>
<summary><strong>Ver capturas de la v1.1.0 en mi Nintendo 64 con la fuente Classic</strong></summary>

| Arranque con Mario Kart 64 | Otra vuelta del carrusel |
| :---: | :---: |
| [![Arranque con Mario Kart 64](screenshots/v1.1.0/inicio.webp)](screenshots/v1.1.0/inicio.webp) | [![Otra vuelta del carrusel](screenshots/v1.1.0/inicio-cajas.webp)](screenshots/v1.1.0/inicio-cajas.webp) |

[Así se veían la bienvenida](screenshots/v1.1.0/bienvenida.webp) y [el antiguo explorador](screenshots/v1.1.0/explorador.webp).

</details>

### Vuestro primer favorito y vuestra primera biblioteca

Al principio tenéis tres pestañas. **Favoritos → + Biblioteca → Archivos**. ¿Habéis metido las ROMs en otra carpeta? Desde Favoritos basta con pulsar **L** para entrar en Archivos. Con **R** volvéis a Favoritos.

| Bienvenida bilingüe | Cómo añadir una biblioteca |
| :---: | :---: |
| [![Bienvenida bilingüe](screenshots/v1.3.0/bienvenida.png)](screenshots/v1.3.0/bienvenida.png) | [![Cómo añadir una biblioteca](screenshots/v1.3.0/anadir.png)](screenshots/v1.3.0/anadir.png) |

Para fijar una carpeta entera, colocaos encima en Archivos y pulsad **Z → Fijar como biblioteca**. Su pestaña queda a la derecha de Favoritos. Cuando os apetezca pasar un juego a vuestra selección personal, pulsad **B** sobre su caja. Si ya tiene estrella, otra pulsación la quita.

| Biblioteca · B cambia la estrella | Favoritos · Cancelar o colocar en la beta.3 |
| :---: | :---: |
| [![Biblioteca · B cambia la estrella](screenshots/v1.3.0/biblioteca.png)](screenshots/v1.3.0/biblioteca.png) | [![Favoritos · Cancelar o colocar en la beta.3](screenshots/v1.3.1-beta.3/Mover-classic.png)](screenshots/v1.3.1-beta.3/Mover-classic.png) |

En **Favoritos** con orden manual, tocad **B** una vez y moved la caja con la cruceta. En la **beta.3**, **B** cancela y vuelve al punto de partida. **A** o **START** guardan la nueva posición. En la estable v1.3.0, **B** también sirve para colocar. Mantener **R** mientras la movéis la quita de Favoritos y conserva la ROM. En orden A-Z el menú coloca las cajas y los botones C saltan por letras.

<a name="temas"></a>

### ¿Cómo os gusta ver la colección?

Con un juego seleccionado, pulsad **Z → L → Pantalla y tema → Tema**. Cambiad con izquierda o derecha y cerrad con **Z**. Modern viene de serie. El tema que elijáis se aplica a Favoritos, las bibliotecas y Archivos. Podéis usar la fuente Classic con el tema Retrowave y seguir escuchando Órbita 64.

| Modern · Azul y cian | Modern · Archivos |
| :---: | :---: |
| [![Modern · Azul y cian](screenshots/v1.3.0/modern-favoritos.png)](screenshots/v1.3.0/modern-favoritos.png) | [![Modern · Archivos](screenshots/v1.3.0/modern-archivos.png)](screenshots/v1.3.0/modern-archivos.png) |

| Classic · Negro y alto contraste | Classic · Archivos |
| :---: | :---: |
| [![Classic · Negro y alto contraste](screenshots/v1.3.0/classic-favoritos.png)](screenshots/v1.3.0/classic-favoritos.png) | [![Classic · Archivos](screenshots/v1.3.0/classic-archivos.png)](screenshots/v1.3.0/classic-archivos.png) |

| Premium · Estantes dorados | Premium · Archivos |
| :---: | :---: |
| [![Premium · Estantes dorados](screenshots/v1.3.0/premium-favoritos.png)](screenshots/v1.3.0/premium-favoritos.png) | [![Premium · Archivos](screenshots/v1.3.0/premium-archivos.png)](screenshots/v1.3.0/premium-archivos.png) |

| Retrowave · Horizonte violeta | Retrowave · Archivos |
| :---: | :---: |
| [![Retrowave · Horizonte violeta](screenshots/v1.3.0/retrowave-favoritos.png)](screenshots/v1.3.0/retrowave-favoritos.png) | [![Retrowave · Archivos](screenshots/v1.3.0/retrowave-archivos.png)](screenshots/v1.3.0/retrowave-archivos.png) |

En **Archivos** tenéis once filas, la ruta y una vista lateral. Mientras recorréis la lista se aplaza la lectura de la carátula. Al parar sobre un juego de N64 durante 240 ms, el menú consulta la cabecera, los ajustes y el arte integrado por etapas, dando prioridad al audio. Para los sistemas emulados y los títulos sin imagen veréis un icono. La sinopsis completa sigue en la ficha.

**A** abre, **B** sube una carpeta y **START** regresa a la galería. En la raíz también podéis volver con dos pulsaciones de **B**. Mantened **B** sobre un juego para cambiar su estrella, o recorred varios sin soltarlo. Con izquierda y derecha podéis leer un nombre largo. **Z** abre las acciones disponibles para la selección.

<a name="indicadores"></a>

### Mirad qué hay conectado y ajustad la pantalla a vuestra tele

| Pantalla y tema · Cinco ajustes | Calibración CRT · Las cuatro esquinas |
| :---: | :---: |
| [![Pantalla y tema · Cinco ajustes](screenshots/v1.3.0/tema.png)](screenshots/v1.3.0/tema.png) | [![Calibración CRT · Las cuatro esquinas](screenshots/v1.3.0/crt.png)](screenshots/v1.3.0/crt.png) |

- **Indicadores de hardware.** El icono gris con **4M** identifica el Jumper Pak y el rojo con **8M**, el Expansion Pak. Los cuatro números son los puertos físicos. Los conectados se iluminan en azul. Al lado del número veréis en amarillo el Rumble Pak o en azul el Controller Pak de memoria.
- **Indicadores de audio.** La nota muestra la música y el altavoz, los efectos. Si están apagados, se ven en gris. Con el contador oculto, estos iconos cierran la fila.
- **FPS del menú.** Viene apagado. El número se actualiza cada medio segundo mientras navegáis y desaparece al arrancar un juego. [Qué medí con los dos Paks](#paks).
- **Calibración CRT.** Empezad con 16 píxeles por lado y 12 arriba y abajo. Ajustad con la cruceta hasta ver las cuatro esquinas. **START** restablece la vista previa a 16 × 12, **A** guarda y **B** descarta los cambios.

| Jumper Pak · 4M con contador | Cómo activar los FPS |
| :---: | :---: |
| [![Jumper Pak · 4M con contador](screenshots/v1.3.0/modern-favoritos-4m.png)](screenshots/v1.3.0/modern-favoritos-4m.png) | [![Cómo activar los FPS](screenshots/v1.3.0/fps.png)](screenshots/v1.3.0/fps.png) |

### De la caja a la ficha y de la ficha al cartucho

Pulsad **A** sobre *GoldenEye 007*. La caja que acabáis de elegir se queda en pantalla medio segundo y da paso a la portada en cuanto está lista. Mientras tanto ya podéis leer la sinopsis. Y sí, en la de GoldenEye nos hemos acordado de los que prohibíais jugar con Oddjob a pantalla partida. 😄

| Al pulsar A · Caja 3D | Medio segundo después · Portada frontal |
| :---: | :---: |
| [![Al pulsar A · Caja 3D](screenshots/v1.3.0/ficha-3d.png)](screenshots/v1.3.0/ficha-3d.png) | [![Medio segundo después · Portada frontal](screenshots/v1.3.0/ficha.png)](screenshots/v1.3.0/ficha.png) |

Con los márgenes de 16 × 12 la ficha ocupa **600 × 416 píxeles**. El título aparece una vez, arriba. Debajo de la imagen y la sinopsis podéis consultar estudio, género, región, tamaño, lanzamiento y sistema de vídeo. Cambiad de juego con la cruceta, desplazad el texto con **C arriba/abajo** y pulsad **A** para jugar o **B** para volver.

*Vistas de la v1.3.0 con Classic. Como referencia histórica, en la v1.1.2 ya podíais ver [la caja](screenshots/v1.1.2/Atkinson-1-box3d.png) y [la portada con Atkinson](screenshots/v1.1.2/Atkinson-2-front.png).*

### Un paseo por el panel Z

Con un juego seleccionado, **Z** abre el panel. **L y R** cambian de pestaña, **A** entra o cambia un valor, **B** vuelve y **Z** cierra. Si estáis en el explorador, la primera pestaña cambia según tengáis delante una carpeta, un archivo o un juego.

| Juego · Jugar, ficha y favoritos | Colección · Bibliotecas e historial |
| :---: | :---: |
| [![Juego · Jugar, ficha y favoritos](screenshots/v1.3.0/juego.png)](screenshots/v1.3.0/juego.png) | [![Colección · Bibliotecas e historial](screenshots/v1.3.0/coleccion.png)](screenshots/v1.3.0/coleccion.png) |

| Ajustes · Los siete apartados | Idioma y texto · Classic y Atkinson |
| :---: | :---: |
| [![Ajustes · Los siete apartados](screenshots/v1.3.0/ajustes.png)](screenshots/v1.3.0/ajustes.png) | [![Idioma y texto · Classic y Atkinson](screenshots/v1.3.0/idioma.png)](screenshots/v1.3.0/idioma.png) |

*Las pantallas del panel Z son vistas previas en PC de v1.3.0. Usan las etiquetas y la distribución del [menú de la consola](src/menu/views/settings_editor.c) con datos de ejemplo. El dibujo de las letras, los colores y algunos detalles pueden variar en la salida de vídeo real.*

**Mi ajuste favorito para una tele de tubo** es **Galería y carátulas → Zoom de selección → Extragrande**. Hay cuatro niveles. Podéis elegir una caja 3D en la galería, la portada en la ficha y el cartucho 2D al arrancar. Y si os gusta más la edición japonesa de un juego concreto, cambiad solo la de ese juego.

| Galería · Tres vistas y nivel de zoom | Carátulas específicas de GoldenEye |
| :---: | :---: |
| [![Galería · Tres vistas y nivel de zoom](screenshots/v1.3.0/galeria.png)](screenshots/v1.3.0/galeria.png) | [![Carátulas específicas de GoldenEye](screenshots/v1.3.0/por-juego.png)](screenshots/v1.3.0/por-juego.png) |

En **Diseño de galería**, elegid **Pequeño + Cuadrado** para ver **5 × 3** con o sin títulos. Las cajas japonesas verticales en tamaño Pequeño también recuperan la tercera fila. El menú busca la imagen de la región elegida y recurre a otra disponible si hace falta. Reconoce los juegos por el código interno de la ROM, así que normalmente podéis conservar los nombres de vuestros archivos. También admite imágenes propias en la microSD.

<details>
<summary><strong>Ver diseño de galería, ajustes por juego, orden y carpetas</strong></summary>

| Región preferida · Japón | Opciones del juego con Expansion Pak |
| :---: | :---: |
| [![Región preferida · Japón](screenshots/v1.3.0/japon.png)](screenshots/v1.3.0/japon.png) | [![Opciones del juego con Expansion Pak](screenshots/v1.3.0/opciones.png)](screenshots/v1.3.0/opciones.png) |

| Favoritos · Orden manual o automático | Carpeta · Fijar una biblioteca |
| :---: | :---: |
| [![Favoritos · Orden manual o automático](screenshots/v1.3.0/orden.png)](screenshots/v1.3.0/orden.png) | [![Carpeta · Fijar una biblioteca](screenshots/v1.3.0/carpeta.png)](screenshots/v1.3.0/carpeta.png) |

| Archivo seleccionado | Gestión de archivos de la SD |
| :---: | :---: |
| [![Archivo seleccionado](screenshots/v1.3.0/archivo.png)](screenshots/v1.3.0/archivo.png) | [![Gestión de archivos de la SD](screenshots/v1.3.0/gestionar.png)](screenshots/v1.3.0/gestionar.png) |

Podéis guardar hasta **2.048 favoritos**, recuperar los **64 últimos juegos** y fijar hasta **8 bibliotecas de 1.024 juegos** cada una. Si modificáis una carpeta durante la sesión, entrad en **Colección → Revisar biblioteca**. El acceso a trucos Datel requiere Expansion Pak.

</details>

<details>
<summary><strong>Ver inicio, partidas, herramientas de la consola y mantenimiento</strong></summary>

| Inicio y salvapantallas | Carpeta inicial y opciones de arranque |
| :---: | :---: |
| [![Inicio y salvapantallas](screenshots/v1.3.0/inicio.png)](screenshots/v1.3.0/inicio.png) | [![Carpeta inicial y opciones de arranque](screenshots/v1.3.0/carpeta-inicio.png)](screenshots/v1.3.0/carpeta-inicio.png) |

| Archivos y partidas | Sistema y créditos |
| :---: | :---: |
| [![Archivos y partidas](screenshots/v1.3.0/partidas.png)](screenshots/v1.3.0/partidas.png) | [![Sistema y créditos](screenshots/v1.3.0/sistema.png)](screenshots/v1.3.0/sistema.png) |

| Consola y accesorios | Mantenimiento |
| :---: | :---: |
| [![Consola y accesorios](screenshots/v1.3.0/accesorios.png)](screenshots/v1.3.0/accesorios.png) | [![Mantenimiento](screenshots/v1.3.0/mantenimiento.png)](screenshots/v1.3.0/mantenimiento.png) |

Entrad en **Consola y accesorios** para consultar el cartucho, el reloj, el Controller Pak y los datos de la N64. La fila **RAM de audio** permite comprobar el consumo aproximado de la fuente activa. Los valores de la imagen son ilustrativos.

[Así era la antigua pantalla de ajustes en mi consola con la v1.1.0](screenshots/v1.1.0/ajustes.webp).

</details>

### Música para elegir juego y vibración en el mando

| Sonido y vibración · Andén de neón | Música de la SD · Elegir una pista |
| :---: | :---: |
| [![Sonido y vibración · Andén de neón](screenshots/v1.3.0/musica.png)](screenshots/v1.3.0/musica.png) | [![Música de la SD · Elegir una pista](screenshots/v1.3.0/musica-sd.png)](screenshots/v1.3.0/musica-sd.png) |

En la galería, entrad en **Z → L → Sonido y vibración → Música**. Desde Apagada, cada pulsación de **A** avanza un paso.

| Primera | Segunda | Tercera | Cuarta |
| :---: | :---: | :---: | :---: |
| **Andén de neón** · Retrowave, 96 s en bucle | **Órbita 64** · Ambiental, unos 30 s en bucle | **Música de la SD** · MP3 y WAV64 | **Apagada** |

Para poner vuestra propia música, arrastrad MP3 o WAV al **[conversor LNR Music para Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-Conversor-Windows-x64.zip)** y copiad los WAV64 a `/menu/n64ever/music/`. También admite MP3 directamente. Podéis reproducir en orden, en aleatorio o repetir una canción. El conversor va incluido en el ZIP FULL y se puede descargar por separado.

La música viene apagada de fábrica. Los efectos y el **Rumble Pak** se ajustan por separado. Probad a entrar en una carpeta, añadir un favorito y lanzar un juego. En **Completa** vibra hasta al mover el cursor.

<a name="paks"></a>

## ¿Merece la pena el Expansion Pak para el menú?

**Si tenéis el Jumper Pak de toda la vida, probad primero la FULL tal cual.** Es una de las cosas de las que más contento estoy. Voy bajando fila a fila y, cuando llego, muchas de las carátulas ya están ahí. Si mantengo pulsada la cruceta para saltarme varias páginas, algunas terminan de aparecer al parar.

**¿Y los 60 FPS?** Al activar el contador en la consola, vi **unos 30 FPS casi todo el tiempo con los dos Paks**. Bajando muy rápido, al cargar muchas carátulas de golpe, vi caídas puntuales a **unos 20 FPS**. Son lecturas de esta prueba con la v1.3.0. La ventaja del Expansion Pak está en cuántas carátulas puede conservar en memoria.

El [bucle del menú](src/menu/menu.c) fija un máximo de 60 FPS. El [contador](src/menu/ui_components/shelf.c) consulta a libdragon cuántas imágenes nuevas se presentan por segundo. En una señal de 60 Hz, si una imagen dura dos refrescos, veréis 30 FPS. El dato corresponde al menú y termina al arrancar la ROM.

| En la misma edición FULL | Jumper Pak · 4 MB | Expansion Pak · 8 MB |
| --- | --- | --- |
| Galería Pequeño + Cuadrado | 5 × 3 | 5 × 3 |
| Carátulas que puede conservar la caché | Hasta 40 copias al tamaño de la casilla | Hasta 56 originales |
| Selección y zoom | Se recupera el original para ampliar | Puede usar el original ya en memoria |
| Precarga máxima | 2 filas arriba y 2 abajo | 3 filas arriba y 3 abajo |
| Con 15 juegos a la vista | Hasta 20 más preparados alrededor | Hasta 30 más preparados alrededor |

El menú atiende primero la selección y las casillas visibles. Luego empieza por las filas más próximas en la dirección en que vais. Si dais la vuelta, cambia la prioridad. La cantidad que cabe depende de la memoria disponible y de las imágenes. [Límites de la caché en el código](src/menu/cover_cache.h).

<a name="memoria"></a>

## Lo que fallaba y cómo lo fuimos arreglando

¿Sabéis qué estaba haciendo el menú mientras parpadeaba el LED? Quitaba carátulas de la memoria para volver a cargar las mismas y buscaba una y otra vez archivos de configuración que ni siquiera existían. Ajustamos qué imágenes podían salir de la caché y empezamos a recordar también qué ficheros faltaban. **En aquella prueba, con la música apagada, el LED se calmó en unos cuatro segundos.**

| Lo que vimos en las pruebas | Qué cambiamos en LNR |
| --- | --- |
| Pantallazo azul al cargar imágenes, incluso con 8 MB | Calculamos lo que necesita cada imagen para descomprimirse y comprobamos que haya espacio contiguo antes de pedirlo. |
| Con 4 MB podía fallar al arrancar, primero con el fondo y después al preparar las listas | Aligeramos la presentación, creamos las rutas según se necesitan y leemos las listas por partes. |
| Una lectura fallida podía hacer que Favoritos pareciera vacío | Si falla la lectura, se bloquea la escritura de esa lista. Añadimos guardado por etapas, respaldo y recuperación. |
| Los menús iban lentos incluso cuando la galería estaba debajo de otra ventana | Sacamos la descompresión del dibujo de cada fotograma y separamos el espacio para la selección del que prepara la siguiente imagen. |
| Desaparecía una fila al navegar o al elegir cajas JAP | Separamos las casillas visibles de los huecos en memoria. Corregimos la altura reservada a los títulos y el cálculo de las cajas japonesas pequeñas. |
| El salvapantallas saltaba en plena navegación | La cruceta mantenida cuenta como actividad. El minuto empieza al soltar el mando. |
| Pantallazo al volver de Pixel a Classic con Jumper Pak | Redujimos el juego de caracteres y preparamos Classic y Atkinson al arrancar. Podéis cambiar de fuente conservando la galería. |
| En 4 y 8 MB la ficha pasaba de caja a portada a distinta velocidad | Unificamos la transición de medio segundo y mantenemos la imagen anterior mientras llega la nueva. |
| Se solapaban las ayudas de los botones y costaba leer las fichas en el CRT | Medimos cada texto con la fuente activa, ampliamos la ficha y usamos los colores del mando. |
| La música se entrecortaba al cargar carátulas o cambiar de biblioteca | Damos prioridad al audio. La primera visita lee el directorio por tandas y las siguientes reutilizan el catálogo durante la sesión. |

### ¿De dónde hemos sacado tanta RAM?

Solo para ordenar alfabéticamente los favoritos se reservaba espacio para **una segunda lista de 2.048 juegos**. Al ordenar sobre la lista que ya teníamos recuperamos **96 KiB**. Y al pasar de 116 a 20 bytes por entrada de galería recuperamos **otros 192 KiB**. ¡En una Nintendo 64 con 4 MB, cada uno de esos recortes se nota!

**Balance hasta la v1.3.0** · Desde la v0.1.1-beta.2 FULL la parte fija del programa ha pasado de **1.742.332 a 1.208.820 bytes**. Son **533.512 bytes menos, un 30,6 %**. Los cuatro temas, la pestaña Archivos y los indicadores se incluyen en la cifra actual.

| Momento del desarrollo | Qué medimos | Ahorro en esa comparación |
| --- | --- | ---: |
| v0.1.1-beta.2 → beta.3 | Parte fija del programa, de 1.742.332 a 1.143.612 bytes | **584,7 KiB · 34,36 %** |
| v1.0.0 · Arranque | Reserva de la presentación de 8 MB, de 614.608 a 75.728 bytes. El logo también cabe con 4 MB | **526,25 KiB** |
| v1.1.0 → v1.1.1 | La antigua Classic sola necesitaba 793.168 bytes. Classic y Atkinson juntas usan 117.664 | **659,7 KiB** |
| v1.1.1 → v1.1.2 | Leemos la ficha del juego elegido en el idioma activo. El final de la memoria estática retrocedió | **12.224 bytes** |

**Estas cifras no se suman.** Algunas comparan versiones sucesivas y otras corresponden a momentos distintos del uso de la consola. El 30,6 % compara la parte fija de dos compilaciones LNR. Tomamos esa beta como referencia porque de ella conservamos una medición comparable. La RAM libre mientras navegáis varía con la colección, la música y las imágenes cargadas.

<details>
<summary><strong>Ver el desglose técnico, el tamaño de la ROM y las pruebas</strong></summary>

- **Parte fija.** Sumamos las secciones de código, datos y memoria estática sin inicializar del ejecutable ELF. La [compilación de v1.2.0](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/50393119244/job/155476028322) da 733.784 + 178.324 + 271.392 = 1.183.500 bytes. La [v1.3.0](BUILD-VERSIONS.md#stable-130) da 751.480 + 185.444 + 271.896 = 1.208.820 bytes. Son 25.320 bytes más que en la v1.2.0, de los que 504 corresponden a BSS. La ROM creció 16.384 bytes hasta 45.826.048. En v0.1.1-beta.3 el ahorro era mayor. Parte de ese espacio se aprovechó después para incorporar nuevas funciones.
- **Primeros recortes.** Además de los 192 y 96 KiB anteriores, el búfer para transferencias de EverDrive X pasó de 128 a 8 KiB en la FULL para SC64. Reutilizar el área temporal de la galería al copiar archivos recuperó otros 32 KiB. Todo ello ya cuenta en el ahorro de la beta.3.
- **Listas dinámicas.** Pasar de 48 a 40 bytes por registro en Favoritos e Historial ahorra 16,5 KiB para 2.048 + 64 entradas. Las 445 descripciones se leen bajo demanda.
- **Espacio en la tarjeta.** Las 401 contraportadas apenas se leían incluso con zoom. Al retirarlas y aplicar el resto de cambios de v1.1.0, el fichero del menú bajó 4,5 MiB respecto a v1.0.0. Quedaron intactas 722 cajas 3D, 765 portadas, 428 cartuchos 2D, 429 cartuchos 3D y 415 logos.
- **El coste de añadir música.** La ROM de v1.2.0 ocupa 45.809.664 bytes. Creció 2.326.528 bytes frente a v1.1.2, mientras el final de la memoria estática avanzó 14.176 bytes. Los dos temas integrados comparten decodificador y se reproducen por bloques.
- **Cómo lo probamos.** En PC se comprobaron 1.328.400 posiciones de desplazamiento con seis calibraciones, 40.000 cambios de fuente y 100 alternancias entre ambos bucles, entre otras pruebas. Después probé el menú en Nintendo 64 con los dos Paks y el conversor en Windows.

[Mediciones originales](BUILD-VERSIONS.md#memory-comparison) · [Pruebas en consola](BUILD-VERSIONS.md#stable-130) · [Historial de compilaciones](BUILD-VERSIONS.md) · [Cómo reproducir el binario](ARTWORK.md#reproduce-v130)

</details>

## English

> [Public beta v1.3.1-beta.3](GUIA-1.3.1-beta.3.md#english) · [Download FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.3/N64ever-LNR-v1.3.1-beta.3-FULL-SC64.zip). B cancels a move and A or START saves. The ROM tested with both Paks retains its `v1.3.1-b2-move.1-FULL` label. See also [video output](GUIA-1.3.1-beta.2.md#english). The walkthrough includes stable v1.3.0.

**[Download the FULL menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-FULL-SC64.zip)** · [Windows x64 music converter](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-Conversor-Windows-x64.zip) · [Installation and controls](GUIA-1.3.0.md#english) · [Latest release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0)

I wanted choosing a game on my Nintendo 64 to feel like browsing a shelf of game boxes. The two pictures at the top show GoldenEye selected in both menus. They are PC recreations of the original N64FlashcartMenu file browser and the LNR gallery. N64ever introduced the cover grid, libraries and game information. I started the LaNaveRETRO fork after running into memory crashes, repeated SD reads and long waits when scrolling back to covers I had just seen.

- **One SummerCart64 FULL build for both memory configurations.** I tested it on a real N64 with the Jumper Pak and Expansion Pak. The stable release keeps the exact tested menu, including its internal `v1.3.0-beta.1-FULL` label. The 4 MB configuration caches up to 40 display-sized covers and uses native art for zoom. With 8 MB it can keep up to 56 original images. The [fixed program footprint](BUILD-VERSIONS.md) is down 30.6% from the LNR v0.1.1-beta.2 baseline.
- **Browse by cover.** Enjoy 2,759 built-in images, 445 English and Spanish game entries, adjustable zoom, separate gallery, detail and launch artwork, a moving screensaver, Classic and Atkinson fonts and optional rumble. Small square tiles and small Japanese portrait boxes fit five across and three down.
- **Start playing.** Power off, back up your menu, settings and saves, then replace only `sc64menu.n64` at the microSD root. From the welcome screen press Z to browse, hold B on a game to add it to Favorites and press START to return. In the gallery, A opens the game card and START launches directly.
- **Switch views.** [Modern, Classic, Premium and Retrowave](#temas) share the same 5 × 3 small grid. In beta.3, tap B to move a favorite. B cancels, A or START saves. Stable v1.3.0 also uses B to place. Tap B in a library to toggle its star. Press L from Favorites for Files. Pause on an N64 game to preview its built-in artwork.
- **[Screen and theme](screenshots/v1.3.0/tema-en.png).** Toggle hardware, sound indicators and menu FPS independently. [Calibrate the CRT](screenshots/v1.3.0/crt-en.png) with the D-pad and save with A. I observed about 30 FPS on both Paks with brief dips toward 20 during rapid scrolling. These readings describe the menu only. [Bilingual screen index](GUIA-1.3.0.md#vistas).
- **Make it yours.** Press Z and then L for [Settings](screenshots/v1.3.0/ajustes-en.png). [Sound and rumble](screenshots/v1.3.0/musica-en.png) cycles through two built-in loops, SD music and Off. Place MP3 or converted WAV64 tracks in `/menu/n64ever/music/`. The tested Windows converter is included in FULL and available separately.

<a name="codigo"></a>

## Código, versiones y créditos / Source and credits

- [Última estable y notas de lanzamiento](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/latest) · [Todas las versiones](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases) · [Historial de cambios](CHANGELOG.md)
- [Fuentes completas / Full source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-source.tar.gz) · [SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/SHA256SUMS.txt) · [Compilación y procedencia del arte](ARTWORK.md) · [GitHub Actions](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/workflows/release-n64ever-stable.yml)

Para compilar, usad el paquete **`-source.tar.gz`** de la publicación. Incluye las imágenes y dependencias que faltan en los archivos automáticos de GitHub. / Use the named source archive for the complete artwork and pinned dependencies.

**[Contadme qué tal os va en vuestra Nintendo 64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues)**. Si algo falla, indicad la versión, el Pak que lleváis, qué estabais haciendo y, si podéis, adjuntad una foto.

Original [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by NetworkFusion, Polprzewodnikowy and contributors (V0.3.2). N64ever by Bjerreman and contributors. Base fork [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork). Artwork input [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2). [N64ever-LNR](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR) by PaPer-DJ / LaNaveRETRO (2026). Thanks to the libdragon community and all contributors.

Classic uses Firple by negset. Atkinson uses a menu adaptation of Atkinson Hyperlegible Bold by Braille Institute of America, with 59 supplemental Firple glyphs. [Font licenses and credits](ARTWORK.md#fonts).

Software is licensed under GNU AGPL-3.0 ([LICENSE.md](LICENSE.md), [NOTICE](NOTICE)). Artwork and other third-party materials retain their respective rights and licenses. See [ARTWORK.md](ARTWORK.md) and the original documentation. No commercial game ROMs are distributed. This software is provided without warranty.
