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
| v0.1.1-beta.2 | FULL | `212cb6b` | [Published release](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.2) · [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48362498696) | 24/48 cover ceilings, unified 128 KiB preflight. Revised publication verified. 4 MiB testing was pending at the time. |
| v0.1.1-beta.3 | FULL | [Release tag](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/tree/v0.1.1-beta.3) | [Public beta](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3) · [CI](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/49954160292) | The public menu matches r7 byte for byte. Tested on SummerCart64 with Jumper Pak and Expansion Pak. |

The first three artifacts predate this naming convention. Their LNR version assignments above are retrospective; the original binary and artifact names have not been changed.

## Beta.3 validation

### Pruebas en mi Nintendo 64 / Console tests

**Jumper Pak, 4 MB.** Con el SummerCart64, al bajar de fila en fila tengo las carátulas en pantalla cuando llego a ellas. Si mantengo pulsada la cruceta para ir más rápido, unas aparecen antes que otras y enseguida se completa la fila.

**Expansion Pak, 8 MB.** El menú vuela, literalmente. Las carátulas cargan enseguida y va todo tan fluido que tengo la sensación de estar navegando a **60 FPS estables** en todo momento. También comprobé que, al configurar el salvapantallas a un minuto, se activaba al cabo de 60 segundos sin tocar el mando.

On my SummerCart64, moving one row at a time with the Jumper Pak kept the covers in view. During fast scrolling they filled in quickly in varying order. With the Expansion Pak, the menu felt like a steady 60 FPS throughout. I also checked the one-minute screensaver setting on the 8 MB system. It started after 60 seconds of inactivity.

*Los 60 FPS describen la sensación de fluidez con el mando en la mano. No usé un contador de fotogramas.*

*The 60 FPS figure describes how the menu felt to me. I didn’t record frame times.*

### Memory comparison

Comparando las dos betas públicas FULL para SummerCart64, el menú ocupa **598.720 bytes menos de RAM fija**. Eso equivale a **584,69 KiB**, un **34,36 %** de lo que ocupaba esa parte del menú en la beta.2. La memoria que queda libre al navegar también depende de la colección, de la vista y de las imágenes cargadas.

The two public FULL builds report the following sizes in bytes for `N64FlashcartMenu.elf`. The total is the sum of text, data and BSS. It excludes dynamic allocations, such as the live artwork cache.

| Build | Text | Data | BSS | Total |
|---|---:|---:|---:|---:|
| [beta.2 · 212cb6b](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48362498696/job/148512560425) | 719,032 | 256,116 | 767,184 | **1,742,332** |
| [beta.3 · f9be221](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/49954160292/job/153973105210) | 695,256 | 174,228 | 274,128 | **1,143,612** |
| Reduction | 23,776 | 81,888 | 493,056 | **598,720** |

Selected changes below explain part of that total. The individual figures refer to specific buffers and arrays. The overall reduction above already accounts for the new code and data.

| Allocation | beta.2 | beta.3 | Difference |
|---|---:|---:|---:|
| Gallery records, 2,048 × `sizeof(grid_entry_t)` | 232 KiB | 40 KiB | 192 KiB |
| EverDrive X-Series transfer buffer in the SC64 FULL build | 128 KiB | 8 KiB | 120 KiB |
| Second array of 2,048 favorites for A–Z sorting | 96 KiB | Sorted in place | 96 KiB |
| Dedicated temporary file-copy buffer | 32 KiB | Shared with gallery | 32 KiB |

On the N64 target, each gallery record went from 116 bytes to 20. The old sorting array held 2,048 records of 48 bytes each. The new implementation reorders the existing list. Browser copies borrow the gallery’s scratch space while it is idle.

The live favorites and history records are a separate allocation. Their size fell from 48 to 40 bytes per record. Across 2,048 favorites and 64 history entries, the two arrays save a further **16.5 KiB** in the heap-allocated menu structure. The 445 descriptions now live in an 80,998-byte ROM file and are read on demand. The size of that file is not a separate RAM saving.

### Host regression tests

| Test | Result and scope |
|---|---|
| Gallery, 5 × 3, 600 entries | With enough simulated time and capacity, all 15 visible tiles were ready at each of 140 single-row moves per memory mode, 70 down and 70 back. |
| Reuse and prefetch | Peak 25 slots with 700 buffer reuses in the 4 MiB scenario. Peak 48 slots with continued prefetch in the 8 MiB scenario. |
| Rapid jumps, wrapping, limited capacity and overlays | 132 layout and capacity combinations × 18 stops. No repeated cover reads, waits or evictions across 297,120 settled or popup frames in the model. |
| Original assets | 3,160 sprites compared pixel for pixel in both decode areas. 765 fronts. Largest native workspace requirement 50,080 bytes out of 51,200. Cartridge image 170 × 136. |
| Metadata | All 445 built-in descriptions, titles, developers, dates and custom override priority checked. |
| Lists | 2,048 favorites and 64 history entries. Round trips, failed allocation and read handling, interrupted saves, legacy data and path operations. |
| Screensaver | Held and newly pressed input, D-pad movement, timer wrap and sampling gaps, exact L + R gesture, cancellation and wake behavior. |

The tests exercise the real scheduler with simulated I/O, memory limits and graphics timing. They measure ordering and work counts. Actual timing depends on hardware, view, SD card and collection. For a useful report, include the RAM configuration, gallery layout, direction and speed of scrolling, and whether custom artwork is enabled.

### Development record

| Revision | Milestone |
|---|---|
| Initial beta.3 and r2 | Integrated screensaver catalog, controller gesture, continuous idle timing and safer splash startup. |
| r3 | On-demand paths, streamed favorites and history, recovery around failed reads and writes. |
| r4 and r5 | Investigated missing covers and memory limits. Restored native image handling for focus and zoom. Intermediate reduced-quality experiments are excluded from the public menu. |
| r6 | Moved decoding out of the draw path. Reused the cartridge placeholder and recovered static RAM. A temporary row limit under pressure was still visible on 4 MiB. |
| r7 · public beta.3 | Removed RAM-driven row changes, added two-way prefetch, recycled distant covers at capacity, and moved long metadata text into ROM. |

### Build identification

The public release tag is `v0.1.1-beta.3`. The console displays `v0.1.1-beta.3-r7-FULL` because the binary was promoted unchanged. The SHA-256 of `sc64menu.n64` is `b137beba7f43fdad46a2f2e44155cad9f1068f24356563f03123551648a977b6`. The distribution ZIP includes its internal checksum, manifest and release commit. The separate checksum file covers both the ZIP and complete source archive.

## Versioning convention

- LNR uses `vMAJOR.MINOR.PATCH` with `-alpha.N`, `-beta.N` or `-rc.N` for prereleases. Development revisions may append `-rN` before the build variant.
- FULL includes integrated artwork and targets SummerCart64. LITE expects SD artwork. The SummerCart64 boot filename remains `sc64menu.n64`.
- Public releases use permanent tags and their own distribution archives. Temporary CI artifacts expire. For source with submodules and imported PNGs, download the named source archive attached to the release. Refer to [ARTWORK.md](ARTWORK.md) for provenance and build steps.
