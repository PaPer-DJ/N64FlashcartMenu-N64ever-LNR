# Artwork, source provenance and licenses

N64ever-LNR is a software fork under GNU AGPL-3.0. See [LICENSE.md](LICENSE.md), [NOTICE](NOTICE), [README-N64ever.md](README-N64ever.md), and the upstream [credits and third-party licenses](README-upstream.md).

## Pinned inputs

| Component | Origin | Revision |
|---|---|---|
| N64FlashcartMenu base | [Polprzewodnikowy/N64FlashcartMenu](https://github.com/Polprzewodnikowy/N64FlashcartMenu) | V0.3.2 |
| N64ever upstream fork | [Kunstbanause/N64FlashcartMenu-N64ever-fork](https://github.com/Kunstbanause/N64FlashcartMenu-N64ever-fork) | `ca63e0d67dfe321c69fb3119792436aa60420eed` |
| Artwork input | [jsteez47/N64Ever-v2](https://github.com/jsteez47/N64Ever-v2) | `9d3e9d9ddec2ed9e405bcfae30a679f1bb821609` (v2.0) |
| SDK | [libdragon](https://github.com/DragonMinded/libdragon) | `5cb976aab11eb30622c33b112c120a1107eedb5e` |
| Tested LNR application code | [alpha.3](https://github.com/PaPer-DJ/N64FlashcartMenu-N64ever-LNR/commit/df013f6f00b889c75f84b99160278418fc30ece4) | `df013f6f00b889c75f84b99160278418fc30ece4` |

The FULL build imports exactly 3,160 PNG images from `assets/images/boxart/` of the pinned artwork repository. It builds RGBA16 sprites with the original level-3 compression and cart3d dithering, without quality reductions. The corresponding source archive includes these imported input files, original notices, checked-out submodule sources, and the build scripts. The source manifest records the release commit and submodule revisions. No commercial game ROMs are included.

The project software license does not establish a separate redistribution license for third-party cover images, trademarks or logos. The artwork supplier's repository is publicly accessible and has the original software notice, but separate artwork-specific permissions have not been independently established. All marks and artwork remain subject to the rights of their respective owners; no endorsement or ownership is implied. Rights holders can contact the maintainers through the repository.

## Reproduce the FULL build

From a recursive checkout of the release revision, import the pinned artwork if not already present (the corresponding source archive includes it):

```bash
git init /tmp/n64ever-boxart
git -C /tmp/n64ever-boxart fetch --no-tags --depth=1 https://github.com/jsteez47/N64Ever-v2.git 9d3e9d9ddec2ed9e405bcfae30a679f1bb821609
git -C /tmp/n64ever-boxart archive FETCH_HEAD assets/images/boxart | tar -xf -
docker build -t n64flashcartmenu-dev:latest -f .devcontainer/flashcart/Dockerfile.sc64deployer .
BAKE_BOXART=1 ./build-rom.sh sc64 MENU_VERSION=v0.1.1-beta.3-FULL MENU_BASE_VERSION=V0.3.2 LIBDRAGON_VERSION=5cb976a
```

See the release workflow for the exact build, verification and source packaging process. Build timestamps may differ; this is a source-reproducible build process, not a promise of bit-for-bit reproducibility.
