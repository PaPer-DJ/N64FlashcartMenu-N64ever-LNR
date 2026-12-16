# N64ever-LNR v0.1.1-beta.3-r5 — Carátulas originales / Native cover rendering

**Compilación experimental FULL para SummerCart64 / Experimental FULL test build**

## Español

**Carátulas originales con Jumper Pak**

La r4 recuperó las imágenes en consola a costa de una conversión intermedia a 64 × 46 píxeles. La r5 elimina ese paso. En 4 y 8 MiB el procesador gráfico recibe las imágenes RGBA16 originales y aplica el mismo filtro y encuadre. En 4 MiB, el menú guarda los píxeles finales de cada casilla estática y solo los reutiliza a escala 1:1. Para ampliar, abrir una ficha o cambiar de tamaño vuelve a la imagen original. Al faltar espacio para guardar una casilla, la dibuja desde la ROM, lo que puede ralentizar el desplazamiento.

Con 4 MiB, el cartucho gris provisional se dibuja con formas simples. El salvapantallas libera las copias de la galería y usa los originales en una o dos filas según la RAM disponible. La página puede tardar en recargarse al volver. Se mantienen los ajustes guardados y el límite de 48 imágenes con Expansion Pak.

Guarda una copia del menú y de tus datos. Sustituye solo sc64menu.n64. Prueba en frío con Jumper Pak, compara una portada con letras pequeñas al seleccionarla y al abrir la ficha con A. Cambia de página varias veces y regresa. Prueba L + R durante 1,5 segundos y vuelve a la galería. Compara los mismos juegos y ajustes con Expansion Pak. La validación en consola sigue pendiente.

Si falta una imagen con 4 MiB, selecciona el juego y fotografía la franja inferior. ART ID indica que no se pudo obtener el código del juego. ART MISS indica que no se encontró una imagen utilizable. ART RAM o ART READ indican un problema de memoria o lectura y se reintentan. ART FORMAT indica un formato inesperado. Con poca RAM se omiten los PNG externos para dar prioridad a las imágenes integradas.

**Cambios de r3 frente a r2**

El informe de la consola con Jumper Pak situaba el bloqueo en la creación de rutas vacías al iniciar las listas. La r3 reserva espacio solo para las rutas que existen. Lee y guarda las listas por bloques, sin crear una segunda copia completa de los INI en RAM. Mantiene el límite de 2.048 favoritos y 64 entradas de historial. La ordenación alfabética reorganiza las entradas sin duplicar la lista entera.

Si falla la lectura, el menú protege el archivo y bloquea la escritura de esa lista durante la sesión. Si se muestra «Could not load favorites», conserva la microSD tal cual e indica el tamaño de favorites.ini y history.ini. Una marca de migración ausente ya no provoca el borrado de las listas.

Comprueba también los favoritos y el historial tras iniciar un juego y reiniciar.

**Cambios de r2 que se conservan**

La r2 cambió el temporizador y la carga de la presentación. Mantiene las mejoras de navegación de la beta.2, las 3.160 imágenes originales y la comprobación de 128 KiB para las cargas a tamaño completo.

- Con Jumper Pak (4 MiB) se omiten la presentación y su espera. Se conserva la preferencia para volver a usarla con Expansion Pak. Con 8 MiB se carga como máximo una imagen de inicio, se libera al terminar y se omite si está desactivada. No se restaura el antiguo fondo en caché al arrancar.
- El temporizador cuenta desde la primera lectura sin actividad. Una dirección tiene prioridad incluso al cumplirse el plazo. Los intervalos sin lecturas de más de un segundo reinician la cuenta. El atajo utiliza el mismo reloj local.
- Para probar un minuto, navega con la cruceta durante dos minutos, suéltala y comprueba el tiempo. Repite con una pulsación a los 55 segundos. Debe pasar un minuto entero desde que sueltas. Comprueba también el arranque en frío con ambos Pak.
- **Actividad real del mando:** botones mantenidos y recién pulsados, cruceta, stick y todos los mandos conectados, incluido R. No depende del auto-repeat.
- **Atajo:** mantener solo L + R en el mismo mando durante **1,5 segundos**. Cualquier otra pulsación, dirección u otro mando activo cancela el gesto. Después de activarlo, únicamente se ignoran los gatillos residuales hasta soltarlos.
- Se evita la activación sobre diálogos, movimiento, escaneos y ordenación.
- Catálogo de imágenes integrado en la ROM; el cargador del salvapantallas no busca alternativas PNG, configuraciones INI ni carpetas en microSD. Se cancela la carga PNG pendiente de la galería al entrar. El resto del menú (por ejemplo audio personalizado) conserva su comportamiento.
- Memoria compartida con la galería: límites de 24/48 carátulas, hasta dos filas con Jumper Pak y tres con Expansion Pak según el presupuesto disponible. Se tienen en cuenta las imágenes conservadas de Favorites al estar en + Library. Cuando hace falta liberar memoria, se conserva la página reciente siempre que sea posible.
- Sincronización gráfica antes de liberar texturas, limpieza al despertar o cambiar de vista y un máximo de una carga nueva por fotograma. Reintento de cargas fallidas cada 750 ms como máximo; reutilización de las imágenes disponibles si falta RAM. Si no hay memoria contigua suficiente para empezar, se mantiene la galería.

**Instalación:** apaga la Nintendo 64, respalda el sc64menu.n64 anterior y tus configuraciones/partidas, extrae el ZIP FULL y copia sc64menu.n64 a la raíz de la microSD. No hace falta un paquete adicional de carátulas. La [beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2) sigue siendo el respaldo público.

**Pendiente:** validación en hardware real, activaciones repetidas, pruebas largas y 4 MiB. No se afirma que se haya demostrado o eliminado una fuga concreta en ejecución.

## English

R5 removes the 64 × 46 conversion. Both memory configurations draw the original RGBA16 art with the same RDP geometry. On 4 MiB the menu may replay the final static cell pixels 1:1. Zoom and Inspect use native artwork. The 4 MiB marquee reclaims display copies and shows one or two rows of native sprites. The fallback placeholder is procedural. Low memory may slow scrolling and skip external PNGs. Please compare the same games with both memory configurations.

R3 uses exact-size paths and streaming list I/O for up to 2,048 favorites and 64 history entries. It protects unreadable lists from writeback, stages saves, and sorts in place. A missing migration marker no longer erases existing lists. Test a cold boot on the original card with the Jumper Pak, verify both lists and reboot after launching a game. Real hardware testing is pending.

4 MiB systems skip the boot image and its delay without changing saved preferences. On 8 MiB systems the menu loads at most one enabled splash and releases it after use. Optional ROM sprites tolerate allocation failure. Idle and shortcut timing now use consecutive CPU counter samples, resetting after input or a long gap.

Screensaver improvements include raw controller activity, exclusive same-port L+R held for 1.5 seconds, immediate wake on any unrelated input, no automatic activation over modal operations, exact ROM-only artwork index, cancellation of pending gallery PNG reads, shared 24/48 cover budget including parked Favorites, synchronized texture release, full lifecycle cleanup, one new load per frame and 750 ms failure backoff. LITE without baked artwork does not activate the saver. The original baked sprites remain in the FULL ROM.

Install by backing up your existing menu and data, extracting the FULL ZIP, and copying sc64menu.n64 to the root of your SummerCart64 microSD. The [published beta.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2) remains available; this build is pending real-hardware and long-run validation.

See [CHANGELOG.md](CHANGELOG.md), [ARTWORK.md](ARTWORK.md) and [NOTICE](NOTICE) for history, provenance and licenses.
