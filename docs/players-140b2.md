# Número máximo de jugadores locales en la ficha

## Fuentes de la beta.2

El catálogo contiene datos de compatibilidad para la versión FULL de SummerCart64. Esta entrega incluye 779 combinaciones únicas de código de cartucho y pareja CRC1/CRC2 de la cabecera. Cubren 702 códigos con región y 338 de los 445 identificadores base de la colección. Varias revisiones pueden compartir la misma cabecera.

La cifra indica el máximo local declarado para algún modo del juego. Puede depender del modo, la memoria instalada o el progreso de la partida. El icono de la ficha es independiente de los mandos conectados.

| Archivo de origen | Uso |
| --- | --- |
| [Mupen64Plus · mupen64plus.ini](https://github.com/mupen64plus/mupen64plus-core/blob/eb403312affbf1e17ad3338367e9a998b2dc90a0/data/mupen64plus.ini) | Límite de jugadores y pareja de palabras de cabecera. Se respeta la referencia explícita del catálogo si la entrada hereda el número de jugadores. |
| [Libretro · maxusers](https://github.com/libretro/libretro-database/blob/2e90a30e1d9c97d254d4a8cf1a73c0c92a33c6d8/metadat/maxusers/Nintendo%20-%20Nintendo%2064.dat) | Segunda comprobación del máximo de jugadores. |
| [Libretro · No-Intro](https://github.com/libretro/libretro-database/blob/2e90a30e1d9c97d254d4a8cf1a73c0c92a33c6d8/metadat/no-intro/Nintendo%20-%20Nintendo%2064.dat) | Vinculación de referencias de la misma edición y código de cartucho. Se cruzan los identificadores publicados de los archivos correspondientes a cada orden de bytes. |

Para [Wave Race 64](https://www.nintendo.com/es-es/Juegos/Nintendo-64/Wave-Race-64-269789.html) y [Pokémon Puzzle League](https://www.nintendo.com/es-es/Juegos/Nintendo-64/Pokemon-Puzzle-League-269657.html) se ha aceptado el máximo de dos respaldado por Nintendo y por Mupen64Plus. El resto de desacuerdos se omite. Se dejan pendientes NCF por el dato contradictorio de [Clay Fighter 63 1/3](https://www.mobygames.com/game/8509/clay-fighter-63-13/), NMS por las modalidades de juego y NPT por la identificación del título. Las ediciones especiales, prototipos y otros casos sin identificación fiable quedan fuera.

El resultado de la importación son datos puntuales de compatibilidad. La compilación normal no descarga archivos, no contiene juegos y no necesita acceder a los catálogos externos. Para repetir la importación opcional, guarda los tres originales enlazados en el orden de la tabla y conserva sus bytes originales.

```sh
python3 tools/curate_players.py mupen64plus.ini maxusers.dat no-intro.dat
git diff -- tools/player_limits.inc
```

El importador comprueba las tres huellas de entrada. En esta revisión, 772 ediciones coinciden entre los dos catálogos y otras 10 se han contrastado con Nintendo. Tras unificar las revisiones que comparten clave quedan 779 combinaciones. Se descartan 98 discrepancias, 23 entradas sin confirmar y 4 casos retenidos para revisión.

## Coste en consola

La herramienta de PC incorpora al final de cada bloque de texto de la ficha los datos de las variantes verificadas de ese juego. El formato GD03 mantiene las dos longitudes y las seis cadenas originales por idioma. Cada variante añade 10 bytes a cada idioma, distribuidos entre región, máximo y dos palabras de 32 bits de la cabecera. Los dos bloques lingüísticos permiten seguir leyendo únicamente el idioma seleccionado.

El menú aprovecha la cabecera que ya había leído la ficha. Compara los datos al resolver el registro y conserva el resultado para el dibujo. El límite se borra al cambiar de ficha. La selección de la región gráfica no interviene. El nombre del archivo tampoco determina el número de jugadores.

- El índice de la galería conserva su estructura. La tabla completa de jugadores queda fuera de la RAM de la consola.
- La ficha mantiene una apertura y dos lecturas del catálogo integrado. Se leen de 0 a 90 bytes más en el bloque seleccionado. No se vuelve a abrir el juego en la microSD.
- El mayor registro ocupa 389 bytes en el búfer existente de 1.024. La ficha compara un máximo de nueve variantes al cargar los datos.
- Se omite la indicación cuando falta una coincidencia. Un hack que conserve tanto el identificador como las dos palabras del original puede heredar su cifra.

## Verificación

Las pruebas de PC recorren cada clave en los dos idiomas, alteran la región y el código de comprobación, y comprueban que se conserve el texto. También verifican el número de aperturas y lecturas, la recuperación ante datos ausentes y la prioridad de las descripciones personalizadas. La comprobación de la ROM separa cada bloque GD03, recupera los textos anteriores y los compara byte a byte con la beta.1 cuando se proporciona el menú de referencia.
