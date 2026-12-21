# N64ever-LNR · Historial de versiones estables

[Guía del menú](../../GUIA-1.5.2.md) · [Créditos](Creditos.md) · [English](#english)

## v1.5.2 · Revisión documental R1 · 21 de diciembre de 2026

- [Paquete FULL organizado](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-FULL-SC64-Docs-R1.zip) con el mismo `sc64menu.n64` de la v1.5.2 estable. Quien tenga esa versión puede dejar la microSD como está.
- [Guía rápida · 8 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Guia-Rapida.pdf) · [Manual de usuario · 52 págs.](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-Manual-de-Usuario.pdf) · [LEEME en texto](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/LEEME-README.txt).
- Galería local con 80 capturas en `Docs`, conversor en `Tools`, fuente japonesa y ejemplo en `Extras` y avisos revisados en `Licenses`.
- [Sumas de la revisión R1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/SHA256SUMS-R1.txt). Se conservan las descargas originales para que los enlaces anteriores sigan funcionando.

## v1.5.2 · 20 de diciembre de 2026

**Edición estable de cierre de la serie 1.x para SummerCart64.** Reúne las mejoras de las betas 1.5.0 y muestra la versión estable en la primera línea de créditos.

### Explorar la microSD

- Fija hasta ocho carpetas como pestañas independientes. Cada una tiene el icono de Archivos. Las bibliotecas de N64 conservan sus galerías de carátulas.
- La guía **+ Biblioteca** aparece mientras no haya bibliotecas de N64. Explica las dos opciones del menú Z y desaparece al fijar la primera biblioteca.
- Elige **Portada**, **Mix2**, **Wheel** o **No** para las ROMs de emuladores. Al abrir la ficha se muestra una imagen, el emulador y los metadatos locales disponibles en `gamelist.xml`.
- Con Portada y Mix2, el menú busca primero una imagen con el mismo nombre que la ROM en la raíz de `media`. Wheel da prioridad al logotipo.
- Ocultar los elementos protegidos oculta también los archivos y carpetas que empiezan por un punto. Las ayudas de Z explican cómo añadir o quitar juegos de Favoritos y gestionar archivos.

### Colección, imagen y fichas

- Busca en la galería activa, deja que **Sorpréndeme** elija un juego, ordena temporalmente tus favoritos o deshaz el último movimiento.
- Guarda accesos rápidos, comprueba rutas y crea una copia de la colección. Hay un diagnóstico para revisar la galería en 4 y 8 MB.
- Guarda dos perfiles de pantalla. **Pantalla y tema** tiene iconos y distingue 480i de 480i Suavizado.
- Los puertos aparecen a la izquierda. A la derecha van memoria, música, efectos y hora o FPS.
- La ficha de N64 indica el máximo de jugadores locales verificado para esa ROM, con independencia de los mandos conectados.

### Distribución

- Se ha recompilado el menú como **v1.5.2 ESTABLE**. La compilación conserva los recursos de la beta.4.
- El ZIP FULL original del 20 de diciembre dejaba a mano solo el menú, el README y este historial. Las capturas actuales y la documentación complementaria están en `docs`, los avisos en `license` y el conversor de Windows, la fuente japonesa y el ejemplo de medios en `Opcional`.

## v1.4.0 · 20 de diciembre de 2026

**Vídeo suavizado, lectura en CRT y fichas de juego.** Incluye las mejoras probadas durante la serie 1.3.1.

### Galería y mandos

- **Cinco columnas y tres filas** con el diseño Pequeño + Cuadrado. El título del juego queda separado de la región y el nombre completo del archivo pasa a la ficha.
- **Botones C** para saltar por páginas, por iniciales o a los extremos de la lista.
- Pulsa **B** para mover una caja y otra vez **B** para cancelar. **A o START** confirman la nueva posición.
- En la cabecera se agrupan los mandos. Cada accesorio aparece al lado de su puerto. El logo crece y los extremos se alinean con los gatillos para aprovechar mejor el área visible del CRT.
- El indicador superior derecho permite elegir entre reloj, FPS y desactivado.

### Imagen y lectura

- La salida entrelazada suavizada reduce el parpadeo. También se puede elegir entrelazado original o progresivo de baja resolución. Una prueba de cinco segundos permite confirmar el cambio con START.
- La calibración del CRT permite desplazar la imagen y ajustar su tamaño.
- Atkinson Hyperlegible a 17 puntos se acerca al tamaño visual de Classic. Las fichas sitúan la compatibilidad junto a cada accesorio y los requisitos de memoria bajo la sinopsis. El máximo de jugadores locales aparece cuando hay datos fiables para la edición.

### Archivos y ajustes

- Puedes desfijar una biblioteca desde su propia pestaña. Los archivos permanecen en la tarjeta.
- El explorador muestra el tamaño de los archivos por defecto. En los archivos ordinarios, Z da acceso directo a la gestión.
- La configuración pasa a `/menu/config-lnr.ini`. Favoritos, bibliotecas e historial conservan las rutas compartidas.
- La pantalla de carga amplía la imagen del juego y enseña los mandos conectados, sus accesorios y la fecha disponible.

**Memoria.** Desde las primeras pruebas FULL con 4 MB, el código y los datos estáticos del menú han pasado de 1.742.332 a 1.236.108 bytes. Son 506.224 bytes menos, un 29,1 %. Esta cifra corresponde al ejecutable y excluye la memoria dinámica y el tamaño de las imágenes en el cartucho.

## v1.3.0 · 19 de diciembre de 2026

**Cuatro temas y acceso directo a la microSD.**

- Modern, Classic, Premium y Retrowave en Favoritos, bibliotecas y Archivos. La galería Pequeña mantiene sus tres filas al mostrar u ocultar los títulos.
- Archivos cierra el recorrido circular de pestañas. El explorador muestra once filas y carga la vista previa tras una breve pausa del cursor para dar prioridad al audio.
- El panel Pantalla y tema reúne los indicadores de memoria, mandos, accesorios y sonido, el contador de FPS y los márgenes de CRT.
- Una pulsación de B permite iniciar el movimiento de un favorito. En una biblioteca, B cambia la estrella del juego.

## v1.2.0 · 18 de diciembre de 2026

**Música, bibliotecas y carátulas japonesas.**

- Llegan los bucles originales Andén de neón y Órbita 64, la reproducción de MP3 y WAV64 desde la microSD y el conversor LNR Music para Windows x64.
- El panel Z agrupa las acciones por contexto. Se pueden elegir imágenes independientes para la galería, la ficha y la carga del juego.
- Las bibliotecas se leen por partes y reutilizan el catálogo durante la sesión. La carga de carátulas se coordina con la música para evitar cortes.
- Se recupera la tercera fila con cajas japonesas verticales en tamaño Pequeño.

## v1.1.2 · 17 de diciembre de 2026

**Fichas en español e inglés.**

- Se adaptan al español las 445 descripciones de base y dos ediciones específicas. La ficha reúne género, estudio, mercado, vídeo, lanzamiento regional y tamaño del archivo.
- Un solo título centrado, sinopsis desplazable y continuidad visual al pasar de la portada seleccionada a la ficha.
- La lectura bajo demanda de los datos de la edición y el idioma activos reduce en 12.224 bytes la parte estática respecto a la v1.1.1.

## v1.1.1 · 17 de diciembre de 2026

**Fuentes más ligeras y navegación más rápida.**

- Classic y Atkinson permanecen disponibles al cambiar de fuente, sin vaciar la galería. En esta versión, ambas juntas necesitan 675.504 bytes menos que la Classic anterior por sí sola.
- La caché crece de 32 a 40 copias en 4 MB y de 48 a 56 originales en 8 MB. Las filas siguientes se preparan en la dirección del desplazamiento.
- Se mantienen las 2.759 imágenes del menú con la misma calidad.

## v1.1.0 · 17 de diciembre de 2026

**Menús en castellano y galería pensada para CRT.**

- Nueva presentación de arranque, bienvenida bilingüe, ayudas de botones en color, importación de favoritos y cuatro modalidades de vibración.
- Cuatro niveles de zoom, fichas más amplias y presentaciones diferenciadas de caja, portada y cartucho.
- Se retiran 401 contraportadas. El archivo pasa de 48.693.248 a 43.974.656 bytes conservando la resolución y la compresión de las demás imágenes.

## v1.0.0 · 17 de diciembre de 2026

**Primera estable FULL de LaNaveRETRO para SummerCart64.**

- Una descarga para Jumper Pak y Expansion Pak. Mejoras en la reserva de memoria, la lectura de listas y la carga anticipada de carátulas.
- Arranque con el logo LNR. En el perfil de 8 MB la reserva de la presentación baja de 614.608 a 75.728 bytes.
- El salvapantallas alterna filas de cajas y cartuchos 3D y puede limitarse a Favoritos. Se reutilizan imágenes y se controla el trabajo por fotograma.

<a id="english"></a>
## English

| Release | Highlights |
|---|---|
| 1.5.2 | Folder tabs, emulator media, collection tools, screen profiles, a clearer game card and first-run guide. Rebuilt with an explicit stable version. |
| 1.4.0 | Smoothed video, CRT positioning, reversible moves, clock or FPS, larger Atkinson text, accessory support and local player counts. |
| 1.3.0 | Four themes, a Files tab, hardware indicators and CRT margins. |
| 1.2.0 | Two original loops, SD music, Windows converter, incremental scanning and three rows of Japanese covers. |
| 1.1.2 | Bilingual game descriptions and on-demand details. |
| 1.1.1 | Lighter fonts and a larger artwork cache on both memory configurations. |
| 1.1.0 | Spanish interface, animated startup, zoom, rumble and front artwork. |
| 1.0.0 | First stable FULL release for both Paks, with optimized startup and screensaver. |

[Historial técnico con las versiones intermedias](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/CHANGELOG.md) · [Mediciones y compilaciones](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.5.2/BUILD-VERSIONS.md) · [Guía](../../GUIA-1.5.2.md)
