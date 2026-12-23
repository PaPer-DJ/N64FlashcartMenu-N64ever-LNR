# N64ever-LNR v2.0.0-beta.7 · SummerCart64

**[Descargar FULL para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.7/N64ever-LNR-v2.0.0-beta.7-FULL-SC64.zip)** · [Guía de uso](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.7/LEEME.txt) · [Versión estable v1.5.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.2)

Beta pública para pruebas. Conserva una copia del menú y de las partidas. Con la consola apagada, sustituye solo `sc64menu.n64` en la raíz de la microSD.

### Guardado instantáneo y menú dentro del juego

En la galería selecciona un juego de N64 y pulsa **Z → Juego → Savestates y menú IGR**. Con Expansion Pak de 8 MB puedes activar el guardado instantáneo. La combinación clásica para abrir el IGR es **R + Z + START**. Con atajos alternativos usa **L + Z + START**. Con 4 MB puedes consultar los ajustes.

- **Estados** muestra las ranuras, la captura y la fecha. Pulsa Z para guardar, A para cargar o C derecha para explorar el estado con la cámara libre.
- Cambia de pestaña con **L o R**. En **Juego** encontrarás la cámara libre, la vuelta al menú, guardar y salir y los ajustes de sesión disponibles.
- Hay confirmaciones antes de sobrescribir, borrar o salir. La compatibilidad varía según el título. Reserva espacio suficiente en la tarjeta, unos 8 MB por ranura. Consulta la guía antes de habilitar el modo especial para ROM de 64 MB.

### Navegación, imagen y estabilidad

- C izquierda y derecha saltan por inicial en Favoritos, Historial, bibliotecas y Explorador. Se respeta el orden manual de Favoritos y se aplaza medio segundo la carga de portadas nuevas mientras saltas.
- A abre la ficha. El menú Z da acceso directo a jugar, gestionar favoritos y configurar el IGR. Puedes renombrar las pestañas ancladas.
- La ficha de las ediciones compatibles indica si se puede reducir el desenfoque. Al cargar se muestra la mejora de nitidez preparada para esa partida.
- El salvapantallas adapta su avance al tiempo transcurrido. Se incluye la corrección de la cola de alta prioridad del RSP y mejoras en la gestión de las carátulas de emuladores.

La descarga incluye instrucciones, ejemplos del IGR generados en PC, pruebas y créditos. El paquete de fuentes incluye las dependencias y las instrucciones de compilación. Gracias a los autores del menú original, libdragon y SC64SS.

## Código y compilación

Para reproducir esta beta descarga [las fuentes con todos los recursos](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.7/N64ever-LNR-v2.0.0-beta.7-source.tar.gz) y sigue [COMPILAR-BETA7.txt](COMPILAR-BETA7.txt). El paquete de fuentes incluye la corrección de la cola RSP de libdragon que aplica el [parche](docs/v2.0.0-beta.7/rspq.patch) de esta rama. Puedes consultar la [documentación general](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/main) y los [créditos del proyecto](NOTICE).

La integración de estados de juego está basada en [SC64SS de John Steinmeyer y colaboradores](https://github.com/john-steinmeyer/sc64-savestates/tree/53e1ff9a8e852a23ae07cebf88846a6012dfda7c), con la [licencia AGPL v3](docs/sc64ss-LICENSE.md).
