# N64ever-LNR build history

LNR version numbers are independent of upstream N64ever's build number. LITE and FULL are build variants, not different source versions. A successful CI build is not equivalent to a hardware-validated release.

## Baselines and experimental builds

| LNR version | Variant | Source commit | CI build | Hardware status |
|---|---|---|---|---|
| v0.1.0 | LITE | `ca63e0d` | [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48115093768) | Boot and menu operation confirmed by owner on original Japanese N64 / SummerCart64 |
| v0.1.0 | FULL | `ca63e0d` | [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48119248882) | Failed on hardware with out-of-memory assertion while loading baked box art |
| v0.1.1-alpha.1 | FULL | `198abdc` | [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48124095041) | Boot confirmed without OOM assertion; persistent SD activity and slow Favorites navigation on 8 MiB N64 |
| v0.1.1-alpha.2 | FULL | `f37ae26` | [Build #3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48130254883) | Hardware test confirmed by owner: smooth Favorites navigation; SD activity LED settles after approximately four seconds on original Japanese N64 / SummerCart64 / 8 MiB Expansion Pak. Full regression testing remains pending. |
| v0.1.1-alpha.3 | FULL | `df013f6` | [Build #4](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48208314916) | Hardware test confirmed by owner: responsive navigation; recently resident covers reused when scrolling back and returning from other screen; new loads mainly beyond ~3–4 pages in tested layout. |
| v0.1.1-beta.1 | FULL | `5f15812` | [Published release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.1) · [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48317672493) | CI and publication successful; runtime code identical to tested alpha.3; wider hardware validation pending. |
| v0.1.1-beta.2 | FULL | `212cb6b` | [Published release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2) · [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48362498696) | 24/48 cover ceilings, unified 128 KiB preflight. Revised publication verified; 4 MiB hardware test pending. |
| v0.1.1-beta.3 | FULL | Experimental screensaver branch | [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/workflows/build-n64ever-screensaver-beta3.yml) | Input/shortcut, ROM-only catalog, shared cover budget, synchronized reclamation and bounded retry; hardware test pending. |

The first three artifacts predate this naming convention. Their LNR version assignments above are retrospective; the original binary and artifact names have not been changed.

## Versioning convention

- Use semantic versioning: `vMAJOR.MINOR.PATCH`. Before v1.0.0, incompatible changes may occur.
- Use `-alpha.N`, `-beta.N`, and `-rc.N` for pre-releases. Increment the pre-release counter for each new experimental code revision; promote to a non-prerelease version only after validation on hardware.
- Keep LITE (SD artwork) and FULL (baked artwork, SummerCart64) separate.
- Set `LNR_VERSION` in the workflow when changing the version. Each artifact is named `N64ever-LNR-vX.Y.Z[-prerelease]-VARIANT-bRUN-aATTEMPT.zip`.
- The build number and attempt distinguish rebuilds. The archive contains `VERSION.txt`, `SOURCE_COMMIT.txt`, `SHA256SUMS.txt` and the original software license and notices.
- The menu's existing build field receives the LNR version, variant and run number through the Makefile's `MENU_VERSION` parameter, without changing source files.
- Keep the executable name `sc64menu.n64` unchanged for SummerCart64 boot.
- Baseline workflows are manual and pinned to upstream revision `ca63e0d67dfe321c69fb3119792436aa60420eed`; the experimental workflow compiles its branch revision.
- CI artifacts have finite retention (90 days, subject to repository policy). Public beta releases have permanent GitHub tags and release assets. Artwork rights must be checked before public redistribution.

## Current development

`experimental/full-memory-fix` contains the allocation safety fixes and a bounded viewport-first cover scheduler, with a cached per-game grid override (including absent INI files). The alpha.2 build deliberately preserves all 3160 images, compression settings and display resolution. It is the current hardware-tested performance baseline; no individual optimization has been isolated in a separate hardware test. The alpha.3 experiment retains the alpha.2 strict-priority and aligned-memory guards, increases the ceiling to 48 with Expansion Pak (8 without), preserves completed Favorites artwork and INI results on the empty + Library tab, and restores cursor/scroll when Favorites identity matches. Real pinned libraries still use isolated-by-flush slot caches; changing the underlying favorites or art settings invalidates parked data. The first public beta carries the hardware-tested alpha.3 application source; the experimental branch retains the alpha.3 checkpoint. Beta.2 changes only the 4 MiB gallery cache ceiling and documentation/publication configuration; its revised build retains the original 128 KiB memory probe for both RAM sizes. The 4 MiB ceiling is experimental; 8 MiB behavior remains unchanged. Historical baseline workflows remain pinned to their original source.

Beta.3 is developed in `experimental/screensaver-beta3`; the public beta.2 remains unchanged until testing is complete.
