# Estados, Paks y capturas · Guía de bolsillo

**N64ever-LNR v2.0.0-beta.26 · SummerCart64 · Expansion Pak de 8 MB**

[Manual, páginas 67–96](../Manual-N64everLNR.pdf#page=67) · [Galería](Galeria.html) · [Volver a la guía](README.md)

## Quiero poder retomar esta carrera

1. Guarda una copia de la tarjeta. Elige una ROM compatible. En **Z → Juego → Savestates y menú IGR**, activa **Guardado instantáneo** y deja dos ranuras. También puedes entrar por **Ajustes → Sistema y créditos**. Prueba primero sin parches, trucos, nitidez ni modo flash.
2. En la partida, abre el IGR en el mando 1. Selecciona una fila disponible y pulsa **Z**. Deja terminar la escritura. **A** carga una partida ya guardada.
3. Ve a Opciones. Elige **Volver al menú (EXIT)**. Si ya guardaste y no tienes más avances que conservar, confirma la salida. O utiliza **Guardar y salir** para suspender y reanudar con la misma versión. Comprueba antes la ranura de destino en Estados.
4. En la galería pulsa **A** y busca **Saves** junto al disquete. Pulsa **C arriba** y elige por hora y captura. Mantén **C izquierda** para ampliar. Suelta y pulsa **A** para arrancar desde ese momento. La carga se completa al inicializarse el juego.

![Gestor de la ficha con una partida](Screenshots/16-Gestionar-estados.png)

## En pleno juego, con el IGR cerrado

| Acción | Clásicos | Alternativos |
|---|---|---|
| Abrir el IGR | R + Z + START | L + Z + START |
| Guardar | L + R + cruceta arriba | L + R + C abajo |
| Cargar | L + R + cruceta abajo | L + R + C arriba |
| Preguntar si quieres salir | Z + START + C abajo | Z + START + C abajo |
| Captura PNG si está activa | L + R + Z | L + R + Z |

Suelta los botones antes de responder. En la salida, A o START regresa al menú y B abre el IGR. En el panel, L y R cambian de pestaña. C arriba y abajo cambian la página de estados. Un asterisco identifica un estado creado con cámara lenta habilitada.

**8BitDo 64 de 2,4 GHz** · Los dos gatillos traseros envían Z. El [fabricante](https://support.8bitdo.com/faq/64-Wireless-Controller.html) reserva L + R + cruceta arriba durante unos cinco segundos para cambiar el modo del receptor. Prueba **Alternativos** si usas este mando. [Ver esquemas y combos](../Manual-N64everLNR.pdf#page=71).

## Al borrar hay dos confirmaciones distintas

| Punto de entrada | Iniciar la acción | Eliminar definitivamente | Cancelar |
|---|---|---|---|
| Gestor de la ficha | START y soltar | A o START de nuevo | B |
| IGR en Estados | C derecha y soltar | A | B |

En la ficha, espera a que acabe el recuento marcado con +. Revisa la fila roja y la miniatura. Si la cabecera ha cambiado se cancela la acción. Cierra y abre el gestor. El borrado no afecta al Pak virtual ni al guardado interno. Al eliminar el último estado desde la ficha se actualizan las marcas del juego.

[Confirmación en la ficha](Screenshots/40-Confirmar-borrado-desde-Saves.png) · [Confirmación en el IGR](Screenshots/38-IGR-Borrar-desde-Estados.png)

## Me quedan 100 MB libres

Dos reservas son unos **16,05 MiB** por juego. Para añadir otra pareja se comprueba que quepan ambos archivos, el redondeo por clúster y un margen de 16 MiB. Calcula al menos **33 MiB libres** antes de ampliar, además de lo necesario para fotos y auxiliares. En una tarjeta justa, mantén el mínimo de dos, conserva copias en el PC y desactiva las capturas que no necesites.

- **Slot Inactivo** se muestra en gris y ocupa cero bytes.
- **Slot Disponible** reserva 8.413.184 bytes. Para guardar se usa el IGR.
- **Slot ocupado** contiene una partida. El tamaño del archivo por sí solo no permite reconocerla.
- Al usar la última libre se solicitan dos más para el próximo arranque. Una sobrescritura no genera otra petición. Se crece por parejas hasta 256. Si faltase sitio, libera espacio antes de volver a entrar.
- Si todas estaban llenas desde una beta anterior, usa **Activar** sobre la siguiente pareja gris en Saves y carga un estado. B cancela la petición manual.
- Dentro del juego, borrar deja el hueco disponible hasta salir. Al volver al menú con 8 MB se revisa el último título del historial. Desde el gestor se comprueba la cola al borrar. Se conservan números y huecos intermedios. Si desaparecen todas las partidas pueden quedar dos reservas. Un mínimo superior volverá a solicitarse al lanzar la ROM.
- Una tarjeta con rutas incompletas puede aplazar la limpieza. Nunca borres .stN sueltos para recuperar espacio.

## Tarjeta, Pak o estado

| Dato | Qué conservar |
|---|---|
| Guardado interno | Las partidas .sav junto a la ROM o en el directorio saves correspondiente |
| Estado | La subcarpeta completa del juego en /lnr-savestates |
| Memoria virtual | La subcarpeta del juego en /lnr-paks, con su archivo .pak de 32 KiB |
| Fotos | Los PNG de /lnr-screenshots una vez exportados |
| Copia de Controller Pak físico | El contenido de /menu/cpak_saves |
| Preferencias y colección | /menu y las copias externas de partidas y contenidos |

El Pak virtual sirve para juegos que piden una tarjeta desde su propio menú de guardado. Un puerto libre con mando conectado es preferible. En un puerto con Rumble Pak pierdes temporalmente la vibración. P3 y P4 necesitan mando y compatibilidad del juego. Evita un puerto con Pak físico. Con un puerto preparado y el IGR activo puedes cambiarlo en Opciones. OFF recupera los accesorios físicos. No cambies accesorios físicos en caliente.

## Pasar una partida a otro SummerCart64

Utiliza la misma ROM, versión y ajustes compatibles. Sal al menú, espera las exportaciones, apaga y respalda ambos destinos. Copia la subcarpeta entera del juego. Por ejemplo, **MARIOKART64 [3E5055B62E92DA52]**. Respeta su nombre y copia aparte tus .sav. Evita llevarte pending.bin o directorios temporales al nuevo cartucho.

Deja intactas las rutas antiguas /savestates-lnr y /savestates-lnr/paks. La migración se realiza por juego al usar la opción correspondiente. Si aparece una carpeta temporal o dos conjuntos para la misma ROM, guarda ambos por separado antes de reintentar. No mezcles las ranuras. Respalda también /screenshots-lnr si existe.

## ¿En qué se diferencian las imágenes?

Una miniatura nueva ocupa exactamente 128 × 96 × 1 = **12.288 bytes**. El color RGB332 utiliza ocho bits por punto. Una escena más colorida no aumenta ese tamaño. Se leen también 80 × 60 en 16 bits y 120 × 90 en 8 bits. Una beta anterior a la .17 puede rechazar estados nuevos. El zoom amplía lo que hay.

La foto PNG es independiente y su tamaño final varía. La reserva común **pending.bin** empieza en 8 MB. Puedes escoger 4, 8, 16, 32 o 64 MB desde Sistema y créditos. Si antes eran 64, los 56 MiB de diferencia se recuperan una vez exportado lo pendiente y ajustada la reserva al preparar otra sesión con fotos. Si falla la exportación, respalda el archivo y libera espacio. Conserva cualquier copia temporal hasta comprobar los PNG.

## Casos especiales

El modo para ROM grandes escribe en la flash de datos del cartucho y puede usar .stx y .stash. Déjalo desactivado mientras no sea necesario. No admite el Pak virtual. En algunos títulos deben desactivarse nitidez, trucos o cámara lenta. Las imágenes de disco y determinados arranques tienen restricciones. La lista de perfiles De-Blur no es una lista de compatibilidad de guardados.
