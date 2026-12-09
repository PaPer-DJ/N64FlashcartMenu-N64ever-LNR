# Changelog — N64ever-LNR

## v0.1.1-beta.3 — Screensaver reliability (hardware test build)

- Detect current and newly pressed buttons, D-pad and deadzone-filtered analog directions across connected controllers independently of menu auto-repeat; R now resets inactivity.
- Exclusive same-controller L+R shortcut, 1500 ms wall-clock hold; any additional button, direction or other active controller cancels. Release latch ignores only the triggering port's residual L/R, not other input.
- Suspend automatic/manual activation over menus, inspection, move, sort and scan operations; use 64-bit time.
- Generate and validate a compact ROM-only index of exact integrated artwork records; preserve approximate front/other mix and Favorites-only filtering using cached ROM codes. LITE without integrated artwork does not start the saver.
- Use an exact baked-only sprite loader, bypassing SD fallback/INI/custom probes. Cancel outstanding gallery PNG decodes on activation.
- Count parked Favorites in the shared 24/48-cover budget, preserve current/recent page where possible, and bound the saver to up to 2 rows (4 MiB) or 3 rows (8 MiB), subject to budget and actual allocation checks.
- Synchronize RSP/RDP before recycling/freeing textures, release index and tiles on normal exit, re-entry and view transitions; no silent pointer reset.
- Rotate existing tile pointers, attempt at most one replacement/fill per frame; reuse art under pressure and back off failed loads for 750 ms. If the initial contiguous-memory preflight still fails after reclaiming gallery covers, do not enter a black saver.
- Host regression tests for exact gesture timing, cancellation and wake behavior; CI checks index coverage against all 3,160 baked sprites.
- Gallery cache/scheduler, artwork resolution/compression and public beta.2 tag unchanged. Physical hardware and long-idle validation remain pending.

## v0.1.1-beta.2 — 4 MiB cache experiment

- Raise the 4 MiB gallery cover-cache ceiling from 8 to 24. The 8 MiB Expansion Pak ceiling stays at 48.
- Use the original 128 KiB aligned contiguous-memory preflight on both 4 MiB and 8 MiB systems. This is a pre-load check, not a guaranteed post-load reserve. Actual integrated-sprite allocation is still checked. The initial beta.2 build used a stricter 256 KiB probe on 4 MiB; the revised beta.2 replaces that build under the same version/tag.
- Keep the strict-priority eviction rules, optional prefetch without eviction, Favorites cache retention and per-game INI cache from beta.1.
- No changes to the renderer, original 3,160 artwork images, compression, or non-gallery cover-loading probes.
- Provide complete Spanish and English installation instructions on the main README and in the release package.
- **Validation:** 4 MiB / Jumper Pak hardware testing is still pending. Beta.1 remains available as a rollback option. The 8 MiB behavior is intentionally unchanged.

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

**Read more in the docs:** **[README.md](README.md)**. Build notes: **[BUILD.md](BUILD.md)**

### Based on N64FlashcartMenu V0.3.2
- Upstream **V0.3.2** release notes: <https://github.com/Polprzewodnikowy/N64FlashcartMenu/releases/tag/V0.3.2>
- Upstream project & full upstream changelog: <https://github.com/Polprzewodnikowy/N64FlashcartMenu>

Licensed under the GNU AGPL-3.0 — see [LICENSE.md](LICENSE.md) and [NOTICE](NOTICE).

