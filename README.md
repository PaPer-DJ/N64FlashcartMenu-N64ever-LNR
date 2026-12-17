# N64ever-LNR — LaNaveRETRO

![N64ever-LNR](https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.0.0/screenshots/N64ever-LNR.png)

**v1.0.0 · Estable / Stable · SummerCart64 FULL · Jumper Pak 4 MiB / Expansion Pak 8 MiB**

[English](#english) · **[Descargar / Download FULL SC64](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-FULL-SC64.zip)** · [Notas / Release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.0.0) · [Cambios / Changelog](CHANGELOG.md) · [Código completo / Full source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-source.tar.gz)

<img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.0.0/screenshots/1.png" alt="Gallery" width="320"> <img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.0.0/screenshots/2.png" alt="Gallery" width="320"> <img src="https://raw.githubusercontent.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/v1.0.0/screenshots/3.png" alt="Gallery" width="320">

## ¡Ya tenemos la versión 1.0 para SummerCart64!

Si venís de la beta.3, activad el salvapantallas y mantened pulsados solo **L + R durante 1,5 segundos**. Arriba y abajo veréis las cajas 3D y, por el centro, los cartuchos 3D en sentido contrario. ¡Así me gusta mucho más! El menú elige entre **722 cajas y 429 cartuchos**. Si vais justos de RAM puede repetirse alguna imagen. Con **Favorite Screensaver** y una lista de favoritos, cada fila necesita al menos una imagen 3D de su tipo entre esos juegos.

Y ya que estáis, echad un vistazo a **Extra → Menu Information**. Ahí encontraréis el nuevo logo, el enlace al fork de LaNaveRETRO y los créditos de todos los que han hecho posible el menú. Si activáis **Boot Splash**, veréis el mismo logo al encender la consola, incluso con el Jumper Pak.

**¿Por qué aparece `v0.1.1-beta.4-r1-FULL` en los créditos?** Es la compilación que probé en la consola. La he publicado tal cual como **v1.0.0 estable** para que recibáis exactamente el mismo archivo.

### La galería FULL con los 4 MB de serie de la Nintendo 64

Una de las cosas que más me gustan de N64ever es poder ir viendo las carátulas de los juegos mientras decido a qué echar una partida. Lo que me fastidiaba era bajar un par de páginas, volver hacia arriba y tener que esperar otra vez a que se cargasen las mismas carátulas. ¡Si acababa de pasar por ahí!

Así que me puse a trastear con el menú en mi Nintendo 64 japonesa y mi SummerCart64. De ahí salió **N64ever-LNR**, el fork de LaNaveRETRO. Y si me llegáis a decir entonces lo bien que acabaría funcionando con el **Jumper Pak** de toda la vida, no me lo creo.

### ¿Qué tal va en la consola?

**Con el Jumper Pak**, voy bajando de fila en fila y las carátulas ya están ahí cuando llego. Si mantengo pulsada la cruceta para irme unas cuantas páginas más abajo, sí que veo cómo van apareciendo unas antes que otras, pero cargan rapidísimo. Y en la vista de tres filas, por mucho que baje y vuelva a subir, ¡sigo teniendo las tres!

**Con el Expansion Pak**, el menú vuela, literalmente. Las carátulas cargan enseguida y va todo tan fluido que tengo la sensación de estar navegando a **60 FPS estables** en todo momento.

| | Jumper Pak · 4 MB | Expansion Pak · 8 MB |
|---|---|---|
| Al encender la consola | Muestra el logo si activáis Boot Splash. | Admite también una imagen personalizada con Custom Splash. |
| Carátulas en memoria | Hasta 32 al tamaño que veis en la galería. La selección y el zoom usan la imagen original. | Hasta 48 imágenes originales. Cuando se llena la caché, las más lejanas dejan sitio a las siguientes. |
| Al subir o bajar | Prepara una fila por encima y otra por debajo cuando hay memoria y tiempo. | Hace lo mismo y puede conservar más carátulas por si volvéis atrás. |

El número de filas depende de la vista, el tamaño de las carátulas, su orientación y los títulos. En una cuadrícula de **5 × 3** veis 15 juegos. Mientras elegís uno, el menú puede dejar preparadas otras diez carátulas. Si vais bajando, empieza por las cinco de abajo. Si cambiáis de idea y volvéis hacia arriba, cambia la prioridad al momento.

### ¿Y de dónde ha salido tanta RAM?

Una de las cosas que más me sorprendió fue descubrir que, solo para ordenar los favoritos alfabéticamente, el menú se guardaba sitio para una segunda lista de 2.048 juegos. Al ordenarlos en la propia lista hemos recuperado **96 KiB**. Y al reducir de 116 a 20 bytes los datos que la galería guarda por juego, hemos recuperado **otros 192 KiB**.

Entre estos y el resto de cambios, la parte fija del menú ocupa **casi 583 KiB menos que en la beta.2**. Es un ahorro del **34,3 %**. En una consola con 4 MB, os podéis imaginar lo bien que nos viene ese espacio para las carátulas.

Y aquí viene lo que para mí era fundamental. **Seguimos a 640 × 480 y conservamos las 3.160 imágenes originales de la versión FULL**, con la misma resolución y compresión. Hay 765 portadas frontales, además de contraportadas, cajas, cartuchos y logotipos. Todo viene integrado en el menú.

[Novedades de la versión 1.0](RELEASE-NOTES.md#español) · [Cifras de memoria y pruebas](BUILD-VERSIONS.md#stable-100)

### Cómo instalarlo en vuestro SummerCart64

1. Descargad [N64ever-LNR-v1.0.0-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-FULL-SC64.zip). Si ya tenéis la **beta.4-r1**, el archivo del menú es exactamente el mismo.
2. Apagad la consola, sacad la microSD y haced una copia de seguridad de `sc64menu.n64`, la carpeta `menu/` y vuestras partidas.
3. Descomprimid el ZIP y sustituid **solo** `sc64menu.n64` en la raíz de la tarjeta. Dejad el resto tal cual.
4. Expulsad la microSD de forma segura, ponedla en el SummerCart64 y encended la consola.

Para volver atrás, restaurad la copia del menú o descargad la [beta.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3). Esta edición FULL está pensada para SummerCart64. Por su tamaño, evitad usarla con un EverDrive-64 X-Series.

### Un par de cosas que merece la pena probar

- **Bajad varias filas y volved a subir.** Si abrís el menú con **Z**, se pausa la carga de carátulas. Al abrir una ficha con **A**, el menú lee la descripción de ese juego. Las 445 descripciones incluidas siguen ahí y vuestras fichas personalizadas tienen prioridad.
- **Dejad el mando quieto.** Antes me llegó a saltar el salvapantallas en plena navegación. Ahora, si lo configuráis a un minuto, cuenta los 60 segundos desde que dejáis de tocar el mando. Si lo tenéis activado y queréis verlo sin esperar, mantened solo **L + R durante 1,5 segundos**.

### Cómo empezó todo

En la versión LITE me faltaban muchas carátulas. Con la primera FULL ya las tenía integradas, pero me encontré con un pantallazo azul por falta de memoria incluso con el Expansion Pak. En la **alpha.1** corregimos la reserva de memoria al descomprimir las imágenes y por fin conseguí entrar en la galería.

Ahí fue cuando me fijé en el LED de la microSD. Llevaba un par de minutos sin tocar el mando, con la música desactivada, y seguía parpadeando. El menú quitaba carátulas de la memoria para volver a cargar las mismas y buscaba una y otra vez archivos de configuración que ni siquiera existían. En la **alpha.2**, con la misma consola, el LED se apagaba al cabo de unos **cuatro segundos**.

Con la **alpha.3**, que acabó siendo la primera beta pública, ya podía recorrer unas tres o cuatro páginas de mi colección con el Expansion Pak antes de ver nuevas cargas. También pude volver de la pestaña vacía `+ Library` a Favoritos y encontrarme las carátulas y el cursor donde los había dejado.

Con la **beta.2** subimos de 8 a 24 el límite de carátulas sin Expansion Pak. En la **beta.3** cambiamos qué se guarda en memoria, cuándo se carga cada imagen y qué se reutiliza al desplazarnos. Es lo que ha permitido dar este salto con el Jumper Pak.

Si la probáis en vuestra Nintendo 64, contadme [qué tal os va](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues). Me interesa especialmente saber qué Pak usáis, cuántos juegos tenéis en Favoritos y cómo responde al cambiar de dirección.

## English

**v1.0.0 is our first stable release.** From beta.3, the biggest visual change is the three-row screensaver. Hold only **L + R for 1.5 seconds** with the saver enabled and watch the 3D boxes scroll past a center row of 3D cartridges moving in the opposite direction. It draws from 722 boxes and 429 cartridges. Images may repeat on low memory. When filtering by a nonempty favorites list, each row needs eligible artwork of its own type.

**Extra → Menu Information** keeps the original credits and adds the LaNaveRETRO fork, its GitHub address and our new logo. The same logo appears on startup with **Boot Splash** enabled. A valid custom splash image takes priority on an Expansion Pak. The internal build ID is `v0.1.1-beta.4-r1-FULL` because v1.0.0 ships exactly the ROM tested on hardware.

I love browsing my Nintendo 64 collection by cover art. On my original Japanese N64 with a SummerCart64, I wanted the menu to keep up with the D-pad, even with a big collection. That’s how I ended up working on **N64ever-LNR**, the LaNaveRETRO fork of N64ever.

### How does it feel on real hardware?

What surprised me most was the **Jumper Pak**. On a stock 4 MB system I can scroll one row at a time and the covers are already there when I reach them. Hold the D-pad down and some pop in before others, but they fill in fast. Scrolling back to the top also keeps all three rows in my three-row layout.

With the **8 MB Expansion Pak**, the menu absolutely flies. Covers load almost instantly and scrolling feels like a steady **60 FPS** from start to finish.

- **4 MB** systems now support Boot Splash and can keep up to 32 covers at their on-screen size. Selection and zoom use the original image.
- **8 MB** systems respect the splash setting and keep up to 48 original images. When the cache fills up, the menu can replace distant covers to prepare the next row.
- **Both** prioritize the selected game and visible covers, then prepare a row above and a row below when time and RAM allow. In a 5 × 3 layout that can mean 15 covers on screen and another ten ready to go. Tile size, artwork orientation and captions determine how many rows fit.

### Making room for the covers

Sorting favorites in place freed **96 KiB**. Slimming down the 2,048 gallery records from 116 bytes to 20 saved **192 KiB** more. Across all changes the menu’s fixed memory footprint fell by **nearly 583 KiB (34.3%)** compared with beta.2. The display is still **640 × 480** and all **3,160 original artwork assets**, including 765 front covers, keep their original resolution and compression.

Press **Z** to open the menu and pause gallery loading. Press **A** to read the selected game’s description. The 445 built-in descriptions load on demand, with custom metadata taking priority. The one-minute screensaver now waits for 60 uninterrupted seconds of inactivity. With the saver enabled, hold only **L + R for 1.5 seconds** to start it yourself.

[Release notes](RELEASE-NOTES.md#english) · [Memory breakdown and tests](BUILD-VERSIONS.md#stable-100)

### Installation

1. Download [N64ever-LNR-v1.0.0-FULL-SC64.zip](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-FULL-SC64.zip). If you’re running **beta.4-r1**, you already have this exact menu.
2. Power off, remove the microSD card and back up `sc64menu.n64`, your `menu/` folder and your saves.
3. Extract the ZIP and replace **only** `sc64menu.n64` in the microSD root. Artwork is included.
4. Safely eject the card, reinsert it into SummerCart64 and power on. To roll back, restore your backup or download [beta.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3).

This FULL build is for SummerCart64. Its size makes it unsuitable for EverDrive-64 X-Series.

### How we got here

My LITE setup was missing covers. The first FULL build bundled them, but ran out of memory even with an Expansion Pak. Fixing how the menu allocated space for decompression got me into the gallery. Then I noticed the microSD LED was still flashing after two minutes with music off and the controller untouched.

We stopped the menu from repeatedly discarding and reloading the same covers and looking for missing settings files. The LED settled after about four seconds in my alpha.2 test. By alpha.3, which became the first public beta, I could browse three or four pages on my Expansion Pak before seeing more covers load. Returning from the empty `+ Library` tab also brought me back to the same selection with the covers still in memory.

Beta.2 raised the 4 MB cover limit from 8 to 24. Beta.3 changes how much memory each game needs and how the menu prepares the next rows. If you try it, [let me know](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues) which Pak you have, how many favorites you keep and how the gallery feels when you reverse direction.

## Código y documentación / Source and documentation

- [Release notes (ES/EN)](RELEASE-NOTES.md)
- [Historial de cambios / Changelog](CHANGELOG.md)
- [Pruebas y cifras de RAM / Tests and memory use](BUILD-VERSIONS.md)
- [Original N64ever documentation](README-N64ever.md) and [N64FlashcartMenu documentation](README-upstream.md)
- [Artwork provenance and third-party credits](ARTWORK.md)
- [Automated builds](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions) and [issue tracker](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues)

[Complete corresponding source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.0.0/N64ever-LNR-v1.0.0-source.tar.gz) includes the pinned submodules and artwork. The generic GitHub source snapshots omit those external inputs. See [ARTWORK.md](ARTWORK.md) for the standard build and the exact binary verification procedure. [Previous beta.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3) remains available.

## Créditos / Credits

Original [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by NetworkFusion, Polprzewodnikowy and contributors (V0.3.2). N64ever by Bjerreman and contributors. Base fork [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork). Artwork input [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2). [N64ever-LNR](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR) by PaPer-DJ / LaNaveRETRO (2026). Thanks to the libdragon community and all contributors.

Software is licensed under GNU AGPL-3.0 ([LICENSE.md](LICENSE.md), [NOTICE](NOTICE)). Artwork and other third-party materials retain their respective rights and licenses. See [ARTWORK.md](ARTWORK.md) and the original documentation. No commercial game ROMs are distributed. This software is provided without warranty.
