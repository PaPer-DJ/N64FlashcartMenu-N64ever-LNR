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

| v0.1.1-beta.1 | FULL | Release merge commit (same application code as alpha.3) | [GitHub Releases](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases) | First public pre-release; runtime behavior inherited from hardware-tested alpha.3; beta build itself pending CI and further hardware testing. |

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
- CI artifacts have finite retention (90 days for new builds, subject to repository policy). This history does not create permanent Git tags or releases. Artwork rights must be checked before public redistribution.

## Current development

`experimental/full-memory-fix` contains the allocation safety fixes and a bounded viewport-first cover scheduler, with a cached per-game grid override (including absent INI files). The alpha.2 build deliberately preserves all 3160 images, compression settings and display resolution. It is the current hardware-tested performance baseline; no individual optimization has been isolated in a separate hardware test. The alpha.3 experiment retains the alpha.2 strict-priority and aligned-memory guards, increases the ceiling to 48 with Expansion Pak (8 without), preserves completed Favorites artwork and INI results on the empty + Library tab, and restores cursor/scroll when Favorites identity matches. Real pinned libraries still use isolated-by-flush slot caches; changing the underlying favorites or art settings invalidates parked data. The main branch now carries the first beta release source with identical application code to alpha.3; the experimental branch retains the alpha.3 checkpoint. Historical baseline workflows remain pinned to their original source.
