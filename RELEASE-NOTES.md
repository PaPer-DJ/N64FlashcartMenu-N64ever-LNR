## N64ever-LNR · Vídeo y botones L/R

**[⬇ Descargar el menú FULL para SummerCart64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-FULL-SC64.zip)** · [Guía con 28 capturas](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.2/GUIA-1.3.1-beta.2.md) · [Estable v1.3.0](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0)

**Beta pública para probar en consola con Jumper Pak y Expansion Pak.** Si te molesta el parpadeo de las letras, prueba primero el **entrelazado suavizado**. Si prefieres una imagen sin alternancia de campos, prueba **progresivo** y compara el detalle de las carátulas.

| Salida de vídeo | Confirmación |
| --- | --- |
| ![Modos disponibles en una consola NTSC](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.3.1-beta.2/screenshots/v1.3.1-beta.2/ntsc.png) | ![Prueba de cinco segundos](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.3.1-beta.2/screenshots/v1.3.1-beta.2/prueba.png) |

### Cómo probarla

1. Apaga la consola y guarda una copia del menú anterior, la carpeta `menu` y tus partidas. Copia solo `sc64menu.n64` a la raíz de la microSD.
2. Pulsa **Z** sobre un juego y abre **Ajustes → Pantalla y tema → Salida de vídeo**. Una instalación limpia arranca en entrelazado original. Se conservan las preferencias anteriores.
3. Pulsa **A** para probar otro modo. **Pulsa START una vez antes de que pasen cinco segundos** para guardarlo. B, Z o el final de la cuenta atrás recuperan el ajuste anterior. Si la imagen desaparece, espera sin pulsar nada.

| Sistema | Original o suavizado | Progresivo |
| --- | --- | --- |
| NTSC / PAL-M · 60 Hz | 480i | 240p |
| PAL · 50 Hz | 576i | 288p |
| PAL con Forzar PAL60 · 60 Hz | 480i | 240p |

**Forzar PAL60** se encuentra ahora en Salida de vídeo y solo aparece en consolas PAL. El cambio se limita al menú. Los juegos y emuladores controlan su propia señal.

### Los botones de las pestañas

L y R usan iconos de alto contraste independientes de la fuente en Favoritos, bibliotecas, Archivos y Ajustes. Se conservan las 15 carátulas y los cuatro temas.

| Favoritos · Modern · Classic | Archivos · Retrowave · Atkinson |
| --- | --- |
| ![Galería 5 × 3 y nuevos botones](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.3.1-beta.2/screenshots/v1.3.1-beta.2/Modern-Favoritos-classic.png) | ![Explorador con los mismos botones](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.3.1-beta.2/screenshots/v1.3.1-beta.2/Retrowave-Archivos-atkinson.png) |

*Capturas generadas en PC con el código del menú y datos de prueba. La calidad de la señal, el parpadeo y el tiempo de sincronización están pendientes de pruebas en consola.*

Se mantienen [las mejoras de la beta.1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.2/GUIA-1.3.1-beta.1.md) y el guardado en `/menu/config-lnr.ini`. El [conversor Windows x64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-Conversor-Windows-x64.zip) viene en el FULL y también se puede descargar por separado.

## English

[Download FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-FULL-SC64.zip) · [Illustrated guide and 4/8 MB checklist](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.2/GUIA-1.3.1-beta.2.md#english) · [Complete buildable source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-source.tar.gz)

Power off, back up your previous menu and saves, then copy only `sc64menu.n64` to the microSD root. Go to **Settings → Screen and theme → Video output**. Original interlaced remains the fresh-install default. Smoothing blends adjacent lines to reduce flicker. Progressive offers 240p at 60 Hz or 288p on PAL at 50 Hz. The PAL-only frequency switch moved here. Games and emulators choose their own output.

Press **A** to test a different setting and **START once within five seconds** to save. B, Z or timeout restores the previous signal. If the screen goes blank, let the timer expire. New L/R icons work with both fonts and all four themes. Images are PC renders before video processing. Console testing is pending for both Paks.

**sc64menu.n64 · 45,842,432 bytes · SHA-256**

`1396574bba16e6f747287c1a5ef677cb6c783797f76b2fc91d25de1beb5f8ce9`
