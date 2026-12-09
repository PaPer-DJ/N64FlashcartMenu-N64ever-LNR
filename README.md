# N64ever-LNR — LaNaveRETRO

**v0.1.1-beta.1 · First public beta / Primera beta pública · SummerCart64 FULL**

[Download / Descargar — GitHub Releases](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases) · [Changelog](CHANGELOG.md) · [Build history](BUILD-VERSIONS.md) · [Artwork & credits](ARTWORK.md)

<img src="screenshots/1.png" alt="Gallery" width="320"> <img src="screenshots/2.png" alt="Gallery" width="320"> <img src="screenshots/3.png" alt="Gallery" width="320">

## ¿Por qué este fork?

Me encanta la propuesta visual de N64ever, pero tras probar distintas versiones y forks en mi Nintendo 64 original con SummerCart64, no terminaba de encontrar la fluidez que buscaba al navegar por una colección grande con carátulas integradas. Las recargas de imágenes, los accesos constantes a la microSD y los problemas de memoria motivaron la creación de N64ever-LNR. Mi objetivo es mantener la esencia del proyecto original, optimizar su funcionamiento en hardware real y devolver esas mejoras a la comunidad.

N64ever-LNR conserva el trabajo de los autores originales y añade una gestión más eficiente de memoria, imágenes y accesos al almacenamiento.

## Why this fork?

After trying multiple N64ever versions and forks on my original Nintendo 64 with SummerCart64, I wanted a smoother cover-art experience with fewer repeated loads and SD-card accesses. N64ever-LNR preserves the original gallery and artwork quality while optimizing memory and caching for real hardware, and shares those improvements with the community.

## First public beta

| Feature | N64ever-LNR FULL |
|---|---|
| Target | SummerCart64 |
| Integrated artwork | 3,160 images (not 3,160 distinct games) |
| Cover cache | Up to 48 with Expansion Pak, up to 8 without, subject to available RAM |
| Display | Original 640 × 480, 16-bit |
| Artwork compression | Original Shrinkler (level 3) |
| Tested hardware | Original Japanese N64, SummerCart64, 8 MiB Expansion Pak |
| Release status | Beta; further hardware testing welcome |

Highlights: recoverable integrated-sprite allocation failures, viewport-first cover scheduling, no unbounded idle eviction/reload loop, fewer SD INI reads, distance/recency-aware eviction, retained Favorites cache on empty + Library, and restored cursor/scroll. In the author's alpha.3 hardware test, navigation was fast, previously cached covers were reused and loading became necessary mainly when moving beyond several cached pages. No measured FPS claim.

## Install / Instalar

1. Download the FULL ZIP from [Releases](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases).
2. Back up your existing `sc64menu.n64`, `menu/` directory and save files.
3. Extract the ZIP and copy `sc64menu.n64` to the root of the SummerCart64 microSD.
4. Power on. Included covers need no separate SD artwork pack.

La variante FULL está diseñada para SummerCart64. Se recomienda Expansion Pak. No utilices el binario FULL en EverDrive-64 X-series; su gran tamaño puede impedir el arranque. La compatibilidad con otros cartuchos y sistemas de 4 MiB aún no está validada.

## Development and source

- [Release notes (ES/EN)](RELEASE-NOTES.md)
- [Complete LNR alpha-to-beta changelog](CHANGELOG.md)
- [Build history and hardware evidence](BUILD-VERSIONS.md)
- [Original N64ever documentation](README-N64ever.md) and [N64FlashcartMenu documentation](README-upstream.md)
- [Artwork provenance and third-party credits](ARTWORK.md)
- [Automated builds](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions) and [issue tracker](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/issues)

This beta is based on the hardware-tested alpha.3 application code (`df013f6`). The public build uses the pinned upstream and SDK revisions and artwork inputs described in the source manifest. GitHub Actions builds and packages the corresponding source archive with submodules and imported artwork. See [ARTWORK.md](ARTWORK.md) for reproduction commands.

## Credits

Original [N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) by NetworkFusion, Polprzewodnikowy and contributors (V0.3.2); N64ever by Bjerreman and contributors; base fork [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork); artwork input [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2); LNR optimization and hardware testing by PaPer-DJ / LaNaveRETRO (2026). Thanks to the libdragon community and all contributors.

Software is licensed under GNU AGPL-3.0 ([LICENSE.md](LICENSE.md), [NOTICE](NOTICE)). Artwork and other third-party materials retain their respective rights and licenses; see [ARTWORK.md](ARTWORK.md) and the original documentation. No commercial game ROMs are distributed. This beta is provided without warranty.
