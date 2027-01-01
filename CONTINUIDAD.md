# N64ever-LNR · Continuidad de desarrollo

**Nintendo 64 · SummerCart64 · Referencias públicas comprobadas el 1 de enero de 2027**

El objetivo es elegir un juego, reconocerlo por su carátula y volver a la partida desde la propia Nintendo 64. La memoria disponible cambia con el Pak. La velocidad de la tarjeta y el trabajo que se hace mientras suena la música también influyen en la sensación de fluidez. Al investigar una regresión conviene identificar primero qué menú se está ejecutando.

## Qué versión abrir

| Si quieres… | Punto de partida | Qué se debe conservar |
| --- | --- | --- |
| Reproducir la última estable de la serie 1.x | [v1.5.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.2) · [código 2d464091](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/2d464091b77fccd61bb0fdb3f13585f6f16c3ac0) | El FULL con documentación R1 conserva el mismo `sc64menu.n64` que la estable inicial. [Historial de estables](docs/estable/CHANGELOG.md). |
| Investigar la serie pública 2.0 | [v2.0.0-beta.26](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v2.0.0-beta.26) · [código a42a3c02](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7) | La beta reúne el trabajo posterior a la beta.14. Consulta sus [instrucciones de compilación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/COMPILAR-BETA26.txt) y [pruebas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/docs/v2.0.0-beta.26/PRUEBAS.txt). |
| Entender el historial anterior | [BUILD-VERSIONS.md](BUILD-VERSIONS.md) y [guía de la 1.5.2](GUIA-1.5.2.md) | FULL y LITE distinguen variantes de compilación. Las revisiones de documentación pueden conservar el mismo ejecutable. |

En este corte, `main` conserva la base de la serie 1.x. El código de la beta.26 se publicó desde `beta/v2.0.0-beta.26`. Para investigar una función de 2.0 usa los enlaces fijados a su commit. Al retomar, contrasta esta página con las [publicaciones](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases), la versión que muestra la consola y la huella de su archivo.

```sh
git status --short --branch
git log -1 --oneline
git submodule status --recursive
git tag --list 'v*' --sort=-version:refname
```

**Precaución con la rama de pruebas.** En la beta.26 el [flujo de publicación](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/.github/workflows/release-n64ever-200b26.yml) responde a cualquier envío a su rama, incluso cambios de texto. En `main`, [la publicación estable](.github/workflows/release-n64ever-stable.yml) y [la de beta](.github/workflows/release-n64ever-beta.yml) filtran por las rutas de sus propios flujos. Vuelve a revisar los disparadores antes de cada subida.

## Qué decisiones explican el menú

### Galerías de N64, carpetas y preferencias

- **Bibliotecas y pestañas.** Las bibliotecas de N64 usan la galería de juegos. Una carpeta fijada permite entrar directamente en un directorio con la vista de Archivos. En 1.5.2 se pueden fijar hasta ocho carpetas. La ayuda «+ Biblioteca» acompaña el primer arranque hasta que exista una biblioteca. Al editar pestañas conserva la selección del usuario.
- **Favoritos.** Una reordenación tiene que poder cancelarse sin perder la posición anterior. En el modo manual, B recoge y cancela, mientras que A o START confirma. Prueba también el retorno tras reiniciar. En una actualización conserva `/menu/config-lnr.ini`, las listas y las partidas del usuario.
- **Legibilidad.** Contrasta Classic y Atkinson en las fichas y en la barra superior. Revisa 480i, 480i suavizado y la prueba de 240p en la salida de vídeo adecuada. Prueba la confirmación con START en cinco segundos, la cancelación con B y la recuperación automática si se pierde la señal. Registra región, pantalla, conexión, perfiles y márgenes. Reloj y FPS comparten espacio. La cantidad de jugadores locales de un título y los mandos conectados son datos distintos.
- **Tiempo al desplazarse.** En la serie 2.0 se aplaza la apertura de pestañas durante medio segundo cuando se recorren con L y R. A permite entrar antes y B cancela. Es una forma de evitar la carga de las pestañas intermedias. Prueba también el retorno a la de origen, los paneles y el teclado.

### Partidas, estados y menú en el juego

Las [betas iniciales](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v2.0.0-beta.2) introdujeron perfiles de nitidez y cambios de arranque, mandos y audio. La [beta.7](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v2.0.0-beta.7) y la [beta.14](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v2.0.0-beta.14) ampliaron los estados, el menú dentro del juego (IGR), la reanudación, los controles y la gestión por título. Que una edición figure en la [lista de nitidez](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/docs/v2.0.0-beta.26/pack/Docs/Compatibilidad.md) solo indica que tiene un perfil. Hay que probar la compatibilidad con el IGR y los estados de forma independiente.

En la beta.26, el IGR y los estados requieren SummerCart64, Expansion Pak de 8 MB, activación por juego y una ROM compatible. Con 4 MB se pueden consultar los ajustes. Para aislar un fallo empieza con la misma edición del juego, dos ranuras y sin parches adicionales, trucos, nitidez ni modo flash. Cada ranura reserva unos 8,02 MiB de almacenamiento. Comprueba antes el espacio en la tarjeta.

| Dato de la beta.26 | Ubicación y precaución |
| --- | --- |
| Partida normal | El archivo `.sav` junto a la ROM o en el directorio de guardados correspondiente merece una copia aparte. |
| Estado instantáneo | Conserva la subcarpeta completa del juego en `/lnr-savestates`. Reproduce con la misma edición, versión y ajustes. |
| Controller Pak | La memoria virtual está en `/lnr-paks`. Las copias del Pak físico se guardan en `/menu/cpak_saves`. |
| Captura | Los PNG exportados quedan en `/lnr-screenshots`. Espera a que termine la exportación antes de apagar. |

Respeta las rutas antiguas durante la migración por juego. Si aparecen dos conjuntos de ranuras o una carpeta temporal, guarda cada conjunto por separado. Revisa la [guía de estados y Paks](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/docs/v2.0.0-beta.26/pack/Docs/Estados.md) antes de cambiar la gestión de partidas. Prueba el guardado, la carga, la cancelación del borrado y el regreso al menú sobre una copia de trabajo.

### Por qué las carátulas y los títulos tienen cachés diferentes

Las imágenes consumen memoria y necesitan lectura y decodificación. La sinopsis está en el XML de la colección. Para encontrarla de nuevo basta con recordar dónde empieza la ficha. La [evolución hasta la beta.26](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/docs/v2.0.0-beta.26/pack/Docs/CHANGELOG.txt) permite seguir las decisiones de una versión a otra.

1. **Elegir el juego correcto.** En Archivos, las rutas de EmulationStation y Skraper conviven con las miniaturas de Libretro. Se da prioridad al archivo nativo. Una referencia a `Juego.zip` puede asociarse a `Juego.nes` si la coincidencia es inequívoca. Prueba dos extensiones con el mismo nombre y un nombre con acentos antes de cambiar el lector.
2. **Evitar releer el catálogo.** La beta.25 conservaba posiciones recientes en RAM. La beta.26 busca primero en memoria, luego en `/menu/cache/gamelists/XXXXXXXX.lni` y finalmente recorre el XML cuando es necesario. Un índice ocupa 24 bytes más 4 por ROM. Para 500 ROM son 2.024 bytes antes del redondeo del sistema de archivos. La ficha se sigue leyendo del XML original.
3. **Descartar datos antiguos.** Se contrastan la carpeta, la lista ordenada de archivos y los datos del XML, junto con la longitud, versión e integridad del índice. Una posición que apunta a otro juego exige volver a comprobar el catálogo. Una sustitución que conserve fecha, tamaño y rutas puede pasar inadvertida. Prueba con índices antiguos, truncados, con espacio agotado y en modo de solo lectura. El XML debe quedar intacto.
4. **No cancelar una lectura útil.** Antes, al alcanzar una portada que ya se estaba leyendo, se podía cancelar esa lectura y volver a esperar. Ahora se le da prioridad. Una imagen en memoria se muestra de inmediato. La precarga puede reanudarse a los 65 ms con una imagen visible. Una solicitud nueva en frío espera 500 ms. Al cambiar de dirección o abrir y cerrar una ficha, comprueba los aciertos y el sonido al mismo tiempo.

| Memoria total en beta.26 | Índices recientes en RAM | Presupuesto conjunto | Portadas CI8 en Archivos |
| --- | ---: | ---: | ---: |
| 4 MB · Jumper Pak | Hasta 6 | 32 KiB | Hasta 4 |
| 8 MB · Expansion Pak | Hasta 12 | 64 KiB | Hasta 16 |

Son máximos que dependen de la memoria libre, la colección y el formato de imagen. Dos carpetas cuentan como dos colecciones aunque pertenezcan al mismo sistema. Al medir distingue la caché en RAM, el índice persistente y el número de lecturas reales de la tarjeta.

## Dónde investigar

| Si falla… | Código y pruebas de referencia |
| --- | --- |
| Galería, favoritos, carátulas internas o acceso a carpetas en la serie 1.x | [Galería](src/menu/views/games_grid.c), [favoritos](src/menu/views/history_favorites.c), [carátulas](src/menu/ui_components/boxart.c), [explorador](src/menu/views/browser.c) y [prueba de pestañas](tests/run_folder_tabs.sh). |
| Imagen de una ROM externa o navegación en la beta.26 | [Fuentes de imagen](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/menu/es_sources.h), [precarga](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/menu/es_window.h), [lector](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/menu/es_media.c) y [prueba de imágenes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/tests/run_native_art21.sh). |
| Sinopsis vacía, título equivocado o segundo arranque lento | [Lectura de XML](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/menu/es_xml.h), [catálogo e índice](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/menu/es_media.c) y [prueba de catálogo](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/tests/run_catalog24.sh). |
| Estados, migración o regreso al menú | [Gestor](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/menu/views/inspect_states.inc), [migración](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/menu/views/lnr_migrate.inc), [panel IGR](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/src/boot/hook/igr_panel.inc) y [pruebas del IGR](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/tests/run_igr.sh). |
| Cambios inesperados en un paquete de usuario | [Distribución estable](.github/scripts/stable_distribution.py) y [empaquetador de la beta.26](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/.github/scripts/package-200b26.py). |

## Reproducción y control de regresiones

Para una reproducción exacta, usa el adjunto `-source.tar.gz` de la publicación que te interese. Incluye dependencias y recursos que faltan en las descargas automáticas del código. En Linux x86-64 comprueba el SHA-256 del SDK de libdragon indicado por cada versión. Sigue sus instrucciones de entorno y usa las rutas de compilación reproducibles con directorios de salida libres.

| Referencia | Desde la raíz de sus fuentes completas | SHA-256 esperado de `sc64menu.n64` |
| --- | --- | --- |
| [Estable 1.5.2](ARTWORK.md#reproduce-v152) | `bash tests/reproduce_152.sh ../sdk.deb` | `0d3d0f0050eb2d407f730069757659591441d8c2dc022a2589ecb08955d2a374` |
| [Beta.26](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/COMPILAR-BETA26.txt) | `bash tests/reproduce_200b26.sh ../sdk.deb` | `57984099ec8c76d391ef029f15696d330b1bf54df08d1b8818fdcd25161657c4` |

La beta.26 produjo una ROM de 46.497.792 bytes. En la compilación de referencia, código, datos y BSS sumaron 1.248.832 bytes. Quedaban 1.168 bytes hasta el umbral de control interno de 1.250.000. Esa diferencia vigila el tamaño estático. Para evaluar si queda memoria para una nueva caché hay que medir también las reservas en ejecución, especialmente en la consola de 4 MB.

### Qué se comprobó y qué repetir

El [informe de la beta.26](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/a42a3c023ea0b7e1b4a7db8af6be498ba7b547c7/docs/v2.0.0-beta.26/PRUEBAS.txt) recoge pruebas de volúmenes en memoria FAT32 y exFAT, colecciones de 500 ROM, índices dañados y navegación de imágenes. El simulador mostró las 16 portadas CI8 en el primer fotograma de cada paso del ensayo y recuperó 11 de 11 en la vuelta preparada. La prueba en consola se describió como fluida. Esos recuentos se midieron en PC y no fijan un tiempo de lectura para una tarjeta física.

1. Anota la versión exacta, la memoria, el formato de la tarjeta y la salida de vídeo. Conserva una copia del menú y del progreso. Cambia de Pak con la consola apagada.
2. En **Archivos**, carga una carpeta con imágenes y música. Compara la primera imagen en frío con 16 pasos breves y el regreso en dirección contraria. Mantén pulsada la cruceta y repite. Entra en una ficha con A, vuelve con B y pasa por una carpeta sin abrirla. Anota cortes de sonido y lecturas repetidas.
3. Abre una ficha de NES, otra de SNES y vuelve a NES. Tras finalizar la actividad de la tarjeta, apaga, enciende y mide una segunda ficha de la misma colección. Repite con ambos Paks. Compara por separado el primer recorrido del XML y una consulta con índice válido.
4. Si el cambio afecta a partidas, verifica una copia de prueba antes y después de migrar, cancelar, reanudar y volver al menú. En 4 MB comprueba las restricciones que verá el usuario. En 8 MB registra juego, edición, ranuras y ajustes.
5. Antes de distribuir, revisa el contenido extraído del FULL y las herramientas. Conserva manuales, avisos y licencias. Mantén `AGENTS.md`, `CONTINUIDAD.md` y los informes internos fuera de los paquetes para el usuario.

**Siguiente comprobación útil.** Medir la primera ficha y el segundo arranque en la misma microSD con ambos Paks. Si la segunda visita sigue siendo lenta, comprobar primero si se reutilizó el índice y separar ese tiempo de la decodificación de imagen. Al cerrar el hito, enlaza el cambio probado y registra la decisión, las alternativas descartadas, el resultado y las combinaciones aún pendientes.
