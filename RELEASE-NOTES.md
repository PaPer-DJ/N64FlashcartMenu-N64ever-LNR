# N64ever-LNR v0.1.1-beta.3-r7 FULL para SummerCart64

**Versión del 17 de diciembre de 2026 probada en una Nintendo 64 con SummerCart64 y Jumper Pak. Al bajar despacio se ven todas las carátulas. Al recorrer varias filas deprisa aparecen en orden variable y se completan rápidamente.**

## Cómo instalarla

Con la consola apagada, guarda una copia del menú anterior. Extrae el ZIP y sustituye únicamente `sc64menu.n64` en la raíz de la microSD. Conserva los ajustes, las partidas y los favoritos. Para volver a la r6, restaura tu copia.

## Qué ha cambiado

- **Jumper Pak, 4 MB.** La cuadrícula se calcula igual que con el Expansion Pak. La falta de RAM ya no suprime filas. Se reutilizan los píxeles de las casillas que salen de la zona de precarga. Si un juego sigue sin espacio, conserva el cartucho gris y su nombre. La selección puede usar la imagen original desde su memoria de trabajo.
- **Expansion Pak, 8 MB.** La caché conserva hasta 48 carátulas. Al llenarse, las más lejanas dejan espacio para las siguientes. El orden de prioridad tiene en cuenta el sentido de desplazamiento y el salto entre el principio y el final.
- **Ambos modos.** Primero se atiende la selección, después la zona visible y finalmente una fila adicional por cada lado. Tiene preferencia la dirección de la marcha. Si cambias de página rápidamente se aplaza la precarga. Al abrir el menú Z se pausa. Las imágenes PNG personalizadas y las búsquedas alternativas en la microSD se resuelven cuando la casilla entra en pantalla.
- **Memoria.** Los textos largos de las fichas se leen de la ROM al abrirlas. El explorador y la galería comparten una zona temporal y los registros de favoritos ocupan menos RAM. No se ha modificado el formato de los archivos de usuario.
- **Imágenes y temporizador.** La ROM conserva los 3.177 archivos internos de la r6, incluidos los 3.160 recursos gráficos de juegos y la foto del cartucho, idénticos byte a byte. Se ha añadido un archivo con las 445 descripciones. Se mantiene la lógica del salvapantallas.

## Prueba recomendada en consola

1. Arranca en frío con el Jumper Pak. Usa la misma vista y la misma lista de la r6. Baja despacio unas 15 filas, detente en cada una y vuelve hasta arriba. Comprueba que se mantiene la distribución en secciones con carátulas del mismo formato.
2. Mantén pulsada la cruceta, invierte el sentido y salta de página con C. Comprueba que el mando responde y que se completan primero las carátulas visibles al parar.
3. Pulsa Z durante la carga. Entra y sal del explorador. Abre varias fichas con A y comprueba la imagen, el título y el texto.
4. Si el temporizador está en un minuto, deja el mando quieto 60 segundos. Vuelve y revisa la selección.
5. Con el Expansion Pak, recorre más de 48 juegos distintos y continúa varias filas. Al invertir la marcha, revisa si la fila recién vista aparece de inmediato.

## Límites y verificación

El número de filas sigue dependiendo del tamaño de casilla, los títulos y la orientación de las portadas japonesas. Las dos filas adicionales se intentan mantener cuando hay memoria disponible. Si queda poca, tiene prioridad la fila en el sentido de avance. Una cuadrícula de 5 × 3 necesita 25 posiciones para guardar también las dos filas adyacentes.

Se verificaron el ejecutable para N64, las imágenes, los textos y los controles del salvapantallas. En las pruebas de ordenador se simuló la memoria, la entrada y salida de datos y el procesador gráfico. Se hicieron 140 desplazamientos por modo con tiempo para completar la precarga, 132 combinaciones de memoria y distribución, y pruebas de cambio de dirección, salto circular y pausa en ventanas. Estas pruebas cuentan operaciones y disponibilidad de imágenes. Quedan por medir los FPS y el tiempo de respuesta en una consola real.

## English

The same FULL build supports either RAM configuration. Back up the existing menu, then copy only `sc64menu.n64` to the root of the microSD while the console is off. Gallery rows now depend on layout alone. Both configurations prepare one extra row in either direction when memory permits, with priority given to the direction of travel. The 8 MiB cache rotates after 48 entries. Original artwork and idle controls are unchanged. On a real Nintendo 64 with Jumper Pak, covers stayed visible at a slow scrolling pace. During fast scrolling they filled in quickly in varying order.
