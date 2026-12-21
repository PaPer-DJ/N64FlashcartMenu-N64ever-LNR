N64ever-LNR   |   {version} ESTABLE   |   FULL para SummerCart64
LaNaveRETRO   ·   Edición documental {revision}   ·   {fecha}
==========================================================================

Enciende tu Nintendo 64, reconoce un juego por su caja y vuelve a jugar.
N64ever-LNR es un menú para SummerCart64 que convierte tu colección en
una galería. Puedes fijar carpetas, leer fichas, escuchar música y adaptar
la imagen al televisor, todo desde el mando.

Para instalar el menú solo necesitas sc64menu.n64.
Si ya tienes esta misma versión estable, puedes dejar tu tarjeta como está.
Esta edición actualiza las guías y la presentación de la descarga.

Abre GUIA-RAPIDA.pdf si quieres seguir los pasos con imágenes.
English installation and support notes follow the Spanish guide.


01   INSTALAR O ACTUALIZAR
--------------------------------------------------------------------------

Necesitas una Nintendo 64, un mando, un SummerCart64 y una microSD
compatible. Funciona con Jumper Pak (4 MB) y Expansion Pak (8 MB).
Los juegos, los emuladores externos y los archivos de sistema los aportas tú.

  1. Apaga la consola. Conecta la microSD al ordenador y guarda una copia
     de la tarjeta, incluidas las partidas y el menú anterior.

  2. Descomprime el ZIP en el ordenador. Abre la carpeta donde encuentres
     este texto. Copia sc64menu.n64 a la raíz de la tarjeta, el primer
     nivel que ves al abrirla. Si actualizas, sustituye solo ese archivo.

  3. Si empiezas desde cero, crea ROMS/N64 y guarda ahí tus juegos de N64
     sin comprimir. Si ya tenías una colección, deja las rutas como están.

     Ejemplo en Windows si la tarjeta es la unidad E

         E:\sc64menu.n64
         E:\ROMS\N64\Mi juego.z64
         E:\menu\                   (si ya existe, consérvala completa)

  4. Expulsa la tarjeta con seguridad, colócala en el cartucho y enciende
     la consola. Pulsa un botón si aparece el logotipo inicial.

  5. Para comprobar la versión, abre Ajustes > Sistema y créditos >
     Información y créditos. La primera línea debe indicar
     N64ever-LNR {version} ESTABLE.

Si vienes de una beta, asegúrate de sustituir también el archivo del menú.
Las guías, el conversor y los ejemplos pueden quedarse en el ordenador.


02   DE LA BIENVENIDA A TU PRIMER FAVORITO
--------------------------------------------------------------------------

  1. En la bienvenida, A cambia el idioma y Z abre Archivos. Si ya ves
     Favoritos, pulsa L para llegar a la pestaña Archivos.

  2. Elige la carpeta de tus juegos. A entra en ella y B sube un nivel.
     Selecciona un juego de Nintendo 64 y mantén B para añadirlo.

  3. Pulsa START para volver a la galería. Ahora A abre la ficha y otra
     pulsación de A inicia el juego. START lo inicia directamente.

¿Prefieres ver toda la colección? En Archivos, selecciona una carpeta sin
entrar en ella, pulsa Z y elige una de estas dos opciones.

  Fijar Biblioteca (Nueva Galería)
     Crea una pestaña de carátulas de N64. Incluye las subcarpetas.

  Fijar Carpeta (Nueva Pestaña)
     Abre la carpeta como explorador. Prueba con ROMS si utilizas varios
     sistemas y quieres ver sus archivos.

L y R cambian de pestaña. Z abre las opciones del contexto actual.
En Favoritos con orden manual, B recoge una caja, A o START la coloca y
B cancela. Dentro de una biblioteca, B añade o quita el juego de Favoritos.


03   TRES AJUSTES QUE MERECE LA PENA PROBAR
--------------------------------------------------------------------------

  Imagen
     En Ajustes > Pantalla y tema prueba la salida entrelazada suavizada.
     Si se ve bien, pulsa START antes de cinco segundos. Si pierdes la
     imagen, espera sin pulsar nada. El modo anterior volverá solo.
     En un CRT, ajusta también el tamaño y la posición. Manual, págs. 29-32.

  Lectura
     Prueba Atkinson en Idioma y texto. El estilo de letra es independiente
     del tema. Puedes cambiar los colores sin perder tu fuente elegida.

  Sonido
     Alterna Andén de neón, Órbita 64 y Música de la SD. Copia los archivos
     MP3 o WAV64 directamente a /menu/n64ever/music/. Para convertir música
     en Windows, abre Tools/LNR-Music-Converter/LEEME.txt.


04   QUÉ CONVIENE GUARDAR
--------------------------------------------------------------------------

  /menu/config-lnr.ini             Preferencias de este menú.
  /menu/n64ever/                   Favoritos, bibliotecas e historial.
  /menu/cpak_saves/                Copias del Controller Pak y sus notas.
  /menu/n64ever/collection.lnr     Exportación de la colección, si la haces.

La exportación reúne preferencias, favoritos y bibliotecas. Para conservar
también el historial, los ajustes individuales y las partidas, guarda una
copia de toda la tarjeta. Los juegos pueden tener partidas junto a la ROM
o en una carpeta separada.

Si el menú no aparece, comprueba el nombre del archivo y que esté en la
raíz. Para volver atrás, apaga la consola y repón tu sc64menu.n64 anterior.
Protege las partidas recientes antes de restaurar una copia más antigua.


05   POR QUÉ NACIÓ ESTA EDICIÓN
--------------------------------------------------------------------------

N64FlashcartMenu permitió navegar por archivos en la consola. N64ever dio
el paso a las carátulas y a una colección de favoritos. En LaNaveRETRO
queríamos conservar esa experiencia en la Nintendo 64 de serie, incluidos
los 4 MB del Jumper Pak.

Para hacerlo posible se redujo la memoria de arranque, se limitó la carga
de imágenes a la zona visible y su entorno y se aplazó la lectura de los
textos largos hasta abrir cada ficha. La galería de cinco por tres, los
perfiles de pantalla y los indicadores se diseñaron pensando también en
quien juega en un televisor de tubo.

En las páginas 3 y 4 del manual puedes comparar las tres etapas del menú.
En las páginas 45 y 46 encontrarás las mediciones y las correcciones.


06   DÓNDE ENCONTRAR CADA COSA
--------------------------------------------------------------------------

  GUIA-RAPIDA.pdf                  Instalación ilustrada y primera partida.
  Docs/Manual-N64ever-LNR.pdf      Índice enlazado, controles y soluciones.
  Docs/Galeria.html                {galeria_total} capturas ampliables sin conexión.
  Docs/CHANGELOG.txt               Novedades de cada versión estable.
  Docs/SHA256SUMS.txt              Huellas de los archivos del paquete.
  Tools/LNR-Music-Converter/       Conversor, guía y fuentes para Windows.
  Extras/Ejemplo-EmulationStation/  Prueba de carátulas y gamelist.xml.
  Extras/Fuentes-Japonesas/        Classic con caracteres japoneses.
  Licenses/CREDITOS.txt            Autores, componentes, fuentes y avisos.

Para ver la galería, descomprime el paquete completo y conserva la carpeta
Docs/Screenshots junto al archivo Galeria.html.


07   AUTORÍA Y FUENTES
--------------------------------------------------------------------------

  N64FlashcartMenu V0.3.2   Robin Jones, Mateusz Faderewski y colaboradores.
  N64ever                   Bjerreman y colaboradores.
  N64ever-LNR               PaPer-DJ / LaNaveRETRO.
  Arte de referencia        Colección N64Ever-v2 de jsteez47.
  Tipografías               negset y Braille Institute of America.
  Desarrollo                Comunidad de libdragon y proyectos relacionados.

El software se distribuye bajo GNU AGPL v3, sin garantía. Consulta los
textos originales, las licencias de cada componente y los créditos de
audio, tipografía, datos y documentación en Licenses/. Las imágenes, marcas
y logotipos de terceros pertenecen a sus titulares. Consulta las condiciones
y la procedencia en Licenses/Artwork/Procedencia.txt antes de redistribuir.

Proyecto, descargas y código fuente correspondiente a esta versión
{repo}
{repo}/releases/tag/{version}
{fuente_url}

SHA-256 del menú original, conservado en la edición {revision}
{rom_sha256}

En PowerShell, desde la carpeta descomprimida, puedes comprobarlo con
  Get-FileHash .\sc64menu.n64 -Algorithm SHA256


ENGLISH   |   N64ever-LNR {version} STABLE   |   SUMMERCART64 FULL
==========================================================================

Browse your Nintendo 64 collection by cover, read game details and launch
a game using the controller. This documentation edition keeps the original
stable menu. If you already run that exact build, keep your current install.

  1. Power off. Back up the entire microSD card, including saves and the
     previous menu. Extract the ZIP on your computer.
  2. Copy only sc64menu.n64 to the root of your card. Keep the existing
     menu folder, game paths, settings and saves. Both 4 and 8 MB work.
  3. On a new card you can put your own uncompressed games in ROMS/N64.
     Games, system files and external emulators are supplied by the user.
  4. Eject safely, insert the card and power on. Press A to change language
     on the welcome screen, then Z to browse your files.
  5. Highlight an N64 game and hold B to add it. START returns to the
     gallery. A opens the game card and START launches the game directly.

Press Z on a folder to pin a file browser tab or an N64 cover library.
Use L and R to switch tabs. When trying a new video mode, press START
within five seconds to keep it. Wait without pressing buttons to revert.
To roll back, power off and restore your previous sc64menu.n64.

The collection export includes preferences, favorites and libraries.
Keep a full card backup for game saves, per-game settings and history.
See the illustrated Spanish guides, the local gallery in Docs/Galeria.html
and the English release summary in Docs/CHANGELOG.txt.

Software under GNU AGPL v3, without warranty. See Licenses/CREDITOS.txt,
NOTICE.txt and the component notices in Licenses/. Third-party artwork and
logos remain with their respective owners. The direct full source download
and the menu SHA-256 are listed immediately above this English section.
