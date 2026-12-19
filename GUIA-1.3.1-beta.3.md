# N64ever-LNR · Mover y cancelar en Favoritos

**v1.3.1-beta.3 · SummerCart64 FULL · 19 de diciembre de 2026**

[Descargar la beta](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.3/N64ever-LNR-v1.3.1-beta.3-FULL-SC64.zip) · [English](#english) · [Vídeo y botones L/R](GUIA-1.3.1-beta.2.md) · [Bibliotecas, archivos y CRT](GUIA-1.3.1-beta.1.md) · [Estable v1.3.0](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.3.0)

¿Has cogido una carátula sin querer? **Pulsa B otra vez**. Si la habías movido varias filas, vuelves al juego que cogiste, en su sitio y con la lista en el mismo orden.

## Mover un juego

1. En **Favoritos**, con orden manual, sitúate sobre la carátula y pulsa **B** una vez. En la barra inferior, *Mover* cambia a *Cancelar*. El marco de la caja cambia de color.
2. Desplázala con la cruceta. Las demás carátulas hacen hueco para mostrar cómo quedaría la colección.
3. Pulsa **A** o **START** para colocarla y guardar. La **S roja** representa START. Para descartar el cambio, pulsa **B**.

| Acción | Resultado |
| --- | --- |
| B y otra vez B | Sales del movimiento sin cambiar el orden. |
| B, desplazar y B | Recuperas la posición de partida, la selección y la fila visible. |
| B, desplazar y A o START | Se guarda la nueva posición. Puedes comprobarla al reiniciar. |
| Mantener R mientras mueves | Quitas el título de Favoritos y conservas la ROM. B no deshace esa operación. |

Si falla la escritura en la tarjeta, se mantiene la vista previa. Puedes volver a pulsar A o START para reintentar o B para recuperar el orden anterior. Durante el arrastre, la carga de carátulas no guarda un orden provisional.

En una **biblioteca**, B sigue añadiendo o quitando la estrella. Con el **orden alfabético automático** activado, el movimiento manual está deshabilitado.

## La barra de controles con ambas fuentes

| Classic | Atkinson Hyperlegible |
| --- | --- |
| ![Favoritos en movimiento con la fuente Classic y B Cancelar](screenshots/v1.3.1-beta.3/Mover-classic.png) | ![Favoritos en movimiento con la fuente Atkinson y B Cancelar](screenshots/v1.3.1-beta.3/Mover-atkinson.png) |

*Vistas de referencia generadas en PC con el código de dibujo del menú. Las dos muestran el mismo juego seleccionado. Los indicadores y mandos son ejemplos.*

## Instalación y vuelta atrás

PaPer-DJ ha probado el mismo archivo en una Nintendo 64 con **Jumper Pak (4 MB)** y **Expansion Pak (8 MB)**. La publicación conserva la identificación interna `v1.3.1-b2-move.1-FULL` para mantener intacto el binario. Si ya tienes esa prueba de Favoritos, no necesitas reinstalarla.

1. Apaga la consola. Guarda el menú anterior, la carpeta `menu` y las partidas. Tu lista de favoritos está en `/menu/n64ever/favorites.ini`.
2. Descomprime el ZIP FULL en el ordenador. Copia únicamente `sc64menu.n64` a la raíz de la microSD.
3. Conserva `/menu/config-lnr.ini`. La beta mantiene tus ajustes de vídeo, incluido el entrelazado suavizado.
4. Si quieres volver a la versión anterior, apaga la consola y restaura el menú anterior. El orden que hayas confirmado se comparte entre versiones. Para recuperar un orden más antiguo, utiliza tu copia de la lista de favoritos.

## English

**[Download the public beta](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.3/N64ever-LNR-v1.3.1-beta.3-FULL-SC64.zip)** · [Video output](GUIA-1.3.1-beta.2.md#english) · [Libraries and files](GUIA-1.3.1-beta.1.md#english)

In **Favorites** with manual sorting, tap **B** to pick up a cover and use the D-pad to move it. **B** changes from *Move* to *Cancel*. Press B again to return to the original order, selection and scroll position. Press **A** or **START** to place the game and save. The red S stands for START.

If saving fails, the preview stays open. Retry with A or START, or press B to cancel. Holding R removes the game from Favorites and keeps the ROM. B cannot undo removal. In libraries, B still toggles the star. Automatic A–Z sorting disables manual moves. The two PC renders above show the Classic and Atkinson fonts.

PaPer-DJ tested this exact ROM on a Nintendo 64 with both the 4 MB Jumper Pak and the 8 MB Expansion Pak. The internal label remains `v1.3.1-b2-move.1-FULL`. Owners of that test build can skip reinstalling.

Power off, back up your previous menu, the `menu` directory and saves. Copy only `sc64menu.n64` from the FULL ZIP to the microSD root. Keep `/menu/config-lnr.ini`. To roll back, power off and restore your old menu. A saved order is shared across versions. Back up `/menu/n64ever/favorites.ini` if you also want to restore the previous order.

**sc64menu.n64 · 45,842,432 bytes · SHA-256**

`6c38056a0dbb79a5026f81e8032472330b7ea8fb295439eb07d5549c94c3b3ae`
