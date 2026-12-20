#!/usr/bin/env bash
# Run from a clean checkout after the host suite and the matching ROM build.
set -euo pipefail
: "${GITHUB_SHA:?}" "${RUNNER_TEMP:?}" "${ROM_SHA:?}" "${LNR_VERSION:?}"
rom=$1
release="$RUNNER_TEMP/release"
dist="$RUNNER_TEMP/dist"
name="N64ever-LNR-$LNR_VERSION"
mkdir "$dist" "$release"
echo "$ROM_SHA  $rom" | sha256sum -c -
test "$(stat -c %s "$rom")" = 45875200
grep -Fx "Release commit: $GITHUB_SHA" BUILD-SOURCE.txt
grep -Fx "Menu SHA256: $ROM_SHA" BUILD-SOURCE.txt

# The test record and development reference material stay in the source.
cp "$RUNNER_TEMP/host-tests.txt" HOST-TESTS.txt
# Only the complete source archive carries the checked-out dependencies.
tar --exclude='./.git' --exclude='*/.git' --exclude='./output' --exclude='./build' \
    --exclude='./tools/lnr-music/win64' --exclude='./.hosttools' --exclude='./.n64inst' \
    -czf "$release/$name-source.tar.gz" .
tar -tzf "$release/$name-source.tar.gz" > "$RUNNER_TEMP/files.txt"
for path in src/menu/es_media.c src/menu/es_media.h src/menu/es_xml.h src/menu/es_jpeg.h \
    tests/run_150.sh tests/reproduce_152.sh tests/verify_152.py tests/run_folder_tabs.sh tests/run_discovery.sh \
    GUIA-1.5.2.md docs/estable/Creditos.md docs/estable/Conversor.md docs/estable/CHANGELOG.md .github/scripts/stable_distribution.py docs/Ejemplo/roms/nes/gamelist.xml docs/Ejemplo/roms/nes/media/wheel/Demo.png \
    screenshots/v1.5.2/{wheel,portada,mix2,selector,explorador}.png \
    src/menu/ui_components/shelf.c src/menu/ui_components/shelf.h src/menu/ui_components/brand.inc \
    GUIA-1.4.0.md docs/players-140b2.md tests/reproduce_140b4.sh tests/verify_140b4.py tests/run_140b1.sh \
    tests/run_131b1.sh tests/run_131b3.sh tools/player_limits.inc tools/curate_players.py src/menu/inspect_paks.h \
    screenshots/v1.4.0/modern-favoritos.png screenshots/v1.4.0/retrowave-archivos.png screenshots/v1.4.0/cuatro-paks.png \
    screenshots/v1.4.0/perfect-dark.png screenshots/v1.4.0/suavizado.png screenshots/v1.4.0/contador.png \
    tests/run_130b1.sh tests/navigation_test.c tests/files_preview_test.c tests/reproduce_130b1.sh \
    tests/verify_130b1.py tests/shelf_preview.c tests/shelf_frames.sh GUIA-1.3.0.md \
    screenshots/v1.3.0/modern-favoritos.png screenshots/v1.3.0/retrowave-archivos.png \
    screenshots/v1.3.0/tema.png screenshots/v1.3.0/crt.png screenshots/v1.3.0/ajustes.png \
    src/menu/views/games_grid.c src/menu/rumble.c src/menu/welcome.h \
    libdragon/Makefile src/libs/miniz/miniz.c src/libs/minimp3/minimp3.h src/libs/libspng/spng/spng.c \
    assets/fonts/Firple-Bold.ttf assets/fonts/Firple-LICENSE.txt assets/fonts/Atkinson-LICENSE.txt \
    assets/fonts/AtkinsonHyperlegible-Bold.ttf assets/fonts/LNRAccess-Bold.ttf assets/fonts/menu-latin.txt \
    tests/restore_120.py tests/reproduce_120b4.sh tests/verify_120b4.py filesystem/01-Anden-de-neon.wav64 \
    tools/lnr-music/engine.cpp tools/lnr-music/windows.cpp tools/lnr-music/demo/01-Anden-de-neon.wav \
    src/menu/bgm.c src/menu/music_stream.c tests/verify_112b1.py tests/font_switch_test.c tests/run_fonts.sh tools/build_menu_font.py \
    tools/pack_descriptions.c tests/reproduce_112b1.sh \
    src/menu/inspect_card.h src/menu/inspect_heading.h src/menu/game_catalog_es.h \
    tests/inspect_clock_test.c tests/inspect_card_test.c tests/inspect_preview.c tests/capture.inc \
    screenshots/v1.1.2/Classic-2-front.png screenshots/v1.1.2/Atkinson-2-front.png \
    tests/restore_full_111b1.py tests/run_beta2.sh BUILD-SOURCE.txt LICENSE.md NOTICE \
    ART_SOURCE_NOTICE.txt RELEASE-NOTES.md GUIA-1.2.0.md README.md; do
    grep -Fx "./$path" "$RUNNER_TEMP/files.txt"
done
test "$(grep -Ec '^\./assets/images/boxart/.*\.png$' "$RUNNER_TEMP/files.txt")" -eq 2759
if grep -E '/back\.png$|/\.git(/|$)|^\./(build|output)(/|$)|^\./[^/]+\.n64$' "$RUNNER_TEMP/files.txt"; then
    echo 'Unexpected build or artwork files in source archive' >&2
    exit 1
fi

music="$name-Conversor-Windows-x64.zip"
conv="$dist/Conversor-Windows"
mkdir "$conv"
cp -R tools/lnr-music/{Licencias,LEEME.txt,win64/LNR-Music.exe} "$conv/"
echo "$EXE_SHA  $conv/LNR-Music.exe" | sha256sum -c -
zip -qr "$conv/Fuentes-LNR-Music.zip" LICENSE.md tools/lnr-music/{build.sh,engine.cpp,engine.hpp,windows.cpp,LEEME.txt,BUILD.txt} \
    libdragon/LICENSE.md libdragon/tools/common/{dr_mp3.h,dr_wav.h} \
    libdragon/tools/audioconv64/{libvadpcm.c,libvadpcm.h,vadpcm,libsamplerate,libsamplerate.c,libsamplerate.h} -x '*/.git/*' '*/.git'
(
  cd "$conv"
  find . -type f ! -path ./SHA256SUMS.txt -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS.txt
  sha256sum -c SHA256SUMS.txt
  cd ..
  zip -qr "$release/$music" Conversor-Windows
)
python3 .github/scripts/stable_distribution.py "$rom" "$conv" "$RUNNER_TEMP/Classic-JP.font64" "$release/$name-FULL-SC64.zip"
cp RELEASE-NOTES.md "$release/"
cd "$release"
sha256sum "$name-FULL-SC64.zip" "$music" "$name-source.tar.gz" > SHA256SUMS.txt
sha256sum -c SHA256SUMS.txt
cat SHA256SUMS.txt
