# N64ever-LNR v2.0.0-beta.14 · SummerCart64

**[Descargar FULL para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.14/N64ever-LNR-v2.0.0-beta.14-FULL-SC64.zip)** · [Guía de uso](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.14/LEEME.txt) · [Pruebas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.14/PRUEBAS.txt) · [Versión estable 1.5.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.2)

Esta beta pública incorpora los cambios posteriores a la beta.7. Puedes usar la cruceta para dirigir el juego, reanudar una partida desde la ficha y organizar los estados por juego. Las funciones en partida requieren **SummerCart64, Expansion Pak de 8 MB y un juego compatible**. Con 4 MB los ajustes avanzados se pueden consultar.

> [!IMPORTANT]
> Con la consola apagada, **haz una copia de la microSD en el PC**. Sustituye únicamente `sc64menu.n64` en la raíz y deja las carpetas donde están. El menú traslada los estados y los Paks al usar cada juego. Para volver a una beta anterior, conserva aparte el progreso nuevo y recupera las carpetas antiguas junto con el menú de tu copia.

## Prueba la cruceta digital

Selecciona la ROM y abre **Z → Juego → Savestates y menú IGR → Guardado instantáneo**. Inicia el juego, abre el IGR en el mando 1, cambia de pestaña con **L o R** y elige **Opciones → Activar Cruceta Digital**. Pulsa A para alternar ON y OFF. B te devuelve a la partida.

![Cruceta digital activada en el IGR](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v2.0.0-beta.14/docs/v2.0.0-beta.14/27-IGR-Cruceta-Digital.png)

Con ON la cruceta simula el stick en ocho direcciones. Al soltarla recuperas el movimiento real del stick. El ajuste comienza en OFF al lanzar la ROM. Se ha comprobado el cambio durante la partida en Mario Kart 64 en consola real. Los juegos que leen el mando de otra forma pueden comportarse de manera distinta.

| Durante la partida | Atajos clásicos | Atajos alternativos |
| --- | --- | --- |
| Abrir el IGR | R + Z + START | L + Z + START |
| Guardar | L + R + cruceta ↑ | L + R + C ↓ |
| Cargar | L + R + cruceta ↓ | L + R + C ↑ |
| Preguntar si quieres salir sin guardar | Z + START + C ↓ | Z + START + C ↓ |

Suelta los botones antes de confirmar la salida. **A o START** vuelve al menú y **B** abre el IGR para guardar primero. Si necesitas la cruceta mientras mantienes L y R, utiliza los atajos alternativos.

## Encuentra y reanuda una partida

- El **disquete celeste** identifica estados válidos. En Favoritos queda al lado de la estrella. El índice se mantiene en RAM mientras navegas.
- Abre la ficha con **A** y pulsa **C arriba** cuando aparezca **Saves**. Comprueba la captura y la fecha, elige una ranura y pulsa **A o START** para reanudar desde el cartucho.
- En **Estados**, Z guarda, A carga y C derecha carga la escena para explorarla con la cámara libre. Se pide confirmación para sobrescribir o borrar.
- **Opciones** empieza en **Volver al menú (EXIT)**. Le siguen Guardar y salir, Borrar estado y la cruceta digital. Velocidad y Sonido solo aparecen con la cámara lenta disponible y activa. El Pak virtual se ofrece cuando está habilitado.

![Ranuras, fechas y captura en el selector de Saves](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v2.0.0-beta.14/docs/v2.0.0-beta.14/16-Cargar-estado.png)

Las imágenes se generaron en PC con el código de dibujo del menú y una escena de prueba.

## Espacio en la microSD y compatibilidad

- Por defecto se preparan **dos ranuras de unos 8 MB cada una**. Las filas grises no reservan espacio. Al ocupar la última disponible, el siguiente inicio intenta habilitar otras dos si hay espacio. El selector permite solicitar la ampliación.
- Las carpetas `lnr-savestates`, `lnr-paks` y `lnr-screenshots` agrupan los datos por título e identificador de ROM. Las partidas normales de `saves` se conservan aparte. Si aparecen dos conjuntos para la misma ROM, haz una copia de ambos antes de resolver el conflicto.
- La memoria virtual de 32 KB por juego requiere un mando conectado al puerto elegido y un título que lo admita. Puede ocultar la vibración de ese mando. Evita cambiar de puerto durante una escritura.
- **Capturas PNG** puede reservar hasta **64 MB** en un único `pending.bin` compartido. Vuelve al menú para exportar las imágenes. Las miniaturas de estados funcionan con Capturas PNG desactivado.
- El modo para ROM de 64 MB escribe en la memoria flash del cartucho. Consulta la guía antes de activarlo. Ese modo no admite Pak virtual.

## Otros cambios

La ficha combina región y vídeo, destaca la disponibilidad de De-Blur y permite ajustarlo en las ediciones compatibles. Se han reorganizado los ajustes, los accesos del menú Z y el inicio directo. Se mantienen los saltos A/Z, la carga diferida de portadas, la fluidez recuperada del salvapantallas y la corrección de la cola prioritaria del RSP.

**[Fuentes completas y dependencias](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.14/N64ever-LNR-v2.0.0-beta.14-source.tar.gz)** · [Huellas SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.14/SHA256SUMS.txt)

La ROM probada ocupa 46.481.408 bytes. Su SHA-256 es `60da122ceb8ce777c3fca4c2d92c61f0b104862566941d01a698ed018d659c48`.

Gracias a los autores de N64FlashcartMenu, N64ever, libdragon, SC64SS y a quienes prueban el menú en hardware real. Consulta los créditos y las licencias incluidos en la descarga.
