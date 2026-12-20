# Artwork, source provenance and licenses

N64ever-LNR is a software fork under GNU AGPL-3.0. See [LICENSE.md](LICENSE.md), [NOTICE](NOTICE), [README-N64ever.md](README-N64ever.md), and the upstream [credits and third-party licenses](README-upstream.md).

## Pinned inputs

| Component | Origin | Revision |
|---|---|---|
| N64FlashcartMenu base | [Polprzewodnikowy/N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) | V0.3.2 |
| N64ever upstream fork | [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork) | `ca63e0d67dfe321c69fb3119792436aa60420eed` |
| Artwork input | [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2) | `9d3e9d9ddec2ed9e405bcfae30a679f1bb821609` (v2.0) |
| SDK | [libdragon](https://github.com/DragonMinded/libdragon) | `5cb976aab11eb30622c33b112c120a1107eedb5e` |
| Historical alpha baseline | [alpha.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/df013f6f00b889c75f84b99160278418fc30ece4) | `df013f6f00b889c75f84b99160278418fc30ece4` |

The v1.5.2 FULL release retains 2,759 of the 3,160 PNG images from `assets/images/boxart/` of the pinned artwork repository. The 401 box backs are omitted from this source package and excluded from the build. The retained set contains 765 fronts, 722 3D boxes, 428 front cartridges, 429 3D cartridges and 415 logos. It builds RGBA16 sprites with the original level-3 compression and cart3d dithering, without quality reductions. The corresponding source archive includes these imported input files, original notices, checked-out submodule sources, and the build scripts. The source manifest records the release commit and submodule revisions. No commercial game ROMs are included.

The project software license does not establish a separate redistribution license for third-party cover images, trademarks or logos. The artwork supplier's repository is publicly accessible and has the original software notice, but separate artwork-specific permissions have not been independently established. All marks and artwork remain subject to the rights of their respective owners. No endorsement or ownership is implied. Rights holders can contact the maintainers through the repository.

## Fonts

Classic uses Firple Bold by negset. Atkinson uses an adaptation of Atkinson Hyperlegible Bold (Copyright 2020 Braille Institute of America, Inc.) with 59 additional glyphs from Firple, including menu symbols. The adapted font has the family name LNR Access. See the [Firple license](assets/fonts/Firple-LICENSE.txt), [Atkinson license](assets/fonts/Atkinson-LICENSE.txt) and [NOTICE](NOTICE). Both licenses are also included under `license/assets/fonts/` in the v1.5.2 SC64 ZIP.

The source tree contains the original [Google Fonts Atkinson file](https://github.com/google/fonts/tree/main/ofl/atkinsonhyperlegible) (Git blob `ca3f613847de62b8da83d2dab500ec391c8fe477`), the original Firple, the derived TTF and `assets/fonts/menu-latin.txt`. To regenerate the adaptation, use fontTools 4.61.1 and `python3 tools/build_menu_font.py`. Normal builds use the prepared TTF. The optional full Classic is the unmodified Firple-Bold.font64 asset from the v1.1.0 menu. The release checks its SHA-256 before packaging it as `Opcional/Classic-JP.font64`.

<a name="reproduce-v152"></a>
## Reproduce v1.5.2 stable

Extract the [complete source for v1.5.2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.2/N64ever-LNR-v1.5.2-source.tar.gz), which includes the dependencies and frozen artwork. GitHub’s automatic archives omit those inputs. Use a fresh Linux x86-64 build environment with Make, a C/C++ toolchain, dpkg-deb, Python 3 and the build dependencies listed below. Use the [libdragon MIPS64 toolchain](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) with SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. The download can change over time. The script checks the exact digest.

From the extracted directory, run the following command. The optional second argument is a path to the v1.4.0 stable `sc64menu.n64` to compare embedded resources.

```sh
bash tests/reproduce_152.sh /path/to/toolchain.deb
sha256sum /tmp/lnr-152/srcbase/output/sc64menu.n64
```

Expected SHA-256 is `0d3d0f0050eb2d407f730069757659591441d8c2dc022a2589ecb08955d2a374`. The script uses fixed build paths and a fixed timestamp for reproducibility. Use an environment where `/tmp/lnr-152` and `/tmp/lnr-152-sdk` do not yet exist. See [measurements](BUILD-VERSIONS.md#stable-152) and [release automation](.github/workflows/release-n64ever-stable.yml).

## Reproduce v1.5.0-beta.3

Extract the [complete beta source package](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.5.0-beta.3/N64ever-LNR-v1.5.0-beta.3-source.tar.gz). Use the toolchain linked in the v1.4.0 instructions below. Its SHA-256 must be `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. In a clean Linux environment, leave `/tmp/lnr-150b3` and `/tmp/lnr-150b3-sdk` available. From the extracted source directory, run the following command. The second argument is optional and compares all embedded assets to the original v1.4.0 binary.

```sh
bash tests/reproduce_150b3.sh /path/to/toolchain.deb /path/to/v1.4.0/sc64menu.n64
```

Check `/tmp/lnr-150b3/srcbase/output/sc64menu.n64` against SHA-256 `11e9db63d3244c72bb642f865f96f2cd6346b618a4107f05f6ef4dcfb0b54102`. The pinned artwork is unchanged. The separate `docs/Ejemplo` folder contains geometric test illustrations and local metadata for the emulator artwork demonstration. The generation commands are in `tests/run_150.sh`.

## Reproduce v1.4.0

Extract the [complete stable source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.4.0/N64ever-LNR-v1.4.0-source.tar.gz) with its submodules, artwork, generated filesystem and `BUILD-SOURCE.txt`. Use a fresh Linux x86-64 environment with GNU build tools, Python 3, Git, dpkg and the [pinned GCC package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) (SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`). The continuous download may change. The script checks the exact package before building.

```sh
bash tests/reproduce_140b4.sh /path/to/toolchain.deb
```

Leave `/tmp/lnr-140b4` and `/tmp/lnr-140b4-sdk` available before starting. The output is `/tmp/lnr-140b4/srcbase/output/sc64menu.n64`. Keep the fixed paths, timestamp, 17 pt Atkinson subset and `v1.4.0-beta.4-FULL` identifier in the script to reproduce the tested file. Expected SHA-256 is `7039001944e36413359f5cf1f7e46717911d00185a768cec31799a35a769f6bd`. The script rebuilds both tracks and the bilingual GD03 records. [Player data provenance](docs/players-140b2.md).

For a recursive Git checkout, restore `assets/images/boxart`, `ART_SOURCE_NOTICE.txt` and `filesystem` from the exact [v1.3.1-beta.3 source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.3/N64ever-LNR-v1.3.1-beta.3-source.tar.gz) as in the [stable workflow](.github/workflows/release-n64ever-stable.yml). To check the precomputed logo, use Node.js with @napi-rs/canvas 0.1.100 and run `node tests/brand.cjs | cmp - src/menu/ui_components/brand.inc`. The shipped include is sufficient for a normal build.

## Reproduce v1.3.1-beta.3

Extract [the complete source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.3/N64ever-LNR-v1.3.1-beta.3-source.tar.gz) on Linux x86-64. It includes the submodules, frozen artwork and DragonFS inputs. Install Bash, Python 3, GNU Make, dpkg, GCC/G++, libpng and zlib development headers. Use [the GCC 16.2.0 MIPS package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) with SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. The upstream URL may change. The script verifies the digest.

The exact console-tested binary retains the build name `v1.3.1-b2-move.1-FULL`, a fixed build timestamp and two fixed symbol paths. Start with unused `/tmp/lnr-131b2move` and `/tmp/lnr-131b2move-sdk` directories. The optional second argument is the menu extracted from [stable v1.3.0 FULL](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-FULL-SC64.zip). It enables comparison of all 2,778 DragonFS entries.

```bash
bash tests/reproduce_131b3.sh /path/to/toolchain.deb /path/to/v1.3.0/sc64menu.n64
sha256sum /tmp/lnr-131b2move/srcbase/output/sc64menu.n64
bash tests/run_131b3.sh
bash tests/run_130b1.sh
```

Expected menu SHA-256 is `6c38056a0dbb79a5026f81e8032472330b7ea8fb295439eb07d5549c94c3b3ae`. For a recursive checkout, follow the [pre-release workflow](.github/workflows/release-n64ever-131-beta.yml) to restore `assets/images/boxart`, `ART_SOURCE_NOTICE.txt` and `filesystem` from the pinned v1.3.0 source. The [guide](GUIA-1.3.1-beta.3.md) shows the action bar rendered on PC using the project fonts.

## Reproduce v1.3.1-beta.2

Extract [the complete source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.2/N64ever-LNR-v1.3.1-beta.2-source.tar.gz) on a fresh Linux x86-64 system. It contains the submodules, frozen artwork and DragonFS inputs. Install Bash, Python 3, GNU Make, dpkg, GCC/G++, libpng and zlib development headers. Use [the GCC 16.2.0 MIPS package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) matching SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. The upstream link may change. The script checks the digest and needs unused `/tmp/lnr-131b2` and `/tmp/lnr-131b2-sdk` paths.

```bash
bash tests/reproduce_131b2.sh /path/to/toolchain.deb /path/to/v1.3.0/sc64menu.n64
sha256sum /tmp/lnr-131b2/srcbase/output/sc64menu.n64
```

The optional second argument is the menu from the [stable FULL ZIP](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-FULL-SC64.zip). It enables a comparison of all 2,778 resources against the stable ROM. The expected digest of the new menu is `1396574bba16e6f747287c1a5ef677cb6c783797f76b2fc91d25de1beb5f8ce9`. Its internal build label is `v1.3.1-beta.2-FULL`.

For a recursive Git checkout, restore `assets/images/boxart`, `ART_SOURCE_NOTICE.txt` and `filesystem` from the named v1.3.0 complete source archive. See the [pre-release workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.2/.github/workflows/release-n64ever-131-beta.yml) for verified input hashes, host checks, packaging and public release checks. The converter, fonts, artwork, translations of game data and music assets are unchanged. The new [guide](GUIA-1.3.1-beta.2.md) uses PC reference images, with simulated inputs. The raw images precede the hardware VI filter. For panel and gallery frames in both fonts, set SHELF_DIR to an absolute output directory and run the host suites listed in the workflow.

## Reproduce v1.3.1-beta.1

Extract [the complete source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.1-beta.1/N64ever-LNR-v1.3.1-beta.1-source.tar.gz) on a fresh Linux x86-64 system. It contains the submodules, frozen artwork and DragonFS inputs. Install Bash, Python 3, GNU Make, dpkg, GCC/G++, libpng and zlib development headers. Use [the GCC 16.2.0 MIPS package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) matching SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. The upstream link may change. The script checks the digest and needs unused `/tmp/lnr-131b1` and `/tmp/lnr-131b1-sdk` paths.

```bash
bash tests/reproduce_131b1.sh /path/to/toolchain.deb /path/to/v1.3.0/sc64menu.n64
sha256sum /tmp/lnr-131b1/srcbase/output/sc64menu.n64
```

The optional second argument is the menu from the [stable FULL ZIP](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-FULL-SC64.zip). It enables a comparison of all 2,778 resources against the stable ROM. The expected digest of the new menu is `1e1745c1c2cdf67f43d5f067408c8556c120c429f8d0230939d19089c908f0d5`. Its internal build label is `v1.3.1-beta.1-FULL`.

For a recursive Git checkout, restore `assets/images/boxart`, `ART_SOURCE_NOTICE.txt` and `filesystem` from the named v1.3.0 complete source archive. See the [pre-release workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.3.1-beta.1/.github/workflows/release-n64ever-131-beta.yml) for verified input hashes, host checks, packaging and public release checks. The converter, fonts, artwork, translations of game data and music assets are unchanged. The new [guide](GUIA-1.3.1-beta.1.md) uses PC reference images, with simulated inputs and progress.

## Reproduce v1.3.0

Extract the [complete v1.3.0 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.3.0/N64ever-LNR-v1.3.0-source.tar.gz) on Linux x86-64. The named archive includes the pinned dependencies, 2,759 source images and the DragonFS resources carried over from v1.2.0. The automated GitHub source snapshots omit some of these inputs. Use Bash, Python 3, GNU Make, dpkg, GCC/G++, libpng and zlib development headers. The [GCC 16.2.0 package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) must match `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. Upstream can replace this download.

For reproducible symbol paths start with unused `/tmp/lnr-130b1` and `/tmp/lnr-130b1-sdk`. From the extracted source root run

~~~bash
bash tests/reproduce_130b1.sh /path/to/toolchain.deb
sha256sum /tmp/lnr-130b1/srcbase/output/sc64menu.n64
~~~

Expected SHA-256 is `78f729970b0d1ffdfe5a9955139dd1b8db0df9ed98abc3d91156112a358f3b8b`. The internal label is frozen at `v1.3.0-beta.1-FULL`. Optionally supply the [previous stable](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.2.0) extracted menu as the second argument to compare all 2,778 DragonFS entries. For a recursive checkout, restore `assets/images/boxart`, `ART_SOURCE_NOTICE.txt` and `filesystem` from the named v1.2.0 source first. The [release workflow](.github/workflows/release-n64ever-stable.yml) records every input hash and the complete host test commands.

The [visual guide](GUIA-1.3.0.md#vistas) uses PC reference images made with the FULL fonts, sprites, interface drawing routines and example data. The [host preview](tests/shelf_preview.c) simulates graphics, controller ports and file lists. Real console timing is reported separately in [Build history](BUILD-VERSIONS.md#stable-130).

## Reproduce v1.2.0

Use [the named complete source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.2.0/N64ever-LNR-v1.2.0-source.tar.gz) with its pinned dependencies and DragonFS resources. Use a fresh Linux x86-64 environment with Bash, Python 3, GNU Make, dpkg, GCC/G++, libpng and zlib development headers. The [GCC 16.2.0 MIPS package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) must match `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. Upstream may replace the file. The build uses fixed symbol paths and stops if they already exist.

~~~bash
bash tests/reproduce_120b4.sh /path/to/toolchain.deb
sha256sum /tmp/lnr-120b4/srcbase/output/sc64menu.n64
~~~

Expected SHA-256 is `193bffc66eaf8fec26cb64d7a9e3a256f7cbbe088fb07304e7feddbfd4e421ce`. The console build label is intentionally frozen at `v1.2.0-beta.4-FULL`. Both PCM masters are included. The script re-encodes both loops. To prepare a recursive Git checkout instead, extract the 2,759 PNGs and ART_SOURCE_NOTICE.txt from the [1.1.2 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.2), then run `python3 tests/restore_120.py /path/to/1.1.2/sc64menu.n64` before the build. Copy the resulting build filesystem back from `/tmp/lnr-120b4/srcbase/filesystem/.` to `filesystem/` for host tests.

Run the four test scripts with Bash in the source root, using FFmpeg with libmp3lame, GCC, C++17, ASan and UBSan. The scripts are `tests/run_120b3.sh`, `tests/run_music.sh`, `tests/run_converter.sh` and `tests/run_beta2.sh`. The historical filenames include current regressions. [LNR Music build](tools/lnr-music/BUILD.txt) documents the companion utility. The SHA-256 of the tested executable is `b27fc57f0bae78a0e435bb983767c50f21af7d48897acc038cbef55e47fbbe0f`.

## Reproduce v1.1.2

Extract the [complete v1.1.2 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.2/N64ever-LNR-v1.1.2-source.tar.gz), including the pinned libdragon directory. Use the same GCC 16.2.0 package and prerequisites as v1.1.1 below. Use a fresh Linux environment with unused paths `/tmp/lnr-r6` and `/tmp/lnr-112b1`. Place the [v1.1.1 FULL menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.1) (extracted `sc64menu.n64`) and the pinned toolchain package alongside the extracted directory. From the v1.1.2 source root, run

~~~bash
set -e
bash tests/reproduce_112b1.sh ../sc64menu.n64 ../gcc-toolchain-mips64-x86_64.deb
ln -s /tmp/lnr-112b1/srcbase/filesystem filesystem
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 bash tests/run_beta2.sh
~~~

The script uses the v1.1.1 cartridge as a source of unchanged data assets and checks the output binary and all 2,777 DragonFS files. See `BUILD-SOURCE.txt` for hashes. To repeat the optional glyph comparison, set `REFERENCE_CLASSIC` to the absolute path of the optional Classic-JP.font64 in the FULL ZIP. With ImageMagick installed, set `PREVIEW_DIR` to an output directory to write four 640 × 480 software reference images during the tests. See `HOST-TESTS.txt` in the FULL ZIP and [the test report](BUILD-VERSIONS.md#stable-112). The application version string deliberately remains `v1.1.2-beta.1-FULL`.

The older instructions below apply to their respective release sources.

## Reproduce v1.1.1

Extract the [complete v1.1.1 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-source.tar.gz) with all pinned dependencies, input PNGs and notices. Use a fresh Linux environment with GNU build tools, Python 3, dpkg and free paths `/tmp/lnr-r6` and `/tmp/lnr-111b1`. Place the [v1.1.0 SC64 menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.0) as `../sc64menu.n64` and the [pinned GCC package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) alongside the source directory. Run from the extracted root. The script checks the toolchain SHA-256 against `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d` before use.

~~~bash
set -e
bash tests/reproduce_111b1.sh ../sc64menu.n64 ../gcc-toolchain-mips64-x86_64.deb
root="$PWD"
target=/tmp/lnr-111b1/srcbase
(cd "$target" && python3 "$root/tests/verify_111b1.py" "$root/../sc64menu.n64" "$root/Classic-JP.font64")
ln -s "$target/filesystem" filesystem
REFERENCE_CLASSIC="$PWD/Classic-JP.font64" ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 bash tests/run_beta2.sh
~~~

The first script can also use the [1.1.1 SC64 menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.1/N64ever-LNR-v1.1.1-FULL-SC64.zip) to restore the unchanged image and audio assets. The comparison and optional Classic export require the original 1.1.0 menu. The build recompiles code, both fonts, descriptions and the 3D catalog, then verifies `/tmp/lnr-111b1/srcbase/output/sc64menu.n64` against the exact hardware build. The [release workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.1/.github/workflows/release-n64ever-stable.yml) additionally checks both distribution archives. See [measurements](BUILD-VERSIONS.md#stable-111).

## Reproduce v1.1.0

Use the [complete v1.1.0 source archive](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/download/v1.1.0/N64ever-LNR-v1.1.0-source.tar.gz). It includes the submodules, notices and 2,759 retained PNGs. The automatic GitHub source snapshots omit external dependencies and artwork. See [the stable workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.1.0/.github/workflows/release-n64ever-stable.yml) and [the memory report](BUILD-VERSIONS.md#stable-110).

In a fresh Linux environment with GNU build tools, Python 3 and dpkg, place the [v1.0.0 menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.0.0) or [v1.1.0 menu](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v1.1.0) and the [pinned GCC package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) alongside the extracted directory. The toolchain URL can change. Required SHA-256 is `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. Start in the source root with `/tmp/lnr-r6` and `/tmp/lnr-110b4` unused.

~~~bash
bash tests/reproduce_110b4.sh ../sc64menu.n64 ../gcc-toolchain-mips64-x86_64.deb
ln -s /tmp/lnr-110b4/srcbase/filesystem filesystem
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 bash tests/run_beta2.sh
~~~

This verifies both inputs, reuses only the unchanged media, rebuilds the executable and both Pixel fonts from source, regenerates the descriptions and 3D catalog, and checks the final SHA-256. The expected output is `/tmp/lnr-110b4/srcbase/output/sc64menu.n64`. The embedded `v1.1.0-beta.4-FULL` label preserves the exact file tested on hardware.

To regenerate the graphics from PNGs in a separate clean tree, install the full SDK tools, set `N64_INST` and add its `bin` directory to PATH. Run `make -j6 sc64 BAKE_BOXART=1 LIBDRAGON_VERSION=5cb976a MENU_BASE_VERSION=V0.3.2 MENU_VERSION=v1.1.0-beta.4-FULL`. Build paths, timestamps and asset tooling can affect the hash. Use the replay above to verify the released menu.

<a name="reproduce-the-full-build"></a>
## Reproduce the public v1.0.0 FULL build from the v1.0.0 source

From a recursive checkout of the release revision, import the pinned artwork if not already present (the corresponding source archive includes it):

```bash
git init /tmp/n64ever-boxart
git -C /tmp/n64ever-boxart fetch --no-tags --depth=1 https://github.com/jsteez47/N64Ever-v2.git 9d3e9d9ddec2ed9e405bcfae30a679f1bb821609
git -C /tmp/n64ever-boxart archive FETCH_HEAD assets/images/boxart | tar -xf -
docker build -t n64flashcartmenu-dev:latest -f .devcontainer/flashcart/Dockerfile.sc64deployer .
BAKE_BOXART=1 ./build-rom.sh sc64 MENU_VERSION=v0.1.1-beta.4-r1-FULL MENU_BASE_VERSION=V0.3.2 LIBDRAGON_VERSION=5cb976a
```

The standard build regenerates the graphics from the imported PNGs. Its timestamp and debug paths can change the binary hash.

### Verify the exact v1.0.0 menu

The public build pins the beta.4-r1 timestamp, compiler digest and symbol paths. It recompiles the executable, description database and catalog, reusing the original compiled images, fonts and sounds. It checks the complete menu against the tested SHA-256 before packaging. The original source PNGs are also included in the named source archive.

For the same check in a clean, disposable Linux environment, extract the complete source archive, put the [public beta.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3) `sc64menu.n64` and the [GCC 16.2.0 toolchain package](https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb) alongside the extracted directory, and run from its root with build-essential, Python 3 and dpkg installed.

```bash
bash tests/reproduce_beta4_r1.sh ../sc64menu.n64 ../gcc-toolchain-mips64-x86_64.deb
```

The script verifies the input digests before using them. The upstream continuous toolchain URL may change. The required package SHA-256 is `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. The script expects unused `/tmp/lnr-r6` and `/tmp/lnr-b4` directories and leaves the rebuilt file at `/tmp/lnr-b4/srcbase/output/sc64menu.n64`.

The stable release runs the [verification and publication workflow](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/blob/v1.0.0/.github/workflows/release-n64ever-stable.yml). For the exact binary check, use beta.3 as the donor of compiled resources. The compiled v1.0.0 program composites the white LNR glyphs below the original red lettering at load time. The source graphics in the integrated library are unchanged.
