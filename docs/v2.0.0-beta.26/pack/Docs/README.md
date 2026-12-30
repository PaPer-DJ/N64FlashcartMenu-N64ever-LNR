# N64ever-LNR · De la caja a la partida

**LaNaveRETRO · v2.0.0-beta.26 · FULL para SummerCart64 · Beta pública para pruebas · 30 de diciembre de 2026**

Cuando empezó esto, quería encender la Nintendo 64 y elegir un juego como cuando miraba las cajas en el videoclub. Ahora puedo encontrar un disquete junto a la carátula, ampliar la foto de una carrera y volver a aquella curva. Y si me apetece probar con la cruceta, cambio el control sobre la marcha. ¡Menudo viaje desde aquel primer pantallazo en el tubo!

[Guía rápida](../GUIA-RAPIDA.pdf) · [Manual de 112 páginas](../Manual-N64everLNR.pdf) · [Galería sin conexión](Galeria.html) · [Historia de las versiones](CHANGELOG.txt)

![Galería de N64 con marcas de Favoritos y estados guardados](Screenshots/14-Galeria.png)

*Vista de la beta.18 generada en PC. La distribución y las imágenes reales dependen del juego, el equipo y tus preferencias.*

## Empieza por aquí

Con la N64 apagada, haz una copia de la tarjeta y descomprime el paquete en el PC. **Copia solo sc64menu.n64 a la raíz**. Conserva el menú anterior en el ordenador. La beta.26 conserva los ajustes anteriores y admite los dos formatos .lnra.

## Verifica el visor sin usar ninguna ROM

Copia la carpeta [Prueba-LNRA](../Extras/Prueba-LNRA/LEEME.txt) que encontrarás en Extras a la raíz de la tarjeta. Abre esa carpeta en Archivos. Las dos carátulas muestran las mismas montañas azules. Una usa una paleta CI8 y la otra color directo RGBA16. Tras medio segundo aparece la vista previa. Pulsa A para ampliar y B para volver.

Si ves el paisaje, abre también tu propia carátula con A. Si esa imagen se ve directamente pero falta al seleccionar la ROM, comprueba los nombres, la carpeta media y el ajuste Portada. El conversor genera .lnra. La beta.26 también entiende un archivo llamado .lnrs si ya contiene datos nativos LNR1 o LNR2. Al buscar la portada de una ROM, esta variante se prueba al final.

## Tu colección de EmulationStation

Coloca **gamelist.xml en la misma carpeta que las ROM descomprimidas** de cada sistema. Desde Archivos, pulsa A para abrir la ficha. La referencia se busca en el campo path. El título visible de la ficha puede tener otro nombre.

| Ruta en el XML | ROM en la microSD | Resultado |
|---|---|---|
| ./Demo (USA).zip | Demo (USA).nes | Se recuperan los metadatos |
| ./Viaje.7z | Viaje.sfc | Se recuperan los metadatos |
| ./Viaje.7z | Viaje.sfc y Viaje.smc juntas | Se omite la referencia ambigua |
| ./Demo (USA).zip | Demo (Europe).nes | Se mantienen separadas las regiones |

Si existe una entrada con el nombre nativo, gana frente al archivo comprimido. Para cada tipo se prefiere la ruta local frente a una que conserve directorios de otro equipo. A igual prioridad, dos coincidencias se descartan. Conserva los sufijos de revisión, los espacios y los puntos del nombre. El menú abre la ROM seleccionada y nunca extrae archivos del ZIP o 7z.

El índice se prepara por partes en la memoria de la consola. La primera ficha puede tardar si el XML es grande. Las siguientes consultan la posición de cada entrada. Si falta la sinopsis, comprueba el campo desc. El lector conserva hasta 3071 bytes de texto en UTF-8. Recorre los tramos con C arriba y abajo. Para probarlo sin tocar tu colección, consulta el [ejemplo](../Extras/Ejemplo-EmulationStation/LEEME.txt).

## Volver a una colección

Al dejar el cursor quieto, el menú puede empezar a leer gamelist.xml. Al abrir la primera ficha completa la búsqueda de rutas en bloques de hasta 16 KiB. Así conserva la prioridad del nombre nativo incluso si la entrada está al final del XML.

Después del primer recorrido completo, el menú crea un archivo .lni en **/menu/cache/gamelists/** por carpeta. Guarda las posiciones de las fichas. Para una colección de 500 ROM, el archivo ocupa 2.024 bytes más el redondeo de la tarjeta al tamaño del clúster. Cada ficha sigue leyendo su propio texto desde el XML.

| Equipo | Índices recientes en RAM | Presupuesto total |
| --- | ---: | ---: |
| Jumper Pak de 4 MB | Hasta 6 | 32 KiB |
| Expansion Pak de 8 MB | Hasta 12 | 64 KiB |

Al volver se comprueban la carpeta, los nombres de las ROM y el tamaño y fecha del XML. Si el índice sigue en RAM, se usa al instante. Al encender de nuevo, se comprueba la copia de la tarjeta. Los archivos dañados o incompletos se descartan. Si cambia la ruta de un juego en la posición guardada, el lector vuelve a buscarla.

Si no hay espacio, la tarjeta está protegida o falta memoria para la copia, se puede seguir consultando el XML. Para forzar un nuevo recorrido, con la consola apagada elimina en el ordenador solo los índices .lni de esa carpeta de caché. Los originales gamelist.xml quedan intactos.

## Pestañas de la pantalla principal

Con L o R se marca el destino y aparece una barra de medio segundo. Cada pulsación reinicia la cuenta. Las pestañas intermedias se saltan sin abrir sus carpetas ni preparar sus galerías. A abre antes la elegida. B cancela. Si regresas a la pestaña inicial durante el recorrido se conserva la vista original. Las direcciones, Z y START también terminan la espera y se consumen al entrar, para evitar acciones sobre un juego que aún no se ha mostrado.

## Archivos en la beta.26

Señalar una carpeta como saves o el propio gamelist.xml conserva las carátulas de la lista actual. Abrir la carpeta, cambiar de vista o usar el visor de una imagen suelta puede liberar esa memoria.

Al detenerte, el menú prepara las carátulas siguientes en la dirección del recorrido. Si ya hay una imagen en memoria, se muestra sin esperar. Si seleccionas una imagen que se estaba precargando, su lectura continúa con prioridad. Con la portada CI8 ya visible, entra con A y vuelve con B. La portada elegida y las imágenes que disponen de memoria propia se conservan. El espacio compartido con el texto de la ficha puede tener que rellenarse de nuevo.

| Formato de la colección | Con 8 MB | Con 4 MB |
|---|---|---|
| .lnra CI8 | Hasta 16, incluidas 4 por delante | Hasta 4 |
| .lnra RGBA16 | Hasta 8, incluidas 2 por delante | Hasta 3 |
| PNG o JPEG | Hasta 6, incluida 1 por delante | Hasta 2 |

Son límites para colecciones de un solo formato. La reserva crece cuando hace falta y baja si hay poca memoria. Cambiar de carpeta o de vista libera las imágenes adicionales. Las imágenes se mantienen únicamente en RAM. El índice de fichas sí puede sobrevivir a un apagado.


- **Navegación.** Una carátula sin preparar mantiene la espera de 0,5 s. Al pasar por una ya cargada, las siguientes pueden prepararse tras 65 ms de reposo. Mantener la dirección pulsada o saltar por letra frena las lecturas. El audio sigue teniendo prioridad. Si la imagen de emulador sigue en memoria, vuelve al instante. El tamaño se consulta en la lista. El nombre sigue en el pie.
- **Carpetas.** Coloca la portada de Demo.nes en media/Demo.lnra. La carpeta media se oculta en la lista de forma predeterminada. Se lee incluso con el atributo oculto de Windows. Para verla, activa Ajustes > Archivos y partidas > Mostrar ocultos.
- **Teclado.** Al cambiar el nombre, usa L y R para colocar el cursor. A escribe. B o Borrar eliminan el carácter anterior. Vaciar limpia el campo. START o Intro aceptan. Z cancela. Si cambias la ROM de nombre, revisa su imagen y los datos asociados.
- **Colecciones mixtas.** Las galerías omiten subcarpetas media y conversiones .z64 que llevan las marcas de PCE64 v0.1. Desde Archivos puedes seguir abriendo esos juegos. Otras conversiones pueden figurar como N64. Si la biblioteca ya existía, usa Z > Colección > Revisar biblioteca o Ajustes > Sistema y créditos > Mantenimiento > Refrescar juegos.

Un PNG de 400 × 400 sigue teniendo 160.000 píxeles aunque ocupe muy poco en la tarjeta. El lector conserva los índices de color de los PNG de 8 bits y convierte solo las muestras necesarias. Para evitar la descompresión PNG usa la salida Nativo CI8 del conversor de la beta.19. El perfil 200 × 240 permite 200 × 200 para una imagen cuadrada.

## Las carpetas de tu colección

En Archivos pulsa Z sobre un juego de emulador. A recorre las opciones disponibles del sistema actual y No. La vista previa y la ficha comparten la preferencia. Con una categoría incompleta puede faltar la imagen de algún juego. Puedes volver a entrar en la carpeta para repetir la detección.

| Opción | Carpeta dentro de media |
|---|---|
| Portada | boxes, box2dfront o Named_Boxarts |
| Imágenes | images |
| Wheel | wheel, wheels o Named_Logos |
| Mix1 o Mix2 | mix1 o mix2 |
| Caja 3D | box3d |
| Captura | screenshot, screenshots o Named_Snaps |
| Marquesina | marquee, marquees o Named_Titles |
| Media | Archivos directamente en media |

El menú agrupa los antiguos ajustes Logo y Título en Wheel y Marquesina. Se conserva tu selección. Si hay imágenes de ambos formatos para el mismo juego, se usan primero wheel o wheels y marquee o marquees. Cuando falta la imagen, se prueba la carpeta correspondiente de Libretro. Puedes conservar las carpetas y las carátulas que ya tienes.

Con [Libretro](https://github.com/libretro-thumbnails/libretro-thumbnails) las cuatro carpetas Named_* también pueden estar junto a los juegos o en /thumbnails/Sistema y /RetroArch/thumbnails/Sistema. Usa el nombre exacto de la carpeta de ROMs como Sistema. Para una carpeta GB, por ejemplo, sirve /thumbnails/GB/Named_Boxarts/Demo.png. Se contempla la sustitución de & por _ en nombres de imagen. El menú no interpreta las listas .lpl. Las carpetas video, videos y videonormalized se reconocen para uso futuro.

## Convertir directamente en la tarjeta

En el conversor elige **Actualizar la microSD** y selecciona ROMS o un sistema. Revisa los archivos detectados. Para conservar cada PNG, activa primero **Conservar los originales en media.png**. Marca **Convertir y sustituir** y da permiso de escritura. Sin la copia opcional se elimina cada PNG después de verificar el .lnra. Se omiten los destinos existentes. Consulta la [guía del conversor](../Tools/LNR-Cover-Converter/LEEME.txt) antes de empezar.

## Cómo probar una carátula CI8

Abre el [conversor local](../Tools/LNR-Cover-Converter/LNR-Caratulas.html) y elige una copia de tu carpeta media. Prueba **200 × 184** con la misma portada en CI8, RGBA16 y PNG. En **Comparar**, los botones permiten alternar la vista y ver el tamaño de cada archivo. Descarga el ZIP y copia una variante cada vez. Los dos nativos se llaman igual. El [manual](../Manual-N64everLNR.pdf#page=35) explica la prueba de ida y vuelta con música.

## Recorrido del menú

| Lo que quieres hacer | Cómo llegar | Manual |
|---|---|---|
| Descubrir las aportaciones de LNR | De la galería a Mario Kart 64 con cruceta | [2–3](../Manual-N64everLNR.pdf#page=2) |
| Consultar los mandos y los combos | Original y 8BitDo 64 de 2,4 GHz | [71–74](../Manual-N64everLNR.pdf#page=71) |
| Preparar la tarjeta | Conserva /menu, todas las partidas y las rutas antiguas y nuevas de estados | [11–12](../Manual-N64everLNR.pdf#page=11) |
| Crear una galería | Archivos → Z sobre la carpeta → Crear galería N64 | [19–22](../Manual-N64everLNR.pdf#page=19) |
| Saltar por letras | C izquierda y derecha en Favoritos, galerías N64 y Archivos | [27](../Manual-N64everLNR.pdf#page=27) |
| Actualizar los juegos | Ajustes → Sistema y créditos → Mantenimiento → Refrescar juegos | [28](../Manual-N64everLNR.pdf#page=28) |
| Preparar carátulas externas | [Conversor de carátulas](../Tools/LNR-Cover-Converter/LNR-Caratulas.html) y [ejemplo de medios](../Extras/Ejemplo-EmulationStation/LEEME.txt) | [31–36](../Manual-N64everLNR.pdf#page=31) |
| Encender y jugar | Ajustes → Inicio y salvapantallas → Inicio directo a juego | [43–44](../Manual-N64everLNR.pdf#page=43) |
| Entender la precarga de cajas | Prioridad de las filas y pausa de A/Z | [39–40](../Manual-N64everLNR.pdf#page=39) |
| Ajustar CRT o LCD | Ajustes → Pantalla y tema → Salida de vídeo | [47–52](../Manual-N64everLNR.pdf#page=47) |
| Probar De-Blur | C izquierda o derecha en una ficha con perfil | [57–58](../Manual-N64everLNR.pdf#page=57) |
| Poner música | Ajustes → Sonido y vibración. [Conversor de Windows](../Tools/LNR-Music-Converter/LEEME.txt) | [61–64](../Manual-N64everLNR.pdf#page=61) |
| Guardar en plena partida | Z → Juego → Savestates y menú IGR | [67–78](../Manual-N64everLNR.pdf#page=67) |
| Gestionar partidas | A en la galería → C arriba en Saves | [79–86](../Manual-N64everLNR.pdf#page=79) |
| Usar la cruceta o la cámara | IGR → Opciones | [87–88](../Manual-N64everLNR.pdf#page=87) |
| Elegir P1, P2, P3 o P4 | Memoria virtual → puerto con mando | [89–90](../Manual-N64everLNR.pdf#page=89) |
| Guardar fotos en PNG | Activa Capturas PNG en la ROM. En el juego pulsa L + R + Z | [91–92](../Manual-N64everLNR.pdf#page=91) |
| Pasar partidas a otra tarjeta | Copia las carpetas completas del juego | [93–96](../Manual-N64everLNR.pdf#page=93) |
| Consultar Datel, emuladores o discos | Opciones avanzadas y ajustes de la ROM | [97–100](../Manual-N64everLNR.pdf#page=97) |
| Recuperar la colección | Mantenimiento → Copia de ajustes y colección | [102](../Manual-N64everLNR.pdf#page=102) |

## El mando cambia con la pantalla

| Pantalla | A | START | B |
|---|---|---|---|
| Galería en reposo | Ver ficha | Jugar | Mover en Favoritos o cambiar la estrella en una biblioteca |
| Ficha de N64 | Jugar | Jugar | Volver |
| Saves con un estado elegido | Reanudar | Pedir borrado | Volver a la ficha |
| Pregunta de borrado en Saves | Borrar | Borrar con una nueva pulsación | Cancelar |
| IGR en Estados sobre una partida | Cargar | Regresar al juego | Regresar al juego |
| Pregunta de borrado en IGR | Borrar | No confirma | Cancelar |
| Pregunta de salida del juego | Salir sin crear un estado | Salir sin crear un estado | Abrir el IGR |

Para guardar en el IGR pulsa **Z**. Para borrar desde Estados pulsa **C derecha**, suelta y confirma con **A**. Mantén **C izquierda** en cualquiera de las dos listas para ampliar la miniatura.

## Qué depende de la memoria

Con **Jumper Pak, 4 MB**, disfruta de la colección FULL y de sus ajustes. El IGR queda en modo de consulta y se conserva la imagen original del juego. Con **Expansion Pak, 8 MB**, puedes activar las funciones de sesión en títulos compatibles. Las mejoras de nitidez tienen su propia lista de ediciones.

- [Estados, copias, traslado y almacenamiento](Estados.md)
- [Comprobar el perfil de una ROM en el navegador](Galeria.html#perfiles)
- [Qué hace cada modo de nitidez](Nitidez.md)
- [Listado de ediciones con perfil De-Blur](Compatibilidad.md)
- [Autoría, licencias y referencias](../Licenses/CREDITOS.txt)
- [Huellas SHA-256 de los archivos](SHA256SUMS.txt)

Las capturas del visor se leen de la carpeta Screenshots. Mantén la estructura al descomprimir. El visor funciona en el ordenador sin subir ROMs ni consultar servidores. Para continuar en castellano o en inglés está el [LEEME de la raíz](../LEEME-README.txt).
