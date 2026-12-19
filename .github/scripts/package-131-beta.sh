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
test "$(stat -c %s "$rom")" = 45842432
grep -Fx "Release commit: $GITHUB_SHA" BUILD-SOURCE.txt
grep -Fx "Menu SHA256: $ROM_SHA" BUILD-SOURCE.txt

# Only the complete source archive carries the checked-out dependencies.
tar --exclude='./.git' --exclude='*/.git' --exclude='./output' --exclude='./build' \
    --exclude='./tools/lnr-music/win64' --exclude='./.hosttools' --exclude='./.n64inst' \
    -czf "$release/$name-source.tar.gz" .
tar -tzf "$release/$name-source.tar.gz" > "$RUNNER_TEMP/files.txt"
for path in src/menu/ui_components/shelf.c src/menu/ui_components/shelf.h src/menu/ui_components/brand.inc \
    tests/reproduce_131b3.sh tests/verify_131b3.py tests/move_stress_test.c tests/run_131b3.sh \
    GUIA-1.3.1-beta.3.md screenshots/v1.3.1-beta.3/Mover-classic.png screenshots/v1.3.1-beta.3/Mover-atkinson.png \
    src/menu/video_output.h tests/host/video_mock.h tests/reproduce_131b2.sh tests/verify_131b2.py \
    tests/video/frames.sh tests/video/panel.c tests/video/raster.c GUIA-1.3.1-beta.2.md \
    screenshots/v1.3.1-beta.2/prueba.png screenshots/v1.3.1-beta.2/prueba-en.png \
    src/menu/lnr_store.h src/menu/views/load_panel.h tests/config_lnr_test.c tests/run_131b1.sh \
    tests/reproduce_131b1.sh tests/verify_131b1.py GUIA-1.3.1-beta.1.md \
    screenshots/v1.3.1-beta.1/carga.png screenshots/v1.3.1-beta.1/carga-3d.png \
    screenshots/v1.3.1-beta.1/archivo.png screenshots/v1.3.1-beta.1/crt.png \
    screenshots/v1.3.1-beta.1/desfijar.png screenshots/v1.3.1-beta.1/confirmar.png \
    screenshots/v1.3.1-beta.1/vacia.png screenshots/v1.3.1-beta.1/tamanos.png \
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
test "$(grep -Ec '^\./screenshots/v1\.3\.1-beta\.2/[^/]+\.png$' "$RUNNER_TEMP/files.txt")" -eq 28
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
cp "$rom" "$dist/sc64menu.n64"
cp LICENSE.md NOTICE ARTWORK.md ART_SOURCE_NOTICE.txt CHANGELOG.md BUILD-VERSIONS.md \
   LEEME.txt GUIA-1.2.0.md GUIA-1.3.0.md GUIA-1.3.1-beta.1.md GUIA-1.3.1-beta.2.md GUIA-1.3.1-beta.3.md RELEASE-NOTES.md README.md README-upstream.md README-N64ever.md \
   assets/fonts/Atkinson-LICENSE.txt assets/fonts/Firple-LICENSE.txt "$dist/"
mkdir "$dist/Opcional"
cp "$RUNNER_TEMP/Classic-JP.font64" "$dist/Opcional/"
echo "73b5cae7c34ff7cabbccb330327a0980a70a117d0089841f36b1f70d0a24118b  $dist/Opcional/Classic-JP.font64" | sha256sum -c -
mkdir -p "$dist/tools/lnr-music" "$dist/assets/fonts"
cp tools/lnr-music/{BUILD.txt,LEEME.txt} "$dist/tools/lnr-music/"
cp assets/fonts/*-LICENSE.txt "$dist/assets/fonts/"
cp -R screenshots "$dist/"
cp BUILD-SOURCE.txt "$dist/SOURCE_COMMIT.txt"
cp "$RUNNER_TEMP/host-tests.txt" "$dist/HOST-TESTS.txt"
printf 'N64ever-LNR %s public pre-release FULL SC64\nInternal version: v1.3.1-b2-move.1-FULL\nSource: %s\n' \
    "$LNR_VERSION" "$GITHUB_SHA" > "$dist/VERSION.txt"
(
    cd "$dist"
    find . -type f ! -path ./SHA256SUMS.txt -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS.txt
    sha256sum -c SHA256SUMS.txt
    zip -qr "$release/$name-FULL-SC64.zip" ./*
)
cp RELEASE-NOTES.md "$release/"
(
    cd "$release"
    unzip -tq "$name-FULL-SC64.zip"
    if unzip -Z1 "$name-FULL-SC64.zip" | grep -Ei '(^|/)(config(-lnr)?|history|favorites|libraries)\.(ini|tmp|bak)$'; then
        echo 'A user data file must not ship with the menu' >&2
        exit 1
    fi
    test "$(unzip -p "$name-FULL-SC64.zip" sc64menu.n64 | sha256sum | cut -d' ' -f1)" = "$ROM_SHA"
    cmp "$dist/GUIA-1.3.1-beta.3.md" <(unzip -p "$name-FULL-SC64.zip" GUIA-1.3.1-beta.3.md)
    for pic in screenshots/v1.3.1-beta.3/Mover-{classic,atkinson}.png; do
        cmp "$dist/$pic" <(unzip -p "$name-FULL-SC64.zip" "$pic")
    done
    cmp RELEASE-NOTES.md <(unzip -p "$name-FULL-SC64.zip" RELEASE-NOTES.md)
    cmp RELEASE-NOTES.md <(tar -xOzf "$name-source.tar.gz" ./RELEASE-NOTES.md)
    unzip -tq "$music"
    cmp <(unzip -p "$music" Conversor-Windows/LNR-Music.exe) "$conv/LNR-Music.exe"
    sha256sum "$name-FULL-SC64.zip" "$music" "$name-source.tar.gz" | tee SHA256SUMS.txt
)
