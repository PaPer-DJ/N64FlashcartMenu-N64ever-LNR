N64ever-LNR   |   v2.0.0-beta.26   |   FULL para SummerCart64
LaNaveRETRO   ·   PaPer-DJ   ·   Beta pública para pruebas   ·   30/12/2026
=========================================================================
CASTELLANO                                          English guide below

¿Os acordáis de elegir un juego por la caja? Pues ahora enciendes la
Nintendo 64, buscas esa misma caja, ves una foto de la partida que dejaste
ayer y vuelves a la curva donde te quedaste. Todo desde el mando. ¡Y en
la consola de siempre!

LO ÚNICO QUE NECESITAS COPIAR ES sc64menu.n64 EN LA RAÍZ DE LA MICROSD.

Si ya usabas el menú, conserva tus ajustes y guarda una copia del menú
anterior y de tus partidas antes de sustituirlo. Esta edición es de prueba.

sc64menu.n64    46.497.792 bytes    SHA-256
57984099ec8c76d391ef029f15696d330b1bf54df08d1b8818fdcd25161657c4

Código fuente de esta beta con instrucciones en BUILD-SOURCE.txt
https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/N64ever-LNR-v2.0.0-beta.26-source.tar.gz

PRUEBA OPCIONAL DEL VISOR   /   Sin juegos ni emuladores

Copia la carpeta Extras/Prueba-LNRA a la raíz de la tarjeta. En Archivos
elige cada .lnra. Tras medio segundo verás su miniatura. A amplía la
imagen y B vuelve al listado. Ambas muestran las mismas montañas azules.
Si falla alguna, anota si pone CI8 o RGBA16. El conversor genera .lnra.
El menú acepta también .lnrs con cabecera y datos LNR1 o LNR2 válidos.

LA NOVEDAD DE LA BETA.26   /   Tu colección al volver a encender

En Archivos, abre con A una ficha de NES y deja que aparezca la sinopsis.
Cuando termine la actividad de la tarjeta, apaga y vuelve a encender.
Abre otra ficha del mismo sistema. El menú puede ir directo a la entrada
del juego gracias al índice que guardó en /menu/cache/gamelists/.

El índice ocupa 24 bytes más 4 por ROM. Se comprueba antes de reutilizarlo
y se reconstruye cuando cambia la colección o se detecta un fallo.
En RAM caben hasta 6 índices con 4 MB o 12 con 8 MB, según el tamaño de
las listas. Sin espacio para escribir, puedes seguir consultando fichas.

Si avanzas hasta una portada que ya se estaba leyendo, el menú aprovecha
lo leído. Prueba también a volver con B desde una ficha que hayas abierto
con la carátula CI8 ya visible. Las imágenes se conservan solo en RAM.

Con L y R elige una pestaña. A abre antes de medio segundo y B cancela.

FICHAS DE EMULADORES

Deja gamelist.xml junto a las ROM de cada sistema. Si el campo path dice
./Demo (USA).zip y tienes Demo (USA).nes, pulsa A en Archivos. También
sirve .7z para una ROM como Demo.sfc o Demo.smc. Conserva los puntos,
espacios y etiquetas de región o revisión. Puedes dejar el XML como está.
El juego se ejecuta desde la ROM descomprimida.

Si el nombre nativo figura en la lista, tiene prioridad. Si hay dudas
entre dos referencias de igual prioridad, se omite la ficha externa.
Comprueba que haya texto en desc. Usa C arriba y abajo para leerlo.
La primera consulta puede tardar mientras se crea el índice.

En Archivos, detente medio segundo para iniciar la carga de una portada
nueva. Con 8 MB el menú puede recordar hasta 16 carátulas CI8, incluidas
las cuatro que prepara por delante. Con 4 MB reduce la reserva. Prueba a
retroceder varios juegos. Las imágenes en memoria aparecen sin la espera.

Para Demo.nes sirve media/boxes/Demo.lnra. Pulsa Z sobre la ROM y elige
Carátulas de emuladores. Con A pasas entre los tipos que se encontraron
y No. Para entrar en media activa Mostrar ocultos en Archivos y partidas.
También se reconocen las carpetas Named_* de Libretro, junto a las ROM,
dentro de media o en /thumbnails/Sistema y /RetroArch/thumbnails/Sistema.
Sistema debe coincidir con el nombre de la carpeta de las ROM.
Wheel agrupa wheel, wheels y Named_Logos. Marquesina agrupa marquee,
marquees y Named_Titles. El menú recupera las preferencias Logo y
Título de la beta.22. No hace falta mover ni reconvertir las imágenes.

En el PC abre Tools/LNR-Cover-Converter/LNR-Caratulas.html. Preparar un
ZIP conserva los originales. Actualizar la microSD puede sustituir los
PNG directamente. Revisa los destinos y marca la copia en media.png
si quieres conservarlos. Ambas casillas empiezan desmarcadas.
Consulta el LEEME.txt del conversor y las páginas 32 a 36 del manual.

Al renombrar, L y R mueven el cursor. B o Borrar quitan una letra.
Vaciar limpia el campo. Intro o START confirman y Z cancela.
Las galerías omiten subcarpetas media y conversiones .z64 reconocidas de
PCE64 v0.1. Esos juegos se abren en Archivos. Actualiza la biblioteca
como se indica en el apartado 02. Tus favoritos se mantienen.

01    INSTALACIÓN Y ACTUALIZACIÓN
-------------------------------------------------------------------------

1. Con la N64 apagada haz una copia de la tarjeta al PC. Incluye la ROM
   del menú anterior, /menu, /saves, las partidas junto a tus juegos y
   /lnr-savestates, /lnr-paks, /lnr-screenshots. Conserva también las
   rutas antiguas /savestates-lnr, su subcarpeta paks y /screenshots-lnr.
2. Descomprime el ZIP en el ordenador. Sustituye solo sc64menu.n64 en la
   raíz de la microSD. Si la tarjeta funciona, conserva formato, carpetas
   y firmware. En una nueva, usa MBR con FAT32 o exFAT compatible.
3. Añade tus juegos propios descomprimidos. ROMS/N64 es un ejemplo. Si
   ya los tienes organizados, déjalos donde están. El menú integra el
   catálogo gráfico de N64. Juegos, emuladores e IPL se aportan aparte.
4. Expulsa la microSD con seguridad, colócala en el SummerCart64 y arranca.
   En Ajustes > Sistema y créditos > Información y créditos comprueba la
   versión. Espera al final de las escrituras antes de apagar.
5. Para volver a otra versión, conserva los avances nuevos por separado.
   Recupera el menú anterior junto a su copia de partidas. Una versión
   antigua podría rechazar un estado creado por la rama actual.

02    EL PRIMER JUEGO
-------------------------------------------------------------------------

  L / R            Cambia de pestaña. Busca Archivos.
  A / B            Entra en una carpeta o sube un nivel.
  Mantén B         En Archivos, sobre una ROM N64, añádela a Favoritos.
  START            En Archivos vuelve a la galería. En la galería juega.
  A                En la galería abre la ficha. Otra pulsación juega.
  Z                Acciones de Juego, Colección y Ajustes.

En Favoritos con orden manual pulsa B para mover una caja. A o START
confirma y B cancela. En una biblioteca, B cambia la marca de favorito.
C izquierda y derecha saltan por inicial. C arriba y abajo pasan páginas.
Al saltar de letra, las carátulas que faltan esperan medio segundo.

Sobre una carpeta pulsa Z. Crear galería N64 reúne juegos y subcarpetas.
Fijar en Archivos conserva la navegación por directorios. Puedes cambiar
el nombre de la pestaña sin mover los archivos.

Si has borrado o añadido juegos desde el PC, entra en Z > Ajustes >
Sistema y créditos > Mantenimiento > Refrescar juegos. B conserva los
accesos perdidos de Favoritos e Historial si solo habías movido archivos.

03    QUÉ PUEDO HACER CON CADA PAK
-------------------------------------------------------------------------

  4 MB   Jumper Pak. Galería FULL, fichas, música, Archivos y opciones de
         imagen del menú. El panel del IGR se puede consultar. Se conserva
         la imagen original del juego. Cada ROM mantiene sus requisitos.
  8 MB   Expansion Pak. Añade los ajustes de sesión en títulos compatibles
         y los perfiles De-Blur para ediciones reconocidas. Algunas ROM
         requieren los ajustes originales o excluyen ciertos accesorios.

En una ficha, C izquierda y derecha cambian De-Blur si aparece en amarillo.
Desactivado, Activado y AA + Tramado equivalen a Original, Mejorada y
Máxima. Si eliges General en Opciones del juego heredas el valor común.
Comprueba tu edición sin subir nada en Docs/Galeria.html. La opción de
vídeo 480i Suavizado solo trata la presentación del menú.

04    GUARDA UN MOMENTO Y VUELVE A ÉL
-------------------------------------------------------------------------

Con 8 MB, selecciona una ROM N64 compatible. Pulsa Z > Juego > Savestates
y menú IGR. Activa Guardado instantáneo y empieza con dos ranuras.
Prueba sin parches ni trucos, con nitidez Original. Deja ROM de 64 MB /
flash desactivado salvo que necesites ese modo especial. Escribe en la
flash de datos del cartucho y excluye la memoria virtual.

DURANTE LA PARTIDA, CON EL MANDO 1 Y EL IGR CERRADO

  Acción           Clásicos                     Alternativos
  Abrir el IGR     R + Z + START                L + Z + START
  Guardar          L + R + cruceta arriba       L + R + C abajo
  Cargar           L + R + cruceta abajo        L + R + C arriba
  Salir            Z + START + C abajo          Z + START + C abajo

Suelta los botones antes de confirmar la salida. A o START vuelve al menú
sin guardar un estado nuevo. B abre el IGR por si quieres guardar antes.

8BitDo 64 de 2,4 GHz. Prueba Alternativos. Si mantienes L + R + cruceta
arriba unos cinco segundos, el receptor cambia entre memoria y vibración.

DENTRO DEL IGR

  L / R            Estados y Opciones.
  Z / A            Guarda en una ranura activa o carga la partida elegida.
  C izquierda      Mantén para ampliar. Suelta para regresar a la lista.
  C derecha        En Estados, pide borrar. A confirma y B cancela.
  B / START        Vuelve al juego si no hay una confirmación abierta.

En Opciones tienes EXIT, Guardar y salir, Borrar estado, Cruceta Digital y
Cámara libre. Velocidad y Sonido dependen de Cámara lenta y avance. Puedes
mover el Pak virtual si lo preparaste antes del arranque. Para Guardar y
salir elige primero la ranura. Reanuda con la misma versión y la misma ROM.

DE VUELTA EN LA GALERÍA

Busca el disquete de la caja. Pulsa A para abrir la ficha y C arriba en
Saves. Elige por fecha y captura. Mantén C izquierda para ampliar.

  A                Inicia desde el estado elegido.
  START            Solo aquí solicita borrar. Suelta el botón.
  A o START        Durante la pregunta, borra definitivamente la ranura.
  B                Cancela. Sin pregunta pendiente, vuelve a la ficha.

Espera a que termine el recuento para borrar. Una ranura gris está
inactiva. Una disponible ya tiene espacio y se llena desde el IGR.
Cada archivo reserva unos 8,02 MiB. Dos ranuras ocupan unos 16,05 MiB.
Al llenar la última se piden dos más para el próximo arranque. Deja al
menos 33 MiB libres para esa ampliación, más margen para fotos y extras.
Al borrar se revisan las reservas finales sin renumerar las partidas.
No borres archivos .stN a mano. Una reserva puede parecer una partida.

05    TRES IDEAS PARA ESTRENARLO
-------------------------------------------------------------------------

  • Prueba en Mario Kart 64 la opción Activar Cruceta Digital. Si el juego
    necesita sus funciones originales, vuelve a ponerla en OFF en el IGR.
  • Para una foto activa Capturas PNG en la ROM. Pulsa L + R + Z en el
    juego o START en Cámara libre. Vuelve al menú y deja que exporte los
    PNG. pending.bin es una reserva común de 8 MB de origen. Consérvala.
  • Activa Inicio directo a juego si sueles jugar al mismo título. B al
    encender lo cancela una vez. Mantén START desde el encendido para
    desactivar el inicio directo. En una prueba de vídeo sin señal, espera
    cinco segundos sin confirmar y se recuperará el modo anterior.

06    LECTURAS Y EXTRAS EN EL ORDENADOR
-------------------------------------------------------------------------

  GUIA-RAPIDA.pdf                De la instalación a la primera partida.
  Manual-N64everLNR.pdf          112 páginas. Mandos y combos en 71-74.
  Docs/Galeria.html              Visor local y consulta de perfiles De-Blur.
  Docs/README.md                 Atajos por tarea y mapa de la documentación.
  Docs/Estados.md                Uso, recuperación y traslado de partidas.
  Docs/Nitidez.md                Modos, procedencia y límites de De-Blur.
  Docs/Compatibilidad.md         112 ediciones con perfil de imagen.
  Docs/CHANGELOG.txt             Historia del proyecto y recorrido de betas.
  Docs/SHA256SUMS.txt            Huellas de los demás archivos del paquete.
  Tools/                         Conversores de música y carátulas para PC.
  Extras/                        Fuente japonesa, ejemplo de medios e INI.
  Licenses/CREDITOS.txt          Autoría, licencias y referencias.

Conserva Docs/Screenshots junto a Galeria.html. Las vistas de PC incluyen
escenas de ejemplo. La foto del CRT y las referencias históricas llevan
su procedencia en el manual.

Gracias a quienes dieron vida a N64FlashcartMenu, N64ever, SummerCart64,
libdragon y SC64SS. También a quienes han probado cada cambio delante de
una N64 de verdad. Una cosa es que compile. Otra es que te apetezca
quedarte jugando. ¡Nos vemos en la siguiente carrera!

PaPer-DJ   /   LaNaveRETRO
https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR

=========================================================================
ENGLISH    /    FULL for SummerCart64    /    Public pre-release beta.26
=========================================================================

Use L/R to highlight a tab. Only the last one opens after 0.5 seconds.
A opens it now and B cancels. Highlighting a subfolder in Files preserves
recent previews. In Files, moving onto a cover being prefetched lets the
reader finish the same job. Open a visible CI8 cover with A. B returns
to the cached preview.

To check the viewer, copy Extras/Prueba-LNRA to the card root. In Files,
select either .lnra file for a preview. Press A to enlarge and B to return.
Both samples show the same blue mountains. No emulator or game is needed.

Keep gamelist.xml next to your emulator ROMs. A path such as ./Demo.zip
can identify Demo.nes. A .7z reference also works. Native names take
priority and ambiguous matches are skipped. Launch the extracted ROM.
The first scan saves offsets under /menu/cache/gamelists/ when possible.
A valid index survives a restart. XML files stay untouched. Files can
remember up to 6 lists in RAM on 4 MB or 12 on 8 MB, within 32 or 64 KiB
respectively. Use C up/down to scroll the synopsis.
With 8 MB, Files can cache up to 16 CI8 previews including four ahead.

Files waits 0.5 seconds before loading a new preview. Recent emulator
artwork can still appear immediately. Keep media beside your games.
Show hidden items reveals the folder. Its Windows hidden flag is fine.
Press Z on an emulator ROM. A cycles through detected types and Off.
Libretro Named_* folders work under media, beside ROMs or in the matching
system folder under /thumbnails or /RetroArch/thumbnails.
Wheel includes Named_Logos. Marquee includes Named_Titles. Existing
Logo and Title preferences are mapped automatically on load.
The converter can now replace PNG files locally. Both checkboxes start
off. Enable the media.png backup before confirming replacement to keep
the PNG originals. Use ZIP mode to leave the source untouched.
When renaming, L/R move the cursor. B or Delete removes one character.
Clear empties the field. START or Enter accepts. Z cancels.
Gallery scans skip media folders and recognized PCE64 v0.1 .z64 files.
These games are still available in Files. Refresh existing libraries.

Open Manual-N64everLNR.pdf in the ZIP root. See pages 71-74 for controls.
On the 8BitDo 64 2.4G, holding L + R + D-pad up for about five seconds
changes receiver mode. Choose the alternative shortcuts to avoid this.

1. With the console off, back up your whole card. Include the old menu,
   /menu, /saves, saves next to ROMs, all /lnr-* folders, /savestates-lnr
   including paks, and /screenshots-lnr. Keep your current folders.
2. Extract on your computer. Copy ONLY sc64menu.n64 to the card root.
   Eject safely and insert the card before turning on the console. Do not
   interrupt writes. Restore older software together with matching backups.
3. Supply your own uncompressed games. Use L/R to open Files. Hold B over
   an N64 game to add it to Favorites. START in Files returns to the gallery.
   A opens a game card and START in the gallery starts the game.
4. Press Z on a folder to pin it in Files or create an N64 gallery.
   Use C left/right for letter jumps and C up/down to change pages.
   After editing the card on a PC, refresh games under System and credits,
   Maintenance. Keep missing shortcuts if you only moved games.
5. The FULL gallery works with 4 or 8 MB. In-game features require an
   Expansion Pak and a compatible game on SummerCart64. Enable instant
   saving under the game's Z menu. Start with two slots and no patches,
   cheats, sharpness override or flash staging. Leave room on the card.
6. On controller 1, use R + Z + START for Classic shortcuts or L + Z +
   START for Alternate shortcuts. In the IGR use Z to save, A to load
   and hold C left to zoom. C right asks to delete. Only A confirms.
   B cancels. Z + START + C down in the game opens the exit prompt.
   Release the buttons. A or START exits without saving. B opens the IGR.
7. Look for the disk icon, open the card with A and press C up for Saves.
   A loads the selected state. Hold C left for zoom. Once scanning ends,
   START asks to delete. Release it and press A or START again to delete.
   B cancels. The game's own saves and virtual Pak are separate.
8. Keep pending.bin until screenshots have been exported. Do not delete
   .stN files by hand. A reserved slot can look like a used one. Each slot
   costs about 8.02 MiB. Keep a backup of your normal game saves as well.

For art, code, data and licensing details see Licenses/CREDITOS.txt.
Complete build sources, including submodules and BUILD-SOURCE.txt
https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/N64ever-LNR-v2.0.0-beta.26-source.tar.gz

sc64menu.n64    46,497,792 bytes    SHA-256
57984099ec8c76d391ef029f15696d330b1bf54df08d1b8818fdcd25161657c4
