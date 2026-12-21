# N64ever-LNR · v1.5.2 estable

**LaNaveRETRO · SummerCart64 FULL · Jumper Pak y Expansion Pak**  
[English](#english) · [Cambios por versión](docs/estable/CHANGELOG.md) · [Créditos y código fuente](docs/estable/Creditos.md)

**Copia solo `sc64menu.n64` a la raíz de la microSD.** Deja `Docs`, `Tools`, `Extras` y `Licenses` en el ordenador.

[Descargar FULL Docs R1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-FULL-SC64-Docs-R1.zip) · [Guía rápida · 8 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Guia-Rapida.pdf) · [Manual de usuario · 52 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Manual-de-Usuario.pdf) · [LEEME en texto](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/LEEME-README.txt)

Si ya usas la edición estable v1.5.2, conserva tu instalación. R1 añade la documentación y mantiene el mismo menú. Para ampliar las capturas abre `Docs/Galeria.html` después de descomprimir el paquete completo.

## Instalar o actualizar

1. Apaga la consola. Guarda en el ordenador una copia del menú anterior, la carpeta `menu` y tus partidas.
2. Descomprime el ZIP en el ordenador. Sustituye el archivo `sc64menu.n64` de la microSD. Conserva el resto de la tarjeta.
3. Expulsa la tarjeta con seguridad, colócala en el cartucho y enciende la N64.

**¿Vienes de la beta.4?** Sustituye también `sc64menu.n64`. Esta compilación muestra **N64ever-LNR v1.5.2 ESTABLE** al abrir Información y créditos. La pantalla en inglés indica **N64ever-LNR v1.5.2 STABLE**. Conserva `/menu/config-lnr.ini` y tus datos de colección.

Para volver atrás, apaga la consola y repón tu anterior `sc64menu.n64`. Conserva las partidas más recientes.

## Guía rápida

| Quiero… | Ir a |
|---|---|
| Añadir o mover un favorito y pasar de página | [Controles](#controles) |
| Usar carátulas para emuladores | [Portada, Mix2 y Wheel](#emuladores) |
| Buscar, ordenar o guardar una copia | [Colección y perfiles](#coleccion) |
| Fijar o quitar una biblioteca o una carpeta | [Bibliotecas y Archivos](#bibliotecas) |
| Ver las 15 carátulas o cambiar de tema | [Galería](#caratulas) |
| Entender los iconos y cambiar el reloj por los FPS | [Mandos e indicadores](#mandos) |
| Ajustar los márgenes de mi televisor o probar 480i suavizado | [Calibración y vídeo](#video) |
| Leer las sinopsis o activar Atkinson | [Fichas y tipografía](#fichas) |
| Mostrar nombres en japonés | [Fuente opcional](#japones) |
| Escuchar música o ajustar el Rumble Pak | [Música y vibración](#musica) · [Conversor de Windows](docs/estable/Conversor.md) |
| Conservar mis preferencias | [Archivos de configuración](#ajustes) |

*Vistas de los menús generadas en PC a 640 × 480 con las rutinas y fuentes de la v1.5.2. El arranque y el salvapantallas conservan las últimas referencias disponibles. La colección, los accesorios, la fecha y los FPS son ejemplos. El efecto del suavizado se aprecia en la señal de la consola.*

<a id="controles"></a>
## Empezar y moverte por la galería

| Bienvenida | Añadir una biblioteca |
|---|---|
| ![Bienvenida](screenshots/v1.5.2/bienvenida.png) | ![Añadir una biblioteca](screenshots/v1.5.2/anadir.png) |

Al arrancar por primera vez, **A** cambia el idioma y **Z** abre Archivos. Entra en una carpeta con **A**, mantén **B** sobre un juego y vuelve a Favoritos con **START**. Pulsa **L** desde Favoritos para ir directamente a Archivos.

| Botón en la galería | Acción |
|---|---|
| Cruceta o stick | Selecciona una carátula. |
| L / R | Cambia de pestaña. |
| A | Abre la ficha. En la ficha, A inicia y B vuelve. |
| START | Inicia el juego directamente. |
| B en Favoritos con orden manual | Recoge una caja. Desplázala con la cruceta. B cancela y devuelve la caja a su sitio. A o START la colocan. |
| B en una biblioteca | Añade o quita el juego de Favoritos. |
| C ↑ / ↓ | Pasa de página conservando la posición cuando es posible. En una cuadrícula de 5 × 3, puedes saltar del juego 7 al 22 y volver al 7. |
| C ← / → | En Ini/Fin, va al primer o último juego. En A-Z, salta a la inicial anterior o siguiente con juegos. |
| Z | Abre las opciones. Con un juego seleccionado, pulsa después L para entrar en Ajustes. |

[Mover y cancelar](screenshots/v1.5.2/mover.png) · [Ordenar favoritos](screenshots/v1.5.2/orden.png) · [Opciones del juego](screenshots/v1.5.2/opciones.png)

Si mantienes C, el desplazamiento se acelera por etapas. El pie de pantalla indica el modo de navegación. A-Z funciona en Favoritos ordenados alfabéticamente y en bibliotecas cuyas iniciales están agrupadas en orden.

En el panel Z, **L y R** cambian de pestaña. **A** abre una opción o cambia un valor, **B** vuelve y **Z** cierra el panel.

[Juego](screenshots/v1.5.2/juego.png) · [Colección](screenshots/v1.5.2/coleccion.png) · [Ajustes](screenshots/v1.5.2/ajustes.png)

| Biblioteca | Salto por inicial |
|---|---|
| ![Galería de una biblioteca](screenshots/v1.5.2/biblioteca.png) | ![Inicial G y posición](screenshots/v1.5.2/salto-az.png) |

<a id="bibliotecas"></a>
## Bibliotecas y Archivos

Cuando aún no hay bibliotecas, **+ Biblioteca** te lleva con A a Archivos. Sitúate sobre una carpeta sin abrirla y pulsa Z. La franja inferior explica qué hará la opción seleccionada.

**Fijar una carpeta.** Elige **Fijar Carpeta (Nueva Pestaña)** sobre ROMS. Con L/R tendrás un acceso directo a sus archivos y subcarpetas. Puedes fijar hasta ocho carpetas y seguir usando la pestaña general de Archivos. Para retirarla, usa Z sobre la carpeta original y elige **Desfijar carpeta** o pulsa Z dentro de la pestaña y elige **Desfijar esta pestaña**.

| Carpeta en Archivos | Nueva pestaña ROMS |
|---|---|
| ![Cómo fijar ROMS](screenshots/v1.5.2/fijar-carpeta.png) | ![ROMS en la barra superior](screenshots/v1.5.2/carpeta-fijada.png) |

**Fijar una biblioteca.** Selecciona la carpeta en Archivos sin entrar en ella y pulsa **Z → Fijar Biblioteca (Nueva Galería)**. Si cambias su contenido durante la sesión, usa **Colección → Revisar biblioteca**.

**Desfijar una biblioteca.** Ve a su pestaña con L/R. Pulsa Z y, desde la primera fila, pulsa ↑ para saltar a **Desfijar biblioteca**. Confirma el nombre con A. La opción inicial es Cancelar. Baja a **Desfijar** y pulsa A. La carpeta y sus juegos permanecen en la tarjeta. También puedes hacerlo en una biblioteca vacía.

| Acción en la biblioteca | Confirmación de la pestaña |
|---|---|
| ![Acción en la biblioteca](screenshots/v1.5.2/desfijar.png) | ![Confirmación de la pestaña](screenshots/v1.5.2/confirmar.png) |

[Carpeta seleccionada](screenshots/v1.5.2/fijar-biblioteca.png) · [Biblioteca vacía](screenshots/v1.5.2/vacia.png) · [Gestión de carpetas](screenshots/v1.5.2/gestionar.png) · [Acciones sobre un archivo](screenshots/v1.5.2/archivo.png) · [Carpeta e inicio](screenshots/v1.5.2/carpeta-inicio.png)

**Favoritos en bloque.** Usa **Añadir carpeta a favoritos (Galería N64)** para añadir los juegos compatibles del directorio seleccionado. La acción inversa pide confirmación y mantiene las ROMs en la tarjeta. Para recorrer también las subcarpetas, elige una biblioteca. [Añadir](screenshots/v1.5.2/anadir-favoritos.png) · [Quitar](screenshots/v1.5.2/quitar-favoritos.png) · [Gestionar Archivos (MicroSD)](screenshots/v1.5.2/gestionar-microsd.png)

**Explorar la tarjeta.** A entra en una carpeta y B sube un nivel. Z sobre un fichero ordinario muestra las operaciones disponibles. START vuelve a la galería. El menú espera a que te detengas sobre un juego antes de cargar su vista previa. Para ocultar los tamaños, ve a **Ajustes → Archivos y partidas → Mostrar tamaños**.

Puedes guardar 2.048 favoritos, consultar los 64 últimos juegos y fijar hasta ocho bibliotecas de 1.024 juegos cada una. Los trucos Datel requieren Expansion Pak.

| Archivos con Jumper Pak | Archivos con el tema Retrowave |
|---|---|
| ![Archivos con 4 MB](screenshots/v1.5.2/archivos-4m.png) | ![Explorador Retrowave](screenshots/v1.5.2/retrowave-archivos.png) |

En **Ajustes → Archivos y partidas → Mostrar ocultos** elige **No** para esconder también carpetas y archivos que empiecen por punto, como `.BAK`. [Antes](screenshots/v1.5.2/ocultos.png) · [Después](screenshots/v1.5.2/filtrados.png)

<a id="emuladores"></a>
## Imágenes y fichas de emuladores

En **Archivos**, selecciona una ROM emulada y pulsa **Z → Carátulas de emuladores**. También puedes hacerlo en **Ajustes → Archivos y partidas**. El ajuste es global. Cambia con izquierda o derecha entre **Portada**, **Mix2**, **Wheel** y **No**. Se muestra una sola imagen en la vista previa y una en la ficha. Con No se conservan los datos del juego.

| Elegir imagen | Explorador |
|---|---|
| ![Selector de arte](screenshots/v1.5.2/selector.png) | ![Wheel en Archivos](screenshots/v1.5.2/explorador.png) |

| Portada | Mix2 | Wheel |
|---|---|---|
| ![Portada](screenshots/v1.5.2/portada.png) | ![Mix2](screenshots/v1.5.2/mix2.png) | ![Wheel](screenshots/v1.5.2/wheel.png) |

Si tienes `/ROMS/nes/Demo.nes`, utiliza el nombre completo del archivo sin su última extensión. Conserva los espacios, los puntos y la región si aparecen en el nombre.

| Opción | Primeras rutas de búsqueda |
|---|---|
| Portada o Mix2 | `/ROMS/nes/media/Demo.png`, `Demo.jpg` o `Demo.jpeg`, en ese orden |
| Portada sin imagen directa | `/ROMS/nes/media/box2dfront/Demo.png` |
| Mix2 sin imagen directa | `/ROMS/nes/media/mix2/Demo.jpg` |
| Wheel | `/ROMS/nes/media/wheel/Demo.png`, antes que las imágenes directas |

Si una imagen no es compatible o falta, se prueban alternativas. Para ahorrar memoria, prepara PNG sin entrelazar o JPEG estándar y evita imágenes enormes. No se reproducen vídeos.

**A** abre la ficha. El menú busca `gamelist.xml` en la carpeta de la ROM y muestra los datos disponibles. Revisa el emulador indicado y pulsa **A o START** para iniciarlo, o B para volver. La distribución incluye [un ejemplo sin juegos](docs/Ejemplo/LEEME.txt) con imágenes, estructura de directorios y XML. En el ZIP R1 está en `Extras/Ejemplo-EmulationStation`. Usa una carpeta de prueba en la tarjeta para conservar tus datos existentes. Cada sistema requiere su emulador compatible y tus propias ROMs.

<a id="coleccion"></a>
## Colección y perfiles

- **Buscar juego** filtra la pestaña activa. **Sorpréndeme** propone un juego de esa colección. [Ver búsqueda](screenshots/v1.5.2/buscar.png)
- **Gestionar favoritos** ofrece una vista A-Z temporal, deshacer el último movimiento manual de la sesión y comprobar rutas. Para buscar una ROM movida verifica el destino antes de guardar. [Ver gestión](screenshots/v1.5.2/orden.png)
- **Accesos rápidos** permite guardar hasta seis rutas sin ocupar pestañas. [Ver accesos](screenshots/v1.5.2/rapidos.png)
- **Sistema y créditos → Mantenimiento → Copia de seguridad** guarda los ajustes, favoritos y bibliotecas en `/menu/n64ever/collection.lnr`. Mantén una copia independiente de tus partidas. No apagues la consola durante la escritura. [Ver copia](screenshots/v1.5.2/copia.png)
- **Pantalla y tema** identifica el modo **480i Suavizado**. Guarda un perfil para cada televisor y confirma con START dentro de cinco segundos. [Modo suavizado](screenshots/v1.5.2/pantalla-suavizado.png) · [Perfiles](screenshots/v1.5.2/perfiles.png)

<a id="caratulas"></a>
## Personalizar la galería

Para ver **5 × 3 carátulas**, elige **Galería y carátulas → Diseño de galería → Pequeño + Cuadrado**. Puedes mantener los títulos visibles. Las cajas japonesas verticales en tamaño Pequeño también caben en tres filas.

El menú identifica el juego por el código interno de la ROM. Busca primero la imagen de la región elegida y recurre a otra disponible si hace falta. Puedes elegir presentaciones distintas para la galería, la ficha y la carga. En **Zoom de selección** tienes cuatro niveles de ampliación.

| Carátulas para todos los juegos | Ajuste de un título concreto |
|---|---|
| ![Carátulas para todos los juegos](screenshots/v1.5.2/galeria.png) | ![Ajuste de un título concreto](screenshots/v1.5.2/por-juego.png) |

[Diseño de galería](screenshots/v1.5.2/diseno.png) · [Región japonesa](screenshots/v1.5.2/japon.png) · [Elegir tema](screenshots/v1.5.2/tema.png)

En **Ajustes → Pantalla y tema → Tema**, A o derecha avanza e izquierda retrocede. Cierra con Z para comprobar el resultado. Puedes combinar los cuatro temas con cualquiera de las dos fuentes y con tu música preferida.

| Modern | Classic |
|---|---|
| ![Modern](screenshots/v1.5.2/modern-favoritos.png) | ![Classic](screenshots/v1.5.2/classic-favoritos.png) |
| **Premium** | **Retrowave** |
| ![Premium](screenshots/v1.5.2/premium-favoritos.png) | ![Retrowave](screenshots/v1.5.2/retrowave-favoritos.png) |

Con el salvapantallas activado, mantén **L + R durante 1,5 segundos** para verlo al momento.

[Presentación de arranque](screenshots/v1.5.2/arranque.png) · [Salvapantallas](screenshots/v1.5.2/salvapantallas.png) · [Inicio y tiempo de espera](screenshots/v1.5.2/inicio.png)

**¿Qué cambia con el Expansion Pak?** La edición FULL mantiene el diseño 5 × 3 con ambos Paks. Con 4 MB puede conservar hasta 40 copias adaptadas a las casillas. Con 8 MB puede guardar hasta 56 imágenes originales. La cantidad real depende del espacio disponible. El menú da prioridad a las carátulas visibles y anticipa las que vas a necesitar en la dirección del desplazamiento.

<a id="mandos"></a>
## Interpretar los indicadores

Los mandos están a la izquierda del logo. A la derecha se muestran memoria, música, efectos y hora o FPS.

| Indicador | Significado |
|---|---|
| Número de puerto azul o gris | Mando conectado o puerto libre. |
| Accesorio amarillo o azul | Rumble Pak o Controller Pak en ese puerto. |
| 4M gris / 8M rojo | Jumper Pak / Expansion Pak. |
| Nota y altavoz | Música y efectos de sonido. |
| Hora o FPS | Hora en formato de 24 horas cuando esté disponible, o rendimiento del menú. El contador desaparece al iniciar un juego. |

En **Ajustes → Pantalla y tema → Indicador superior derecho**, elige **Hora**, **FPS** o **Desactivado**.

[Hora](screenshots/v1.5.2/pantalla.png) · [Contador de FPS](screenshots/v1.5.2/contador.png) · [Indicador desactivado](screenshots/v1.5.2/oculto.png) · [Jumper Pak](screenshots/v1.5.2/jumper.png) · [Mandos en 1 y 3](screenshots/v1.5.2/puertos.png) · [Rumble Pak](screenshots/v1.5.2/rumble.png)

| Un mando en CRT | Cuatro puertos con accesorios |
|---|---|
| ![Alineación para CRT](screenshots/v1.5.2/crt.png) | ![Cuatro puertos](screenshots/v1.5.2/cuatro-paks.png) |

<a id="video"></a>
## Ajustar la imagen al televisor

En **Ajustes → Pantalla y tema → Calibración CRT**, mueve la imagen con la cruceta o el stick. C izquierda/derecha modifica la anchura y C abajo/arriba la altura. START recupera la vista previa centrada de 16 × 12. A guarda y B descarta. Los márgenes por lado admiten de 8 a 32 píxeles en horizontal y de 6 a 24 en vertical.

| Retícula de calibración | Prueba de 240p |
|---|---|
| ![Retícula de calibración](screenshots/v1.5.2/calibracion-crt.png) | ![Prueba de 240p](screenshots/v1.5.2/prueba.png) |

En **Salida de vídeo**, elige un modo y pulsa **A**. **Confirma con START en cinco segundos** si ves bien la imagen. Si desaparece la señal, espera a que se recupere el ajuste anterior. B cancela de inmediato.

| Consola | Entrelazado original | Entrelazado suavizado | Progresivo |
|---|---|---|---|
| NTSC | 480i | 480i | 240p |
| PAL a 50 Hz | 576i | 576i | 288p |
| PAL con Forzar PAL60 | 480i | 480i | 240p |

El suavizado mezcla líneas vecinas para reducir el parpadeo y mantiene la salida entrelazada. Si te cuesta leer el texto en 240p, prueba 480i suavizado. Forzar PAL60 aparece en consolas PAL. Los juegos y los emuladores inicializan su propia salida.

| Selector NTSC | Confirmación |
|---|---|
| ![Modos NTSC](screenshots/v1.5.2/ntsc.png) | ![Prueba de 480i suavizado](screenshots/v1.5.2/suavizado.png) |
| **PAL a 50 Hz** | **Forzar PAL60** |
| ![Modos PAL](screenshots/v1.5.2/pal.png) | ![Modos PAL60](screenshots/v1.5.2/pal60.png) |

<a id="fichas"></a>
## Leer las fichas y cambiar la letra

**Ajustes → Idioma y texto** permite alternar Classic y Atkinson Hyperlegible. La adaptación de Atkinson a 17 puntos se acerca al tamaño visual de Classic.

| Classic | Atkinson |
|---|---|
| ![Perfect Dark con Classic](screenshots/v1.5.2/perfect-dark-classic.png) | ![Perfect Dark con Atkinson](screenshots/v1.5.2/perfect-dark.png) |

En la galería se muestra el título con la región aparte. Los nombres largos empiezan a desplazarse al cabo de un segundo. En la ficha, el nombre del archivo se conserva en la última línea. Usa **C arriba/abajo** para leer una sinopsis larga.

- La marca verde indica compatibilidad con el accesorio. La cruz roja significa que el registro no la señala. El interrogante gris indica incertidumbre.
- **1 Player**, **2 Players Max.** o **4 Players Max.** indican el máximo local del juego. La cifra se mantiene aunque cambies de mando. Se omite si falta un dato fiable. Una modificación que reutilice la cabecera de otro juego puede heredar sus datos.
- La indicación bajo la sinopsis distingue entre memoria suficiente, recomendada y obligatoria.
- Al iniciar el juego aparecen la imagen ampliada, los mandos conectados, sus accesorios y la fecha disponible.

[Idioma y texto](screenshots/v1.5.2/idioma.png) · [Un jugador](screenshots/v1.5.2/super-mario-64.png) · [Dos jugadores](screenshots/v1.5.2/wave-race-64.png) · [Jugadores sin confirmar](screenshots/v1.5.2/sin-datos.png)

| Hasta cuatro jugadores | Expansion Pak obligatorio |
|---|---|
| ![GoldenEye 007](screenshots/v1.5.2/goldeneye.png) | ![Donkey Kong 64](screenshots/v1.5.2/donkey-kong-64.png) |

| Carga con cartucho | Carga con caja 3D |
|---|---|
| ![Carga con cartucho](screenshots/v1.5.2/carga.png) | ![Carga con caja 3D](screenshots/v1.5.2/carga-3d.png) |

<a id="japones"></a>
### Fuente opcional para nombres japoneses

Con la consola apagada, guarda la copia que tengas de `/menu/custom.font64`. Copia `Extras/Fuentes-Japonesas/Classic-JP.font64` del ZIP a la carpeta `menu` de la microSD y renombra la copia como `custom.font64`. Esta fuente tiene prioridad sobre las internas y consume más memoria. Se recomienda Expansion Pak. Para volver a las fuentes internas, retira la copia personalizada con la consola apagada.

<a id="musica"></a>
## Música y vibración

En **Ajustes → Sonido y vibración → Música**, pulsa A para recorrer **Andén de neón → Órbita 64 → Música de la SD → Apagada**. Las dos pistas integradas suenan en bucle.

La música viene apagada de fábrica. Los efectos de sonido y el Rumble Pak se ajustan por separado. En vibración **Completa**, el mando responde incluso al desplazar el cursor.

Para escuchar tu propia música, copia los MP3 o WAV64 sueltos en `/menu/n64ever/music/`. Puedes reproducirlos en orden, en aleatorio o repetir una pista. El [conversor para Windows x64](docs/estable/Conversor.md) prepara WAV64 a partir de MP3 y WAV.

| Sonido y vibración | Pistas de la microSD |
|---|---|
| ![Sonido y vibración](screenshots/v1.5.2/musica.png) | ![Pistas de la microSD](screenshots/v1.5.2/musica-sd.png) |

<a id="ajustes"></a>
## Conservar los ajustes

Guarda una copia de la carpeta `menu` y tus partidas antes de cambiar de versión.

| En la microSD | Función |
|---|---|
| `/menu/config-lnr.ini` | Preferencias de LNR. En la primera instalación se importan los valores compatibles de `/menu/config.ini` y se conserva el original. |
| `/menu/config-lnr.tmp` y `/menu/config-lnr.bak` | Escritura provisional y copia de recuperación de los ajustes. |
| `/menu/n64ever/` | Contiene `favorites.ini`, `history.ini` y `libraries.ini`. Otros menús compatibles pueden compartir estas listas. |

Si aparece un error de guardado, apaga la consola, guarda una copia de los archivos y revisa el espacio libre de la tarjeta antes de volver a intentarlo.

En **Ajustes → Sistema y créditos → Consola y accesorios** tienes acceso al Controller Pak, el reloj y la información del cartucho y de la N64. Desde **Mantenimiento** puedes restablecer los ajustes o borrar las listas de favoritos e historial. Comprueba qué lista estás modificando antes de confirmar.

[Archivos y partidas](screenshots/v1.5.2/partidas.png) · [Sistema y créditos](screenshots/v1.5.2/sistema.png) · [Consola y accesorios](screenshots/v1.5.2/accesorios.png) · [Mantenimiento](screenshots/v1.5.2/mantenimiento.png)

<a id="english"></a>
## English

1. Switch off and back up your previous menu, settings and saves. Extract the archive on your computer. Replace only `sc64menu.n64` at the microSD root. Keep the existing `menu` folder. Restore your earlier menu file to roll back. This release identifies itself as **N64ever-LNR v1.5.2 STABLE** in the English credits. Replace the menu binary even if you previously used the private beta.

   On the welcome screen press A for the language and Z for Files. Hold B over a game to add it to Favorites. START returns to the gallery.
2. L/R switch tabs. A opens the game card. START launches directly. In manual Favorites, B picks up a box, B cancels and A or START confirms. C up/down moves by page. C left/right goes to the ends or jumps between initials.
3. In Files, press Z on a folder and choose **Pin Library (New Gallery)** for N64 cover art or **Pin Folder (New Tab)** to browse files. To unpin it, press Z in that library, move up from the first row and confirm the library name. Your files stay on the card.
4. With a game selected, use **Z → L → Settings**. Set **Screen and theme** to show the clock, FPS or neither. In CRT calibration, use the D-pad to move the picture and the C buttons to resize it. Press A to save. Confirm a video mode with START within five seconds or wait to restore the previous signal.
5. The game card shows accessory support, local players when known, and memory guidance. Use C up/down to scroll the synopsis. Classic and Atkinson are under Language and text.
6. In Files, choose Front, Mix2, Wheel or Off for emulator artwork. Place matching images in `media` or its `box2dfront`, `mix2` and `wheel` subfolders. The game card reads the local `gamelist.xml` on demand.
7. Both built-in tracks loop. Put MP3 or WAV64 tracks directly in `/menu/n64ever/music/`. See the [converter guide](docs/estable/Conversor.md#english).

| Screen and theme | Video output |
|---|---|
| ![Indicator selector](screenshots/v1.5.2/pantalla-en.png) | ![NTSC modes](screenshots/v1.5.2/ntsc-en.png) |

[Historial de versiones](docs/estable/CHANGELOG.md) · [Créditos, licencias y verificación](docs/estable/Creditos.md) · [Proyecto en GitHub](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR)
