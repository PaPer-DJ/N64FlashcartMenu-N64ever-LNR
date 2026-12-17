# Changelog — N64ever-LNR

## v1.0.0 — First stable SummerCart64 FULL release (2026-12-17)

The first stable release promotes the console-tested `v0.1.1-beta.4-r1-FULL` menu byte for byte. [Release notes in Spanish and English](RELEASE-NOTES.md) · [Build and memory figures](BUILD-VERSIONS.md#stable-100)

- Add PaPer-DJ / LaNaveRETRO, the fork URL and its contribution to Extra → Menu Information. Preserve the upstream credits and cache the text layout only while this popup is open.
- Draw the approved white LNR glyphs below the original red “ever” when loading the shared 242 × 78 sprite. Show the same centered logo on boot when enabled on 4 or 8 MiB. Keep optional custom PNGs on 8 MiB. The native built-in logo allocation is 75,728 bytes instead of 614,608 for the old 8 MiB splash.
- Show 3D boxes, 3D cartridges and 3D boxes in that order. Partition the existing ROM index after applying the favorites filter. Never substitute flat art, back covers or logos. Keep all other gallery, Inspect and loader artwork options available.
- Use the two idle gallery buffers first, then up to 16 optional native buffers. Recycle only off-screen pictures, with a maximum of one decode per frame. Share images under pressure. No changes to the timer, input rules, gallery prefetch, save format or integrated images.
- Host regression tests cover 206,868 simulated marquee frames, repeated menu visits and 32 boot combinations. The SC64 ELF occupies 1,145,380 bytes of text, data and BSS, up 1,768 bytes from beta.3. The owner confirmed the tested build works on the console.

## v0.1.1-beta.3 — FULL gallery on 4 MiB and 8 MiB (2026-12-17)

This public beta promotes the exact SummerCart64 menu tested as `v0.1.1-beta.3-r7-FULL`. The internal label stays the same so the ROM can be verified byte for byte. [Archived beta.3 release notes](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/releases/tag/v0.1.1-beta.3) include installation and rollback.

The fixed memory footprint fell from 1,742,332 bytes in the public beta.2 build to 1,143,612 bytes in beta.3. That saves **598,720 bytes (584.7 KiB, 34.4%)** before dynamic allocations. [Build logs and memory breakdown](BUILD-VERSIONS.md#memory-comparison).

### Gallery and scrolling

- Calculate visible rows from the actual layout on both memory configurations. Earlier 4 MiB test builds could permanently lose a row after scrolling. Reclaim off-screen buffers first and leave a placeholder for an unavailable image without shrinking the grid.
- Prioritize focus, visible covers, the next row in the direction of travel and then the row on the opposite side. Re-evaluate the window on direction changes, wrapping and layout changes. Hold off speculative loads during rapid navigation, moves and transitions. Pause while the Z menu, confirmations, scans and other blocking views are active.
- Schedule work after presenting the frame. Header lookup, focus preparation and a new cover share the work budget. An uncached tile can no longer force a fresh decode during every draw of the grid or of a menu using it as a backdrop.
- **Jumper Pak, 4 MiB.** Use two 50 KiB decode areas to separate focused artwork from preparation of the next tile. Keep up to 32 display copies at their actual drawing size, omit redundant border pixels and reuse outgoing buffers. Retain the native source for selection, zoom and inspection. Prepare the original 170 × 136 grey cartridge once per layout and share it across waiting tiles. Retry a missing display copy only when an off-screen buffer is available.
- **Expansion Pak, 8 MiB.** Keep up to 48 native images. Allow the adjacent row to replace a more distant, lower-priority image when the cache is full. Preserve useful recently viewed covers for reverse scrolling. Check for 128 KiB of contiguous space before native loads and recheck after eviction.
- Cache limits are ceilings. A 5 × 3 view needs 25 positions to keep both extra rows ready. Custom SD images and fallback lookups can wait until the game becomes visible. A fast jump can show partially populated rows while the visible covers catch up.
- Keep the 640 × 480 display, original asset formats and compression. The public binary retains all 3,177 DragonFS files from r6 byte for byte, including 3,160 game artwork sprites, the cartridge photo, sounds and the screensaver index. The only new file is `descriptions.bin`.

### Startup, memory and saved lists

- Skip the splash and its wait on 4 MiB to avoid the reported allocation failure in the background loader. Preserve the setting, load at most one splash when enabled on 8 MiB and release it after use. Avoid restoring an old cached background during startup.
- Allocate paths only for populated entries and linked disks that actually exist. This addresses the second startup assertion in `path_resize`. Process INI lists incrementally and sort without duplicating an entire collection. Keep the existing file formats and limits of 2,048 favorites and 64 history entries.
- Block writes to a list after a failed read during that session. Write to a temporary file before swapping, retain a recovery copy during replacement and handle an interrupted swap. A missing migration marker alone no longer clears the lists.
- Shrink the 2,048 gallery records from 116 to 20 bytes each, saving 192 KiB in that array. Sorting favorites in place removes another 96 KiB array.
- Reclaim 120 KiB from the EverDrive X-Series buffer in the SC64 FULL build only. Share 32 KiB of scratch space between file copying and the gallery. The two live favorites and history arrays also use 16.5 KiB less heap space after shrinking their entries from 48 to 40 bytes.
- Optimize secondary views, archive code and PNG support for size. Store the 445 original long descriptions in an 80,998-byte indexed ROM file and fetch them on demand. Retain title, developer, date, region and custom metadata behavior. Static ELF text + data + BSS fell from 1,304,916 bytes in r6 to 1,143,612 in r7, a reduction of 161,304 bytes. This figure excludes dynamic allocations.

### Screensaver and controller input

- Count consecutive neutral samples on the plain gallery. Read held and newly pressed buttons, D-pad, filtered analog directions and navigation actions independently of auto-repeat across all four ports. A direction on the deadline wins. Handle counter rollover locally, accumulate time in 64 bits and restart after gaps longer than one second.
- With the saver enabled, hold only L + R on one controller for 1,500 ms. Other buttons, directions or another active controller cancel the shortcut. Ignore the remaining trigger release on that controller only. Any other input wakes the gallery. Suppress activation during dialogs, inspection, moving, sorting and scanning.
- Generate an exact ROM-only artwork index with 3,160 entries. Honor Favorites filtering with cached game codes. Cancel the pending gallery PNG decode on entry and avoid SD image, fallback and INI searches in the saver. A build without integrated images leaves the saver inactive.
- Account for retained Favorites when entering the saver. Its own shared budget is 24/48 tiles with up to two/three moving rows on 4/8 MiB respectively. This is separate from the visible gallery layout. Recycle textures only after graphics synchronization, clean up on exit and retain recent gallery art where possible. Limit new loads to one per frame and delay failed retries by 750 ms.

### Verification

On my Nintendo 64 with SummerCart64 and Jumper Pak, scrolling a row at a time kept the covers in view. Holding the D-pad down made covers pop in at different times, but they filled in quickly. With the Expansion Pak, the whole menu felt like a steady 60 FPS. I also checked the one-minute screensaver setting on that system. It kicked in after 60 seconds of inactivity. [Console observations and automated tests](BUILD-VERSIONS.md#beta3-validation).

## v0.1.1-beta.2 — 4 MiB cache experiment

- Raise the 4 MiB gallery cover-cache ceiling from 8 to 24. The 8 MiB Expansion Pak ceiling stays at 48.
- Use the original 128 KiB aligned contiguous-memory preflight on both 4 MiB and 8 MiB systems. This is a pre-load check, not a guaranteed post-load reserve. Actual integrated-sprite allocation is still checked. The initial beta.2 build used a stricter 256 KiB probe on 4 MiB; the revised beta.2 replaces that build under the same version/tag.
- Keep the strict-priority eviction rules, optional prefetch without eviction, Favorites cache retention and per-game INI cache from beta.1.
- No changes to the renderer, original 3,160 artwork images, compression, or non-gallery cover-loading probes.
- Provide complete Spanish and English installation instructions on the main README and in the release package.
- At the time of beta.2, 4 MiB hardware verification was pending. The 8 MiB behavior was unchanged.

## v0.1.1-beta.1 — First public beta (2026-12-09)

Promotes the hardware-tested alpha.3 application code to a public SummerCart64 FULL beta. No new runtime optimization or artwork change is included in this promotion; only release version metadata, documentation and distribution automation. The original source and notices remain available.

## v0.1.1-alpha.3 — Retained cache

- Raised the cache ceiling from 32 to 48 covers on 8 MiB systems, keeping the 8-cover ceiling on 4 MiB and the aligned-memory guard.
- Eviction prioritizes lower-importance entries, then distance from the viewport (including wrapping) and last-visible age.
- Optional adjacent-row prefetch uses spare capacity only; it cannot evict resident covers.
- Preserve completed Favorites covers and INI lookup results on the empty `+ Library` tab, cancel only a pending PNG decode when parking the cache.
- Save and restore Favorites selection and scroll when the collection identity matches, including return from real library tabs.
- Check cache identity using item paths/order, disk pairing, per-game region and relevant artwork settings; invalidate on changes. Real library slot caches remain isolated by flushing on owner changes.
- Synchronize queued RSP/RDP texture reads before flushing retained cache buffers.
- **Hardware result:** original Japanese N64 / SummerCart64 / 8 MiB Expansion Pak; fast artwork display and scrolling, covers mostly loaded when moving beyond about 3–4 cached pages, recently resident covers reused on backtracking and on the reported return from the other screen. Further regression tests remain pending.

[Alpha.3 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/df013f6f00b889c75f84b99160278418fc30ece4) · [Build #4](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48208314916)

## v0.1.1-alpha.2 — Cache stability

- Reduced initial 8 MiB artwork count ceiling from 80 to 32; retained the 4 MiB ceiling of 8.
- Replaced unrestricted outward preloading with selected/visible/adjacent-row scheduling. Removed unconditional low-memory eviction that could cause repeated eviction and reloading.
- Require strictly higher priority to replace a resident cover, so a stationary viewport converges instead of churning.
- Check aligned allocation capacity only when there is pending artwork work; keep the prior allocation safety fix.
- Cache per-game grid image-view overrides, including absent/default INIs, in RAM; invalidate on relevant explicit changes, list rebuilds or tab switches as appropriate.
- Wait for queued graphics reads before freeing a texture in the background scheduler.
- Persist newly discovered game codes once the current loading window settles, even when optional prefetch is blocked.
- **Hardware result:** the owner reported recovered navigation speed and SD activity settling after about four seconds. The individual optimization contributions were not isolated.

[Alpha.2 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/f37ae266a1b248ed24b073ec6cd4d9dc1152bd73) · [Build #3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48130254883)

## v0.1.1-alpha.1 — Memory fix

- Replaced fatal baked sprite loading with a checked file-based path: query actual decompression buffer requirement (including margin), allocate aligned RAM explicitly, load into that buffer and mark sprite ownership correctly.
- Distinguish missing artwork from allocation pressure; do not fall back to SD metadata PNG merely because an existing integrated sprite cannot be allocated.
- Use a 32-byte-aligned contiguous-memory probe.
- Enforce one synchronous selected cover load per background-loader invocation.
- Added versioned CI artifact names, VERSION.txt, source manifest and SHA-256 checksums.
- **Hardware result:** original out-of-memory blue screen no longer occurred in the reported test, but Favorites navigation remained slow (~15 FPS by eye) and SD activity remained persistent. This prompted the alpha.2 scheduler change.

[Alpha.1 source](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/198abdc089379c8107fbb88ec46e6c63b30984d3) · [Build #1](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48124095041) · [Versioned build #2](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48126564253)

## v0.1.0 — Reproducible baselines

- Pinned Kunstbanause's upstream revision `ca63e0d67dfe321c69fb3119792436aa60420eed` and libdragon `5cb976aab11eb30622c33b112c120a1107eedb5e`.
- Established automated Docker/GitHub Actions builds; LITE `BAKE_BOXART=0` first validated on real hardware.
- Added SC64 FULL `BAKE_BOXART=1` import of 3,160 PNGs from pinned jsteez47/N64Ever-v2 source, compiled to integrated sprites. Original FULL output validated at 48,660,480 bytes (46.41 MiB).
- Verified ROM header, image counts and source/binary integrity manifests.
- **Hardware result:** LITE was quick but had incomplete artwork with the owner's SD setup; FULL covered the collection much more fully but reproduced the `asset_load` allocation failure.

[Original LITE build](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48115093768) · [Original FULL build](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/actions/runs/48119248882)

---

## N64ever — based on N64FlashcartMenu V0.3.2

This is the **N64ever** release of N64FlashcartMenu — a fork of upstream **V0.3.2** that
reworks the front-end, bringing:

- a **cover-art, Grid-based GUI** — a Favorites Grid as the home screen, not a file list
- **pinned library tabs** — pin any folder from the File Browser to give it its own tab on the
  grid (`L`/`R` to switch), alongside Favorites; read-only galleries with automatic filename
  captions to tell apart ROM hacks that share their base game's box art
- a breadth of **game-metadata support**, including a filename-keyed box-art fallback for
  homebrew/ROM hacks with no matching Game-Code art directory
- a **unified popup UI** — Inspect, a universal "More" menu, and full file management
  (Copy/Move/Rename/Create-folder via an on-screen keyboard), all over the grid
- **64DD disc linking**, an idle **cover-art screensaver**, **ROM boot** countdown, new font and much more

**Controls note:** the universal "More"/options menu is on `Z` everywhere (moved off `R` to make
room for `L`/`R` grid-tab switching); `L` alone is the remaining `L`/`Z` context actions
(combined-boot, save-changes, etc.).

[README.md](README.md) · [FULL build instructions](ARTWORK.md#reproduce-the-full-build)

### Based on N64FlashcartMenu V0.3.2
- Upstream **V0.3.2** release notes: <https://github.com/Polprzewodnikowy/N64FlashcartMenu/releases/tag/V0.3.2>
- Upstream project & full upstream changelog: <https://github.com/Polprzewodnikowy/N64FlashcartMenu>

Licensed under the GNU AGPL-3.0 — see [LICENSE.md](LICENSE.md) and [NOTICE](NOTICE).

