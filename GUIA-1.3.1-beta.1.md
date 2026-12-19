# N64ever-LNR · Prueba de la v1.3.1-beta.1

**LaNaveRETRO · PaPer-DJ · SummerCart64 FULL · 19 de diciembre de 2026**

[Descargar la beta pública](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.1/N64ever-LNR-v1.3.1-beta.1-FULL-SC64.zip) · [Volver a la v1.3.0 estable](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0) · [English](#english)

Un solo menú para Jumper Pak y Expansion Pak. La v1.3.0 sigue siendo la descarga estable. Esta beta está pendiente de validación en consola con ambos Paks.

## Preparar la tarjeta

1. Apaga la consola. Guarda en el PC el `sc64menu.n64` anterior, la carpeta `menu` completa y las partidas que tengas en otras rutas.
2. Descomprime el ZIP en el PC. Copia **solo** `sc64menu.n64` a la raíz de la microSD. Si encuentras el conversor dentro del ZIP, déjalo en el PC.
3. Enciende la consola y comprueba la versión `v1.3.1-beta.1-FULL` en Información y créditos. Si pruebas los dos Paks, apaga la consola antes de cambiarlos.
4. Para volver a la estable, apaga la N64 y recupera su `sc64menu.n64`. La estable leerá su `config.ini`. Las listas compartidas conservarán los cambios hechos con la beta. Restaura una copia anterior de esas listas solo si quieres deshacerlos.

## Tu configuración, a salvo de otros menús

| Archivo | Qué hace esta beta |
| --- | --- |
| `/menu/config.ini` | Lee los ajustes compatibles una vez, si existe. Deja el archivo intacto. |
| `/menu/config-lnr.ini` | Guarda los ajustes de LNR, incluidos los márgenes, el desplazamiento y la visibilidad de los tamaños. |
| `/menu/config-lnr.tmp` | Escribe una versión provisional y comprueba que se puede volver a leer antes de sustituir la anterior. |
| `/menu/config-lnr.bak` | Conserva la versión anterior tras un cambio. Si falta el INI de LNR o está incompleto, intenta recuperar esta copia. |
| `/menu/n64ever/favorites.ini`, `history.ini` y `libraries.ini` | Mantienen sus nombres y rutas. Los menús que usan los mismos archivos comparten los cambios. |

Al estrenar la beta verás los tamaños aunque el menú anterior los ocultase. Una vez que elijas ocultarlos, LNR respetará tu preferencia. Si nunca hubo un `config.ini`, se parte de los valores iniciales. **Restablecer ajustes** escribe los valores de fábrica de LNR y requiere reiniciar. No vuelve a importar los ajustes del otro menú. La migración solo puede copiar lo que aún figure en el archivo antiguo.

Si aparece un error de guardado, apaga la consola y guarda una copia de la carpeta `menu` antes de revisar la tarjeta, el espacio libre y los archivos de LNR. Si el principal y la copia son ilegibles, el menú evita sobrescribirlos automáticamente. El ZIP de distribución no incluye archivos de ajustes ni listas de usuario.

## Desfijar una biblioteca desde su pestaña

Entra en la biblioteca con **L/R** y pulsa **Z** sobre cualquier juego. Con **↑** desde la primera fila saltas a la última, **Desfijar biblioteca**. Comprueba el nombre, pulsa **A** y verás **Cancelar** seleccionado. Baja a **Desfijar** y pulsa **A**. Vuelves a Favoritos y se conserva todo el contenido de la carpeta. **B** sigue añadiendo o quitando la estrella de un juego.

| Menú de la biblioteca | Confirmación |
| --- | --- |
| ![Desfijar desde un juego](screenshots/v1.3.1-beta.1/desfijar.png) | ![Cancelar seleccionado al entrar](screenshots/v1.3.1-beta.1/confirmar.png) |

Si la pestaña está vacía, **Z** permite abrir la carpeta en Archivos, volver a buscar juegos o desfijarla. Si se ha movido o eliminado la carpeta, la opción de abrirla queda desactivada. Para volver a fijar una carpeta, selecciónala en Archivos y pulsa **Z → Fijar como biblioteca**. También se conserva el acceso de la v1.3.0 para desfijar desde Archivos.

## Archivos

En un fichero normal, por ejemplo un TXT, **Z** abre las acciones directamente. **B** vuelve a la lista. Tras copiar o mover, la opción de pegar aparece cuando corresponde. Eliminar sigue pidiendo confirmación. Los juegos y carpetas conservan sus menús propios. Dentro de un archivo comprimido se ofrecen las operaciones compatibles.

| Biblioteca sin juegos | Z sobre un fichero |
| --- | --- |
| ![Biblioteca vacía](screenshots/v1.3.1-beta.1/vacia.png) | ![Operaciones sobre un fichero de texto](screenshots/v1.3.1-beta.1/archivo.png) |

**Ajustes → Archivos y partidas → Mostrar tamaños** cambia la columna. También puedes hacerlo en **Carpeta e inicio**. Se aprovecha el tamaño de cada archivo que ya proporciona el directorio. Las carpetas quedan sin cifra para evitar recorrerlas mientras navegas.

## Centrar el menú en el CRT

Entra en **Z → L** para ir a Ajustes y elige **Pantalla y tema → Calibración CRT**. Empieza por centrar la retícula. Ajusta después el ancho y el alto hasta que veas las cuatro esquinas amarillas.

| Control | Acción |
| --- | --- |
| Cruceta o stick | Mueve el encuadre un píxel por paso en el eje elegido. |
| C izquierda / derecha | Estrecha / ensancha. |
| C abajo / arriba | Reduce / aumenta el alto. |
| START | Recupera el centro y los márgenes de 16 × 12 en la vista previa. |
| A | Guarda el tamaño y la posición. |
| B / Z | Descarta la prueba. B vuelve a Pantalla y tema y Z cierra el panel. |

El marco parte de 608 × 456 dentro de una señal de 640 × 480. Los márgenes por lado admiten 8–32 píxeles en horizontal y 6–24 en vertical. Cada paso de tamaño mueve los dos bordes. El desplazamiento se limita al margen disponible. Si no puedes ampliar más, acerca el marco al centro. La galería pequeña mantiene las **5 × 3** posiciones. El ajuste corresponde al menú y no altera la señal de los juegos.

| Tamaños de archivo | Ejemplo con X +5 e Y −3 |
| --- | --- |
| ![Mostrar tamaños](screenshots/v1.3.1-beta.1/tamanos.png) | ![Calibración desplazada](screenshots/v1.3.1-beta.1/crt.png) |

## Al lanzar una ROM de N64

| Cartucho | Caja 3D |
| --- | --- |
| ![Carga con cartucho](screenshots/v1.3.1-beta.1/carga.png) | ![Carga con caja 3D](screenshots/v1.3.1-beta.1/carga-3d.png) |

El recuadro para la imagen pasa de **120 × 90** al lanzar desde la galería a **224 × 196 píxeles**. El dibujo se centra y conserva sus proporciones. Se respeta la selección **Al jugar** y la excepción que tenga ese título. El espacio es independiente del tamaño de la galería.

La fecha del reloj aparece centrada cuando es válida. Debajo se muestran el título, el código, la región y P1–P4 con su accesorio. «Sin accesorio» indica que hay mando. «Sin conectar» indica un puerto libre. También se distinguen Rumble Pak, Controller Pak, Transfer Pak, Sensor BIO, Snap Station y accesorios desconocidos. El menú toma una lectura al iniciar la carga. El porcentaje sigue el progreso real, sin añadir una pausa.

Las vistas de esta guía se han generado en PC con las rutinas y recursos del menú. La fecha, los puertos, los juegos y los porcentajes son ejemplos.

## Prueba en Nintendo 64

Haz cada recorrido con los dos Paks. Usa una carpeta de prueba y un archivo que puedas descartar. Para repetir la primera importación sin perder ajustes, utiliza dos copias independientes de la misma tarjeta inicial.

| Prueba | Jumper Pak · 4 MB | Expansion Pak · 8 MB |
| --- | :---: | :---: |
| Primer inicio, idioma y tema heredados, tamaños visibles y `config.ini` intacto | ☐ | ☐ |
| Cambiar tema, ocultar tamaños, reiniciar, abrir otro menú y volver a LNR | ☐ | ☐ |
| Fijar dos carpetas, cancelar al desfijar, confirmar y revisar la otra pestaña y Favoritos | ☐ | ☐ |
| Revisar y desfijar una pestaña vacía y otra cuya carpeta se haya movido | ☐ | ☐ |
| TXT con Z, propiedades, copiar, pegar, cancelar borrado y volver con B | ☐ | ☐ |
| Mover y redimensionar, cancelar, guardar, reiniciar, comprobar esquinas y restaurar | ☐ | ☐ |
| Probar cartucho, caja 3D, carátula JAP y juego sin imagen desde la galería y Archivos | ☐ | ☐ |
| Comprobar reloj, puertos libres, mando sin accesorio, Rumble Pak y Controller Pak | ☐ | ☐ |
| Con música y FPS, desplazarse rápido entre carátulas y cambiar de pestaña | ☐ | ☐ |

Para informar de una incidencia indica Pak, región de la consola, tema, tipo de imagen, mandos, pasos exactos y si la configuración procedía de otro menú. Para comparar FPS, repite el mismo recorrido con la misma tarjeta y el mismo tema.

[Guía de la base v1.3.0](GUIA-1.3.0.md) · [Mediciones](BUILD-VERSIONS.md) · [Compilación](ARTWORK.md#reproduce-v131-beta1)

## English

**Public test build for SummerCart64.** Use the same FULL menu with either memory configuration. Hardware validation is pending. Power off, back up your existing menu, the entire `menu` folder and external saves. Extract the FULL ZIP on a PC. Copy only `sc64menu.n64` to the SD root. Power off before switching Paks. Restore the previous binary to roll back. Shared lists keep any changes.

- On first launch LNR imports compatible options from `/menu/config.ini` and leaves it untouched. LNR uses `/menu/config-lnr.ini` from then on, verifies staged writes and keeps a previous good copy. Factory reset stays within LNR. Existing favorites, history and library paths are shared.
- In a pinned tab press **Z → Unpin library**. Cancel is selected first. Confirm to return to Favorites. Games, saves and favorites remain. Empty tabs offer rescan and unpin even if the original directory is missing.
- In Files, press **Z** on a regular file for direct actions. **B** returns to the list. Delete still asks for confirmation. File sizes default to on. Change this in **Settings → Files and saves**.
- Under **Screen and theme → CRT calibration**, move with the D-pad or stick. C-left/right adjust width and C-down/up adjust height. START previews centered 16 × 12 margins, A saves, B cancels and Z closes without saving. This affects the menu only.
- Launch an N64 game to check the 224 × 196 artwork area, date when available, port status and actual progress. Controller state is sampled once before loading.
- Repeat on both 4 MB and 8 MB systems. Test a second boot, cancel then confirm unpinning, use a disposable TXT for copy and delete cancellation, test CRT offsets after restart, compare cover shapes and controller accessories, then scroll rapidly with music and the FPS counter enabled.

PC reference images with example data follow.

| Unpin | Confirm | Empty library | File actions |
| --- | --- | --- | --- |
| ![Unpin](screenshots/v1.3.1-beta.1/desfijar-en.png) | ![Confirm](screenshots/v1.3.1-beta.1/confirmar-en.png) | ![Empty](screenshots/v1.3.1-beta.1/vacia-en.png) | ![File](screenshots/v1.3.1-beta.1/archivo-en.png) |

| File sizes | CRT | Cartridge | 3D box |
| --- | --- | --- | --- |
| ![Sizes](screenshots/v1.3.1-beta.1/tamanos-en.png) | ![CRT](screenshots/v1.3.1-beta.1/crt-en.png) | ![Cartridge](screenshots/v1.3.1-beta.1/carga-en.png) | ![Box](screenshots/v1.3.1-beta.1/carga-3d-en.png) |
