## N64ever-LNR · Beta pública para SummerCart64

**[⬇ Descargar FULL para Jumper Pak y Expansion Pak](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.1/N64ever-LNR-v1.3.1-beta.1-FULL-SC64.zip)** · [Guía visual y pruebas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.1/GUIA-1.3.1-beta.1.md) · [Versión estable v1.3.0](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0)

Esta beta está preparada para probarla en Nintendo 64 con 4 y 8 MB. La v1.3.0 sigue siendo la versión recomendada para uso habitual.

![Carga de una ROM con tres mandos y un puerto libre](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.3.1-beta.1/screenshots/v1.3.1-beta.1/carga.png)

*Vista generada en PC con los recursos del menú. El juego, la fecha, los mandos y el progreso son ejemplos.*

### Qué cambia

- **Bibliotecas.** Pulsa **Z → Desfijar biblioteca** en la propia pestaña. Verás su nombre y «Cancelar» seleccionado. Confirmar te devuelve a Favoritos. Puedes hacerlo incluso si la carpeta ha desaparecido.
- **Archivos.** Los tamaños se ven de entrada. Al pulsar **Z** sobre un fichero normal tienes directamente sus acciones. B vuelve a la lista y el borrado sigue pidiendo confirmación.
- **CRT.** La cruceta o el stick mueven el menú. Los botones C ajustan el ancho y el alto. A guarda, B cancela y START recupera el centro con márgenes de 16 × 12.
- **Carga de juegos N64.** Imagen ampliada a un área de 224 × 196, fecha si está disponible, estado de los cuatro puertos, accesorios y progreso real.
- **Ajustes independientes.** La primera vez LNR lee los ajustes compatibles de `/menu/config.ini` y crea `/menu/config-lnr.ini`. Conserva el original. Favoritos, historial y bibliotecas siguen compartidos. Hay verificación de escritura y copia de respaldo.

### Instalación y prueba

Con la N64 apagada, guarda una copia del menú, la carpeta `menu` y tus partidas. Descomprime en el PC y copia solo **sc64menu.n64** a la raíz de la microSD. Para volver a la v1.3.0 recupera su binario. Apaga la consola antes de cambiar de Pak.

Las pruebas automatizadas de compilación y funcionamiento en PC se detallan en [BUILD-VERSIONS.md](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.1/BUILD-VERSIONS.md). Falta la validación en consola. Nos interesa especialmente cómo se comportan el audio y la galería al bajar rápido con el Jumper Pak. Si encuentras un problema, indica qué Pak usas y los pasos para reproducirlo.

[Conversor Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.1/N64ever-LNR-v1.3.1-beta.1-Conversor-Windows-x64.zip) · [Código completo con dependencias y recursos](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.1/N64ever-LNR-v1.3.1-beta.1-source.tar.gz) · [SHA-256 de las descargas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.1/SHA256SUMS.txt)

SHA-256 de `sc64menu.n64`

`1e1745c1c2cdf67f43d5f067408c8556c120c429f8d0230939d19089c908f0d5`

### English

**Public beta, pending console tests with both Paks.** The stable download remains v1.3.0. Back up the menu, SD settings and saves. Power off and copy only `sc64menu.n64` from the FULL ZIP to the SD root. Restore the previous binary to roll back.

Press Z to unpin a library from its tab or manage a regular file directly. Sizes default to visible. Move the CRT frame with the D-pad or stick, resize with C, save with A or cancel with B. The larger launch view shows controller accessories, date and real progress. LNR imports settings once into `/menu/config-lnr.ini` and keeps shared lists in place. [English guide and test checklist](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.1/GUIA-1.3.1-beta.1.md#english).
