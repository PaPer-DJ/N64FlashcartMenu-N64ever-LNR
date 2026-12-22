# Nitidez en juegos de N64

**N64ever-LNR · v2.0.0-beta.2 para SummerCart64 · Prueba pública**

Si quieres probar la diferencia sin cambiar toda la colección, deja el ajuste general en **Original**. En la galería selecciona un juego, pulsa **Z → Opciones del juego → Nitidez del juego** y elige **Mejorada**. Arranca el juego de nuevo después de cambiar el ajuste. Compara los contornos de las letras, los bordes diagonales y el ruido en los degradados de una misma escena.

| Modo | Qué hace al arrancar una edición con perfil |
|---|---|
| **General** | Hereda el valor de Ajustes. Solo aparece al configurar un juego. |
| **Original** | Conserva los filtros que solicita el juego. También permite excluirlo de un ajuste general. |
| **Mejorada** | Reduce el suavizado de contornos que aplica la interfaz de vídeo de la consola. Conserva el filtro de tramado. |
| **Máxima** | Añade la desactivación del filtro de tramado. Puede hacer más visibles los escalones o el granulado. |

El valor inicial en **Ajustes → Pantalla y tema → Nitidez en juegos** es **Original**. Usa izquierda, derecha o A. Desde **Archivos**, selecciona una ROM de N64, pulsa **Z → Ajustes del juego → Nitidez** y pulsa A para recorrer los valores. Para deshacer una excepción, elige **General**. Si quieres desactivar todo, deja el valor general en Original y devuelve las excepciones a General.

La opción **480i Suavizado** controla la presentación del propio menú. Puedes mantenerla activa durante la prueba. El ajuste de nitidez funciona al arrancar un juego de N64. Mantiene su resolución, la frecuencia y el tipo de señal. Puede seguir habiendo interpolación horizontal y filtrado de texturas. Los emuladores usan su propia salida.

## Cuándo se aplica

| Indicador | Motivo y efecto |
|---|---|
| **Requiere 8 MB** | En una consola con Jumper Pak se omite la lista automática. El motor Datel de esta versión instala su código en la memoria ampliada. Se respeta la selección guardada para volver a usarla con 8 MB. |
| **Sin perfil** | Falta una coincidencia exacta o hay una configuración incompatible. El juego conserva su tratamiento habitual. |
| **Trucos activos** | Tienen prioridad los trucos o los parches manuales. Para comparar, desactívalos en esa ROM. La nitidez funciona sin activar Trucos Datel. |

Los 112 perfiles corresponden a **60 códigos de título** y cubren 50 ediciones de EE. UU., 37 europeas y 25 japonesas. La consola puede ser japonesa y la ROM estadounidense. Lo que cuenta es la edición del cartucho registrada en la cabecera. La lista indica los perfiles incluidos. Queda por comprobar su resultado visual y su estabilidad en hardware real.

Se comparan el identificador de cuatro caracteres, la revisión y los campos CRC1 y CRC2 de la cabecera. Es una búsqueda local, sin leer la ROM entera. Una traducción o modificación que conserve los datos del original puede parecer idéntica. Usa **Original** con hacks, traducciones o ediciones dudosas. También se excluyen las conversiones de disco identificadas, los juegos marcados con Expansion Pak obligatorio o problemático y las anulaciones de CIC o región de TV en el arranque.

## Qué se guarda y qué se modifica

- La preferencia general se guarda en `/menu/config-lnr.ini`, sección `[menu]`, clave `game_sharpness`. Los valores 0, 1 y 2 corresponden a Original, Mejorada y Máxima.
- Cada excepción se guarda en `/menu/n64ever/gameconfigs/<nombre>.ini`, sección `[lnr_video]`. La clave contiene el identificador, la revisión y ambos CRC. Así se distinguen ediciones que comparten nombre. Volver a General elimina la clave de esa edición.
- Al iniciar la ROM se prepara una lista Datel temporal. Cada perfil identifica dos descriptores de vídeo separados por 48 bytes. Se condiciona cada escritura de un byte al valor esperado `0x30` en el campo del suavizado. Mejorada lo cambia a `0x32`. Máxima pone antes a cero el byte del filtro de tramado. Se conserva el byte inferior. El juego puede cambiar el modo de vídeo o emplear otras tablas durante la partida.
- El menú no escribe esos cambios en la ROM, las partidas o los ficheros de trucos. Los guardados normales del juego siguen funcionando por su vía habitual.

## Procedencia de los perfiles

Direcciones y parámetros de vídeo adaptados de [N64: Removing Blur, revisión 97433](https://consolemods.org/wiki/index.php?title=N64:Removing_Blur&oldid=97433), colaboradores de ConsoleMods Wiki y autores de los hallazgos de ASSEMblergames citados allí. [Creative Commons Reconocimiento 4.0](https://creativecommons.org/licenses/by/4.0/), salvo indicación distinta en origen. LNR seleccionó pares de descriptores, los asoció a ediciones concretas, separó los dos efectos y añadió escrituras condicionales. Se descartaron asociaciones ambiguas y casos que requieren códigos maestros u otros ajustes.

Los identificadores y las revisiones se contrastaron con [Mupen64Plus](https://github.com/mupen64plus/mupen64plus-core/blob/eb403312affbf1e17ad3338367e9a998b2dc90a0/data/mupen64plus.ini), [No-Intro en libretro-database](https://github.com/libretro/libretro-database/blob/2e90a30e1d9c97d254d4a8cf1a73c0c92a33c6d8/metadat/no-intro/Nintendo%20-%20Nintendo%2064.dat) y [Project64](https://github.com/project64/project64/blob/965385ea28bbad53f03b4eaae1321adc82f8eae9/Config/Project64.rdb). El catálogo se genera con `tools/make_sharp_profiles.py` a partir de `docs/nitidez-200.tsv`.
