# N64ever-LNR v2.0.0-beta.26 · SummerCart64

**[Descargar FULL para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/N64ever-LNR-v2.0.0-beta.26-FULL-SC64.zip)** · [Guía rápida](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/GUIA-RAPIDA.pdf) · [Manual completo](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/Manual-N64everLNR.pdf) · [Estable 1.5.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.5.2)

¿Os acordáis de recorrer una estantería de juegos mirando las cajas? Eso queríamos recuperar en **Archivos**. Avanzas, vuelves atrás, abres la ficha para leer de qué va el juego y ahí sigue la portada al regresar. ¡Todo desde la propia Nintendo 64!

Esta **pre-release** reúne los cambios de las betas 15 a 26. La prueba en consola que nos ha animado a publicarla ha sido precisamente esa vuelta por la colección de ROM con las carátulas ya preparadas. La velocidad de la primera lectura sigue dependiendo de la tarjeta y del formato.

## Instalación

1. Apaga la consola y haz una copia de la microSD en el PC. Conserva el menú anterior, los ajustes y las partidas.
2. Descarga el **FULL para SummerCart64**. Extrae y sustituye únicamente `sc64menu.n64` en la raíz de la tarjeta. Deja las carpetas donde están.
3. Enciende la N64. Si ya tenías una colección, prueba a recorrerla desde **Archivos**. En el ZIP encontrarás también dos imágenes de ejemplo en `Extras/Prueba-LNRA`.

> [!IMPORTANT]
> Esta versión sigue en pruebas. Si vienes de una beta antigua, lee [las indicaciones de actualización](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/LEEME-README.txt) antes de usar los guardados. Para volver atrás conserva también el progreso nuevo y restaura la copia de la versión anterior.

## Una vuelta por Archivos

- **Portadas preparadas al avanzar.** Si llegas a una imagen que ya se estaba leyendo, el menú continúa el trabajo. Una carátula en memoria puede aparecer al instante. El menú espera medio segundo antes de pedir a la tarjeta una nueva portada al desplazarte rápido. Pasar por una subcarpeta como `saves` conserva la caché del listado.
- **Sinopsis de EmulationStation y Skraper.** Deja `gamelist.xml` junto a las ROM. Si el XML dice `Juego.zip` y en la tarjeta tienes `Juego.nes`, se reconoce la coincidencia por nombre cuando es inequívoca. Las extensiones nativas tienen prioridad. El primer acceso puede tardar mientras se crea el índice. La siguiente sesión lo recupera de `/menu/cache/gamelists/` si sigue siendo válido.
- **Tus carpetas de siempre.** Se admiten `media/boxes`, `media/images`, `media/wheels`, mezclas, capturas, marquesinas y miniaturas de Libretro. `Named_Boxarts` corresponde a Portada, `Named_Snaps` a Captura, `Named_Logos` a Wheel y `Named_Titles` a Marquesina. Solo aparecen las categorías detectadas. Los directorios de vídeo se reconocen para uso futuro.
- **Conversión local.** Abre `Tools/LNR-Cover-Converter/LNR-Caratulas.html` en el PC para preparar las portadas en `.lnra` CI8. Si eliges sustituir los PNG, activa también la copia en `media.png` para conservarlos. Ambas casillas vienen desactivadas.

| Memoria total de la consola | Índices recientes en RAM | Presupuesto para índices | Portadas CI8 en caché |
| --- | ---: | ---: | ---: |
| Jumper Pak · 4 MB | Hasta 6 | 32 KiB | Hasta 4 |
| Expansion Pak · 8 MB | Hasta 12 | 64 KiB | Hasta 16 |

Son máximos que dependen del espacio libre y del formato de la imagen. Se guardan en la microSD las posiciones del texto en el XML. Las carátulas recientes se mantienen en RAM.

<p align="center">
  <img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v2.0.0-beta.26/docs/v2.0.0-beta.26/pack/Docs/Screenshots/archivos-4m.png" alt="Vista de Archivos con Jumper Pak" width="48%">
  <img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v2.0.0-beta.26/docs/v2.0.0-beta.26/pack/Docs/Screenshots/29-IGR-Ampliacion-C-izquierda.png" alt="Ampliación de una captura de guardado desde el IGR" width="48%">
</p>

*Vistas de referencia generadas en PC. La galería completa se abre desde `Docs/Galeria.html`.*

## Galerías y partidas

- **L y R** recorren las pestañas. Al parar medio segundo se abre la elegida. Pulsa **A** para entrar ya o **B** para cancelar. Si has borrado juegos desde el PC, usa **Refrescar juegos** en Ajustes → Sistema y créditos → Mantenimiento.
- **Saves** permite ampliar la captura manteniendo **C izquierda**. En la ficha de un juego con estados guardados, pulsa **C arriba** para abrir el gestor. **A** carga y **START** solicita borrar. Confirma la eliminación con **A** o **START**.
- **Dentro del juego**, en Estados del IGR, mantén **C izquierda** para ver la captura ampliada o pulsa **C derecha** para pedir el borrado. Las ranuras se gestionan por juego para controlar el espacio que ocupan. Cada una reserva unos 8,02 MiB.

El menú en partida y los estados requieren **Expansion Pak de 8 MB**, un título compatible y activación para ese juego. Conserva también tus partidas normales.

## Documentación y código

El FULL contiene el manual de 112 páginas, la guía rápida de 14, una galería sin conexión con 58 vistas, conversores, ejemplos y licencias. No incluye juegos ni emuladores.

[Pruebas y comprobaciones](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/PRUEBAS.txt) · [Sumas SHA-256](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/SHA256SUMS.txt) · [Fuentes completas para compilar](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v2.0.0-beta.26/N64ever-LNR-v2.0.0-beta.26-source.tar.gz) · [Historial](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v2.0.0-beta.26/docs/v2.0.0-beta.26/pack/Docs/CHANGELOG.txt)

Para reproducir el menú usa el archivo **-source.tar.gz** de esta publicación y sigue `BUILD-SOURCE.txt`. Los archivos automáticos de GitHub omiten recursos de compilación. Software bajo GNU AGPL v3. Créditos y procedencia de los recursos en `Licenses`.

Si algo se atasca, [cuéntanos cómo repetirlo](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues) indicando el Pak, el formato de la imagen, el sistema de archivos y si tenías música activada. ¡Gracias por seguir probando cada paso en la consola!

**PaPer-DJ · LaNaveRETRO**
