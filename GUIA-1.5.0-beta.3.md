# N64ever-LNR · v1.5.0-beta.3

**LaNaveRETRO · Beta pública para SummerCart64 · 20 de diciembre de 2026**

## Instalar y volver a la estable

1. Guarda en el ordenador el `sc64menu.n64` que utilizas y una copia de la carpeta `menu` de la microSD, incluidas las partidas.
2. Copia únicamente el nuevo **sc64menu.n64** a la raíz de la tarjeta y conserva el resto de tu instalación. Expulsa la tarjeta con seguridad. El menú se identifica como `v1.5.0-beta.3-FULL`.
3. Para volver a la v1.4.0, recupera el binario anterior. Guarda antes una copia del nuevo archivo de ajustes, ya que las versiones anteriores pueden descartar las pestañas de carpeta al guardar. Si quieres recuperar también tu configuración original, repón desde la copia los archivos de ajustes, favoritos y bibliotecas. Conserva las partidas más recientes.

Esta edición FULL lleva las carátulas de N64 integradas. Usa la microSD de SummerCart64. Los emuladores y las ROMs los aporta cada usuario.

## Elige una sola imagen para cada vista

En **Archivos**, selecciona una ROM emulada y pulsa **Z → Carátulas de emuladores**. También puedes ir a **Ajustes → Archivos y partidas → Carátulas de emuladores**. Usa izquierda o derecha para cambiar de opción. El ajuste es global. Al pulsar **A** desde el explorador verás una única imagen centrada junto a los datos del juego. Si prefieres ver el logotipo en grande, elige **Wheel**.

| Selector | Explorador |
|---|---|
| ![Selector de imágenes en Wheel](screenshots/v1.5.0-beta.3/selector.png) | ![Vista previa de Wheel](screenshots/v1.5.0-beta.3/explorador.png) |

| Portada | Mix2 | Wheel |
|---|---|---|
| ![Ficha con portada](screenshots/v1.5.0-beta.3/portada.png) | ![Ficha con montaje](screenshots/v1.5.0-beta.3/mix2.png) | ![Ficha con logotipo](screenshots/v1.5.0-beta.3/wheel.png) |

Las vistas están generadas en PC a 640 × 480 con las rutinas del menú y datos de ejemplo. En el ZIP encontrarás la carpeta **Ejemplo** con las imágenes y el XML de esta demostración. Añade tu propia ROM en una carpeta de prueba vacía. Las instrucciones están en **Ejemplo/LEEME.txt**.

## Organiza tus sistemas en la microSD

### Una imagen junto a las subcarpetas de media

Para **SuperNaboBros.nes** basta con guardar una de las imágenes de esta tabla. Funciona incluso sin XML ni subcarpetas. Se utiliza el nombre completo del archivo hasta el último punto.

| Prioridad | Ruta de ejemplo |
|---|---|
| ROM | `/ROMS/nes/SuperNaboBros.nes` |
| 1 | `/ROMS/nes/media/SuperNaboBros.png` |
| 2 | `/ROMS/nes/media/SuperNaboBros.jpg` |
| 3 | `/ROMS/nes/media/SuperNaboBros.jpeg` |
| Después | Las subcarpetas de Portada o Mix2 según tu preferencia |

La imagen directa tiene prioridad con Portada y con Mix2. Si falta o no es compatible, el menú continúa buscando. El ajuste **No** desactiva todas las imágenes de emuladores. Con **Wheel**, si hay logotipo en `media/wheel/`, este tiene prioridad incluso cuando hay una imagen directa. Para dar prioridad al montaje de Mix2, retira o renombra la imagen directa.

### Ocultar .BAK y otros nombres que empiezan por punto

En **Z → Ajustes → Archivos y partidas → Mostrar ocultos** elige **No**. Se ocultan tanto carpetas como archivos, también dentro de subcarpetas y en la lista de contenido de ZIP. Por ejemplo, desaparecen `.BAK`, `.config.txt` y `._Demo.nes`. Un punto intermedio como el de `Demo.v2.nes` se conserva. Elige **Sí** para volver a verlos. El filtro afecta a la presentación y conserva todos los archivos.

### Fijar ROMS en la barra superior

1. Desde **Archivos**, selecciona la carpeta ROMS sin entrar en ella. Pulsa **Z → Fijar carpeta**. Cierra el menú con B o Z.
2. Pulsa **L** desde Archivos para ir a la última carpeta fijada. La pestaña ROMS lleva el mismo icono de carpeta que Archivos. **L y R** recorren las pestañas. **A** abre una subcarpeta y **B** sube un nivel. En la raíz de la pestaña, B vuelve al directorio anterior de Archivos.
3. Para quitar la pestaña, pulsa **Z → Desfijar carpeta** sobre ROMS en su directorio original. También puedes pulsar **Z → Desfijar esta pestaña** estando dentro. Si la carpeta se ha movido o eliminado, la pestaña permite desfijarla con Z. El contenido de la microSD se conserva.

| Opción | Uso |
|---|---|
| Fijar carpeta | Hasta ocho pestañas con icono de carpeta, después de las bibliotecas y antes de Archivos. Se abre el directorio con sus archivos y subcarpetas. |
| Fijar como biblioteca | Galería de carátulas de N64 que reúne los juegos de sus subcarpetas. |
| Accesos rápidos | Hasta seis direcciones en Colección, sin añadir pestañas. |

Las carpetas fijadas se guardan en `/menu/config-lnr.ini`, dentro de la sección `quick` con claves `tab1` a `tab8`. Cada ruta se guarda relativa a la microSD y admite hasta 255 bytes. La copia de seguridad de la colección incluye esos ajustes. Si una pestaña apunta a una carpeta que empieza por punto, quedará oculta hasta que vuelvas a mostrar los elementos ocultos. El explorador mantiene una sola lista de archivos en memoria.

![ROMS como pestaña del explorador](screenshots/v1.5.0-beta.3/carpetas.png)

## De Archivos a la ficha de una ROM

El ajuste se guarda en `/menu/config-lnr.ini`, sección `menu`, clave `emu_art`. Al actualizar se conservan los valores anteriores. El menú se detiene en la primera imagen válida.

| Opción | Orden de búsqueda por nombre dentro de media/ |
|---|---|
| Portada · 1 · inicial | Raíz → box2dfront → mix2 → wheel |
| Mix2 · 2 | Raíz → mix2 → box2dfront → wheel |
| Wheel · 3 | wheel → raíz → box2dfront → mix2 |
| No · 0 | Sin imágenes. La ficha conserva los datos y la sinopsis disponibles. |

Solo al abrir la ficha se consultan también las rutas del XML. En Portada y Mix2 se prueba `image` antes de recurrir al logotipo y `marquee` como último recurso. En Wheel se prueba `marquee` tras buscar el logo por nombre, antes de la imagen directa. En este modo `image` es el último recurso. Si no hay imágenes válidas, la ficha permite iniciar igualmente el emulador.

La vista previa espera unos **240 ms** de reposo y da prioridad al audio. Si solo existe el logotipo, se muestra solo. La ficha identifica el emulador y mantiene visible el nombre real de la ROM. **A o START** inicia el juego, **B** vuelve a la carpeta y **C ↑/↓** o la cruceta desplazan una sinopsis larga. Puedes iniciar o volver mientras se completan los datos.

### Ejemplo de carpeta para NES

| Archivo en la microSD | Uso |
|---|---|
| `/roms/nes/Demo (USA).nes` | ROM sin comprimir |
| `/roms/nes/gamelist.xml` | Un catálogo para las ROMs de esa carpeta |
| `/roms/nes/media/box2dfront/Demo (USA).png` | Portada frontal |
| `/roms/nes/media/mix2/Demo (USA).jpg` | Composición |
| `/roms/nes/media/wheel/Demo (USA).png` | Logotipo, preferiblemente transparente |

Cambia solo la extensión final y conserva espacios, puntos y etiquetas como (USA). La carpeta del sistema puede tener cualquier nombre. Cada carpeta de ROMs se consulta por separado. Se admiten **PNG sin entrelazar** y **JPEG estándar secuencial** (.jpg o .jpeg) de hasta 2048 × 2048. Como punto de partida para el Jumper Pak, prueba imágenes de 320 a 640 píxeles de ancho. Las imágenes pequeñas y sencillas reducen el trabajo de la consola. JPEG progresivo, WebP y vídeo quedan fuera de esta beta. Puedes conservar `media/videos` en la tarjeta.

La lectura del XML empieza al abrir la ficha y avanza por bloques hasta encontrar la ruta. Un juego al final de un catálogo muy largo puede tardar algo más en mostrar los datos. El lector acepta entradas como esta en UTF-8.

```xml
<?xml version="1.0" encoding="UTF-8"?>
<gameList>
  <game>
    <path>./Demo (USA).nes</path>
    <name>Demo LNR</name>
    <desc>Una aventura bajo las estrellas.</desc>
    <developer>LaNaveRETRO</developer>
    <releasedate>19900503T000000</releasedate>
    <genre>Aventura</genre>
    <players>1-2</players>
    <image>./media/box2dfront/Demo (USA).png</image>
    <marquee>./media/wheel/Demo (USA).png</marquee>
  </game>
</gameList>
```

El campo `path` debe coincidir con la ROM de la misma carpeta, con o sin `./`. Si falta `developer`, se utiliza `publisher`. Se muestra el año de `releasedate`. Las rutas locales de `image` y `marquee` dentro de `media/` sirven de reserva en la ficha. Para ver también la imagen en el explorador, usa los nombres del ejemplo. Las descripciones muy extensas se acortan para limitar el uso de RAM. Si faltan datos o una imagen falla, la ROM sigue disponible.

### Sistemas que reconoce el menú

| Sistema | Extensiones | Archivo que debe existir en /menu/emulators/ |
|---|---|---|
| NES · Famicom | .nes | neon64bu.rom |
| SNES · Super Famicom | .sfc, .smc | sodium64.z64 |
| Game Boy | .gb | gb.v64 |
| Game Boy Color | .gbc | gbc.v64 |
| Master System · Game Gear · SG-1000 | .sms, .gg, .sg | smsPlus64.z64 |
| Fairchild Channel F | .chf | Press-F.z64 |

Cada emulador conserva su compatibilidad, sus requisitos de memoria y su salida de vídeo.

## Galería de Nintendo 64

- **Pestañas.** La guía + Biblioteca aparece mientras no haya bibliotecas de N64. Al fijar una biblioteca desde Archivos con Z, aparece su nombre en el lugar de la guía. Puedes añadir las demás desde Archivos. La guía reaparece al desfijar la última.
- **Cabecera.** Se ha retirado el separador entre la memoria y la hora o los FPS. Se mantiene la alineación con los gatillos para CRT, el logo centrado y la cuadrícula pequeña de 5 × 3.
- **Ficha.** La marca de compatibilidad pertenece al juego. Si además hay un accesorio compatible conectado, su icono se ilumina en verde. La fila de mandos refleja las conexiones actuales y el máximo de jugadores conocido. Bajo la sinopsis se indican los requisitos o recomendaciones de memoria. El selector multijugador queda pendiente.

![Pestañas de biblioteca y Archivos](screenshots/v1.5.0-beta.3/biblioteca.png)

## Colección y favoritos

En la galería abre **Z → Colección**. Usa L y R para cambiar de pestaña del menú.

| Acción | Cómo funciona |
|---|---|
| Buscar juego | Busca en la pestaña activa por título o archivo. A escribe, L borra y Z alterna teclado y resultados. Arriba y abajo recorren los resultados, izquierda y derecha avanzan de cuatro en cuatro. A en un resultado o START salta a su carátula. B cancela. |
| Sorpréndeme | Propone un juego de esa pestaña e intenta evitar repeticiones recientes. Z propone otro, A abre la ficha, START inicia y B sale de la propuesta. |
| Gestionar favoritos → Vista temporal A-Z | Cambia la presentación de Favoritos. B o Z sale y recupera el orden manual. La opción de ordenar una vez sí guarda los cambios. |
| Gestionar favoritos → Deshacer último movimiento | Recupera la última colocación manual de esta sesión si la lista sigue siendo la misma. Para mover, B recoge, A o START coloca y B cancela. |
| Gestionar favoritos → Comprobar rutas de ROMs | Revisa las rutas bajo petición. Si falta un archivo, A lo busca por nombre en la SD. Compara la ruta completa antes de aceptar con A, especialmente si hay duplicados. R busca otra coincidencia, Z salta y B sale. |

Desde **Archivos → Z → Colección → Accesos rápidos** puedes guardar hasta seis carpetas. Selecciona una carpeta o sitúate en un archivo para guardar el directorio actual. A abre un acceso y START permite quitarlo con confirmación. Las carpetas siguen en la SD.

![Búsqueda en la pestaña](screenshots/v1.5.0-beta.3/buscar.png)

## Pantalla y tema

Las siete filas tienen iconos. **Salida de vídeo** distingue, entre otras opciones, **480i** de **480i Suavizado**. Con PAL a 50 Hz también se distingue el entrelazado suavizado.

En **Perfiles de imagen** tienes tres memorias independientes, CRT, LCD y Personal. Ajusta la señal, PAL60, los márgenes y el desplazamiento. Sobre el perfil pulsa **START** y confirma para guardarlo. **A** sobre un perfil vacío permite guardarlo y sobre uno existente lo prueba. Tienes cinco segundos para confirmar con **START**. B, Z o el final de la cuenta recuperan el ajuste anterior. Son perfiles del menú.

![480i Suavizado y ajustes](screenshots/v1.5.0-beta.3/pantalla.png)

## Copia de seguridad y diagnóstico

En **Ajustes → Sistema y créditos → Mantenimiento → Copia de seguridad**, exporta a `/menu/n64ever/collection.lnr`. Contiene ajustes, favoritos y bibliotecas. Las partidas, el historial y los juegos quedan fuera. Guarda también una copia en el ordenador. Para restaurar, confirma la recuperación y reinicia cuando lo pida. Al siguiente arranque se sustituyen los tres archivos de la colección. Prueba la restauración en una tarjeta duplicada y evita apagar durante la escritura.

En la galería abre **Ajustes → Sistema y créditos → Consola y accesorios → Diagnóstico de galería**. START reinicia los contadores e inicia el muestreo de memoria. Vuelve a la galería, recórrela y consulta de nuevo las cifras. El intervalo entre llamadas al mezclador sirve para investigar el audio. La escucha en consola sigue siendo decisiva.

## Prueba propuesta en tu N64

1. Empieza con el Jumper Pak y la música activa. Recorre una biblioteca grande en ambos sentidos, vuelve a Favoritos y alterna pestañas. Compara el sonido, las pausas y la ocupación de carátulas con la v1.4.0.
2. Fija ROMS y prueba L y R. Alterna Mostrar ocultos, comprueba el efecto en .BAK y prueba una imagen directamente en media/ y luego en box2dfront. En Archivos, recorre deprisa una carpeta real de NES. Detente, abre una ficha, sal antes de terminar la lectura y vuelve a entrar. Comprueba Portada, Mix2, Wheel, No, una ROM sin imágenes, un juego al final del XML y el lanzamiento del emulador.
3. Comprueba en el CRT la hora, los FPS y el primer mando. Guarda tu calibración, prueba otra y espera cinco segundos. Después guarda el segundo perfil para el LCD.
4. Prueba buscar, jugar al azar, ordenar temporalmente y deshacer un movimiento. Para probar rutas y restauración usa copias de prueba.
5. Repite con Expansion Pak. Las vistas de PC incluyen datos de ejemplo. La velocidad, el audio, el arranque real y el encuadre del televisor quedan pendientes de validación física.


## English

Back up `sc64menu.n64`, your `menu` folder and saves. Replace only `sc64menu.n64` in the microSD root. The current stable release is [v1.4.0](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.4.0).

Highlight an emulated ROM in Files and press **Z → Emulator artwork**. Choose **Front**, **Mix2**, **Wheel** or **Off**. The preview and launch card each display a single image. Front and Mix2 check `media/Demo.png`, `.jpg` and `.jpeg` first for `Demo.nes`. Wheel prefers `media/wheel/Demo.png`. Missing or unsupported artwork falls back to another available image. Off keeps the game information. The card reads local `gamelist.xml` metadata on demand. A or START launches the emulator and B returns to Files. Try the included **Ejemplo** folder with your own ROM.

Use Z on a directory to pin it as a folder tab. L/R switch tabs. Pinning a directory as an N64 library creates a cover gallery instead. Search, random selection, temporary sorting and move undo are under Collection. Test display profiles with START within five seconds. Back up your collection before trying a restore. The collection backup includes settings, favorites and libraries. Keep a separate copy of saves.
