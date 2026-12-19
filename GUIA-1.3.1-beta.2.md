# N64ever-LNR · Vídeo y botones L/R

**v1.3.1-beta.2 · SummerCart64 · 19 de diciembre de 2026**

[Descargar FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-FULL-SC64.zip) · [English](#english) · [Versión estable](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0) · [Bibliotecas, archivos, CRT y carga](GUIA-1.3.1-beta.1.md)

Si las letras finas parecen vibrar en tu tele, empieza por **Entrelazado suavizado**. Compara el borde de una pestaña, la R de la derecha y el texto de un título largo. Después prueba **Progresivo** y compara el detalle que conservan las carátulas. La galería sigue mostrando 5 × 3.

> Las capturas de esta guía salen del código de dibujo del menú ejecutado en PC. Los mandos, la memoria y las selecciones son ejemplos. Las imágenes muestran el contenido de la pantalla antes de la salida de vídeo. Para juzgar el parpadeo, el filtrado o el tiempo de sincronización hace falta una consola y una pantalla reales.

## Prueba de cinco segundos

1. Con la N64 apagada, guarda una copia de tu `sc64menu.n64`, la carpeta `menu` y las partidas. Del ZIP FULL copia únicamente `sc64menu.n64` a la raíz de la microSD. El mismo archivo sirve para 4 y 8 MB.
2. Pulsa **Z** sobre un juego de la galería. Con **L/R** entra en **Ajustes → Pantalla y tema → Salida de vídeo**. Arriba verás la señal actual. La opción guardada lleva la marca **En uso**.
3. Elige otro modo con la cruceta y pulsa **A**. Empieza una cuenta atrás de cinco segundos. **Pulsa START una vez** si ves bien la imagen y quieres conservar el cambio. Volver a pulsar A no lo confirma.
4. Si pierdes la imagen, **deja el mando quieto**. Al agotarse el tiempo vuelve la señal anterior. **B** o **Z** cancelan de inmediato. El escalador puede tardar un poco más en recuperar la imagen. Si el guardado falla, el menú restaura el modo anterior y avisa.

| 1 · Ajustes | 2 · Pantalla y tema |
| --- | --- |
| ![Ajustes con los nuevos botones L y R](screenshots/v1.3.1-beta.2/ajustes.png) | ![Salida de vídeo junto a Calibración CRT](screenshots/v1.3.1-beta.2/pantalla.png) |
| **3 · Selección en NTSC** | **4 · Prueba del suavizado** |
| ![480i en uso y suavizado seleccionado](screenshots/v1.3.1-beta.2/ntsc.png) | ![Prueba de entrelazado suavizado](screenshots/v1.3.1-beta.2/suavizado.png) |
| **5 · Confirmación de 240p** | **6 · Progresivo guardado** |
| ![START guarda, B recupera el modo anterior](screenshots/v1.3.1-beta.2/prueba.png) | ![240p en uso en una consola NTSC](screenshots/v1.3.1-beta.2/progresivo.png) |

## Qué señal probar

| Consola y salida | Entrelazado original | Entrelazado suavizado | Progresivo |
| --- | --- | --- | --- |
| NTSC, incluida Japón, o PAL-M · 60 Hz | 480i | 480i | 240p |
| PAL · 50 Hz | 576i | 576i | 288p |
| PAL con Forzar PAL60 · 60 Hz | 480i | 480i | 240p |

- **Original** conserva el detalle vertical y es el ajuste de una instalación limpia. Los ajustes de vídeo existentes se respetan.
- **Suavizado** mezcla líneas vecinas mediante la interfaz de vídeo de la N64. Puede reducir el parpadeo a costa de ablandar los contornos.
- **Progresivo** evita alternar campos. Hay menos detalle vertical en la salida. Los controles, el número de carátulas y el espacio disponible son los mismos.
- **Forzar PAL60** se ha trasladado desde *Sistema y créditos*. Aparece solo en consolas PAL. Cambia la frecuencia conservando el modo elegido y también exige START. En la tabla, los Hz describen el barrido de la señal. El contador de FPS mide lo que dibuja el menú.
- El menú dibuja a 640 × 480 en los tres modos. Una N64 japonesa con un mod RGB convencional sigue utilizando la fila NTSC. La beta no ofrece 480p, 288p a 60 Hz ni 576i a 60 Hz. La compatibilidad con vídeo compuesto, S-Video o RGB depende de la cadena de vídeo y la pantalla.
- El ajuste se recupera al volver a arrancar **el menú**. Cada juego o emulador, incluido Neon64, puede programar su propia salida. La calibración CRT permanece en su sección.

| PAL a 50 Hz | Prueba del cambio a 60 Hz |
| --- | --- |
| ![288p y selector PAL60 en una consola PAL](screenshots/v1.3.1-beta.2/pal.png) | ![Cuenta atrás al probar PAL60](screenshots/v1.3.1-beta.2/prueba-pal.png) |
| **PAL60 confirmado** | **Sistema y créditos** |
| ![240p en uso al seleccionar PAL60](screenshots/v1.3.1-beta.2/pal60.png) | ![Sistema tras trasladar la opción PAL60](screenshots/v1.3.1-beta.2/sistema.png) |

## L y R con las dos fuentes

Los dos botones usan dibujos de 16 × 16 píxeles sobre fondo claro. La forma de la R se mantiene al cambiar de fuente, tanto en las pestañas principales como en Ajustes. Abre cada captura a tamaño completo para comparar los trazos.

| Tema y pantalla | Classic | Atkinson Hyperlegible |
| --- | --- | --- |
| Modern · Favoritos | ![Modern con Classic](screenshots/v1.3.1-beta.2/Modern-Favoritos-classic.png) | ![Modern con Atkinson](screenshots/v1.3.1-beta.2/Modern-Favoritos-atkinson.png) |
| Classic · Favoritos | ![Classic con Classic](screenshots/v1.3.1-beta.2/Classic-Favoritos-4M-classic.png) | ![Classic con Atkinson](screenshots/v1.3.1-beta.2/Classic-Favoritos-4M-atkinson.png) |
| Premium · Archivos | ![Premium con Classic](screenshots/v1.3.1-beta.2/Premium-Archivos-4M-classic.png) | ![Premium con Atkinson](screenshots/v1.3.1-beta.2/Premium-Archivos-4M-atkinson.png) |
| Retrowave · Archivos | ![Retrowave con Classic](screenshots/v1.3.1-beta.2/Retrowave-Archivos-classic.png) | ![Retrowave con Atkinson](screenshots/v1.3.1-beta.2/Retrowave-Archivos-atkinson.png) |

## Pruebas en Nintendo 64

Apaga la consola antes de cambiar de Pak. Repite el recorrido con cada uno. Si detectas un fallo, indica región, cable, pantalla o escalador, modo anterior, modo elegido y cuánto tarda en reaparecer la imagen.

| Comprobación | Jumper Pak · 4 MB | Expansion Pak · 8 MB |
| --- | :---: | :---: |
| Probar suavizado, cancelar con B y comprobar el modo anterior | ☐ | ☐ |
| Probar progresivo sin tocar el mando y esperar la vuelta automática | ☐ | ☐ |
| Repetir, confirmar con START y comprobar el modo tras reiniciar | ☐ | ☐ |
| Comparar L/R, títulos y bordes con las dos fuentes y los cuatro temas | ☐ | ☐ |
| Recorrer rápido 5 × 3 con carátulas JAP, música y FPS activos | ☐ | ☐ |
| Probar Archivos, calibración CRT, salvapantallas y carga de juego | ☐ | ☐ |
| Solo en PAL, probar 50 ↔ 60 Hz con y sin confirmación | ☐ | ☐ |

## Recuperar la imagen tras cambiar de pantalla

Si el modo que ya guardaste no se ve en otra pantalla, apaga la N64. Guarda una copia de `/menu/config-lnr.ini` y edita estas tres claves dentro de su sección `[menu]`. Conserva todas las demás líneas.

```ini
force_progressive_scan = false
smooth_interlaced = false
pal60 = false
```

Para volver a la versión anterior, restaura también su `sc64menu.n64` con la consola apagada. La beta.1 usa `config-lnr.ini` y la estable v1.3.0 usa `config.ini`. Favoritos, historial y bibliotecas se comparten. El conversor de audio sigue incluido y disponible [por separado](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-Conversor-Windows-x64.zip).

## English

**Public test build · one FULL ROM for both memory configurations**

[Download FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-FULL-SC64.zip) · [Previous features](GUIA-1.3.1-beta.1.md#english) · [Stable v1.3.0](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0)

With power off, back up your previous menu, the `menu` directory and saves. Copy only `sc64menu.n64` from the FULL ZIP to the root of your microSD. Press **Z** on a game and use **L/R** to reach **Settings → Screen and theme → Video output**.

Select a different mode with the D-pad and press **A**. Press **START once within five seconds** to save. A second press of A cannot confirm. **B** or **Z** immediately restores the previous signal. If the screen goes blank, leave the controller alone and let the timer expire. A video converter may need additional time to regain sync. The menu restores the last mode if writing the settings fails.

| Settings | Screen and theme |
| --- | --- |
| ![Settings and L/R icons](screenshots/v1.3.1-beta.2/ajustes-en.png) | ![Video output entry](screenshots/v1.3.1-beta.2/pantalla-en.png) |
| **NTSC choices** | **Smoothing trial** |
| ![480i and 240p](screenshots/v1.3.1-beta.2/ntsc-en.png) | ![Testing smoothed 480i](screenshots/v1.3.1-beta.2/suavizado-en.png) |
| **Confirm 240p** | **Saved mode** |
| ![Five-second confirmation](screenshots/v1.3.1-beta.2/prueba-en.png) | ![240p active](screenshots/v1.3.1-beta.2/progresivo-en.png) |

| TV system | Original interlaced | Smoothed interlaced | Progressive |
| --- | --- | --- | --- |
| NTSC including Japan, or PAL-M · 60 Hz | 480i | 480i | 240p |
| PAL · 50 Hz | 576i | 576i | 288p |
| PAL with Force PAL60 · 60 Hz | 480i | 480i | 240p |

**Original** provides the most vertical detail and is the fresh-install default. **Smoothed** blends adjacent rows in the N64 Video Interface to reduce flicker, which can soften edges. **Progressive** removes field alternation and reduces vertical detail. The layout remains 640 × 480 with the same 5 × 3 grid. Display refresh and the menu FPS counter measure different things.

**Force PAL60** moved from System to Video output. Only PAL consoles show this switch. It keeps the selected mode and requires its own confirmation. RGB modifications do not change the NTSC menu choices. This build excludes 480p and 60 Hz variants of 288p and 576i. Each game or emulator controls its own output after launch.

| PAL at 50 Hz | Testing PAL60 |
| --- | --- |
| ![PAL progressive](screenshots/v1.3.1-beta.2/pal-en.png) | ![PAL60 countdown](screenshots/v1.3.1-beta.2/prueba-pal-en.png) |
| **PAL60 active** | **System after the move** |
| ![PAL60 at 240p](screenshots/v1.3.1-beta.2/pal60-en.png) | ![System options](screenshots/v1.3.1-beta.2/sistema-en.png) |

The [four-theme comparison](#l-y-r-con-las-dos-fuentes) shows the same 16 × 16 L/R symbols with both fonts. These PC renders use the menu drawing code and simulated inputs. They show the interface before video processing. Check flicker, sync time and image quality on actual hardware.

**Test twice**, once with the 4 MB Jumper Pak and once with the 8 MB Expansion Pak. Turn the console off before swapping Paks. Try cancellation, timeout, saving and rebooting. Check both fonts, all themes, JAP covers, fast scrolling with music, the file browser, CRT calibration, screensaver and game launch. On PAL, test both directions of the frequency switch. Report the region, cable, display or scaler, previous mode, new mode and time to sync.

**Recovery** · If a saved mode fails on a different display, power off, back up `/menu/config-lnr.ini` and set `force_progressive_scan`, `smooth_interlaced` and `pal60` to `false` under `[menu]`. Keep other settings. Restore your previous `sc64menu.n64` to roll back. Beta.1 reads `config-lnr.ini` and stable v1.3.0 reads `config.ini`. Favorites, history and libraries remain shared.

**sc64menu.n64 · SHA-256**

`1396574bba16e6f747287c1a5ef677cb6c783797f76b2fc91d25de1beb5f8ce9`
