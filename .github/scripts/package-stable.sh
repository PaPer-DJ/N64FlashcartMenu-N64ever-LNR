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
test "$(stat -c %s "$rom")" = 43483136
grep -Fx "Release commit: $GITHUB_SHA" BUILD-SOURCE.txt
grep -Fx "Menu SHA256: $ROM_SHA" BUILD-SOURCE.txt

# Only the complete source archive carries the checked-out dependencies.
tar --exclude='./.git' --exclude='*/.git' --exclude='./output' --exclude='./build' \
    --exclude='./filesystem' --exclude='./.hosttools' --exclude='./.n64inst' \
    -czf "$release/$name-source.tar.gz" .
tar -tzf "$release/$name-source.tar.gz" > "$RUNNER_TEMP/files.txt"
for path in src/menu/views/games_grid.c src/menu/rumble.c src/menu/welcome.h \
    libdragon/Makefile src/libs/miniz/miniz.c src/libs/minimp3/minimp3.h src/libs/libspng/spng/spng.c \
    assets/fonts/Firple-Bold.ttf assets/fonts/Firple-LICENSE.txt assets/fonts/Atkinson-LICENSE.txt \
    assets/fonts/AtkinsonHyperlegible-Bold.ttf assets/fonts/LNRAccess-Bold.ttf assets/fonts/menu-latin.txt \
    tests/verify_112b1.py tests/font_switch_test.c tests/run_fonts.sh tools/build_menu_font.py \
    tools/pack_descriptions.c tests/reproduce_112b1.sh \
    src/menu/inspect_card.h src/menu/inspect_heading.h src/menu/game_catalog_es.h \
    tests/inspect_clock_test.c tests/inspect_card_test.c tests/inspect_preview.c tests/capture.inc \
    screenshots/v1.1.2/Classic-2-front.png screenshots/v1.1.2/Atkinson-2-front.png \
    tests/restore_full_111b1.py tests/run_beta2.sh BUILD-SOURCE.txt LICENSE.md NOTICE \
    ART_SOURCE_NOTICE.txt RELEASE-NOTES.md GUIA-1.1.2.md README.md; do
    grep -Fx "./$path" "$RUNNER_TEMP/files.txt"
done
test "$(grep -Ec '^\./assets/images/boxart/.*\.png$' "$RUNNER_TEMP/files.txt")" -eq 2759
if grep -E '/back\.png$|/\.git(/|$)|^\./(filesystem|build|output)(/|$)|^\./[^/]+\.n64$' "$RUNNER_TEMP/files.txt"; then
    echo 'Unexpected build or artwork files in source archive' >&2
    exit 1
fi

cp "$rom" "$dist/sc64menu.n64"
cp LICENSE.md NOTICE ARTWORK.md ART_SOURCE_NOTICE.txt CHANGELOG.md BUILD-VERSIONS.md \
   LEEME.txt GUIA-1.1.2.md RELEASE-NOTES.md README.md README-upstream.md README-N64ever.md \
   assets/fonts/Atkinson-LICENSE.txt assets/fonts/Firple-LICENSE.txt "$dist/"
mkdir "$dist/Opcional"
cp "$RUNNER_TEMP/Classic-JP.font64" "$dist/Opcional/"
echo "73b5cae7c34ff7cabbccb330327a0980a70a117d0089841f36b1f70d0a24118b  $dist/Opcional/Classic-JP.font64" | sha256sum -c -
cp -R screenshots "$dist/"
cp BUILD-SOURCE.txt "$dist/SOURCE_COMMIT.txt"
cp "$RUNNER_TEMP/host-tests.txt" "$dist/HOST-TESTS.txt"
printf 'N64ever-LNR %s stable FULL SC64\nInternal version: v1.1.2-beta.1-FULL\nSource: %s\n' \
    "$LNR_VERSION" "$GITHUB_SHA" > "$dist/VERSION.txt"
(
    cd "$dist"
    find . -type f ! -name SHA256SUMS.txt -print0 | LC_ALL=C sort -z | xargs -0 sha256sum > SHA256SUMS.txt
    sha256sum -c SHA256SUMS.txt
    zip -qr "$release/$name-FULL-SC64.zip" ./*
)
cp RELEASE-NOTES.md "$release/"
(
    cd "$release"
    unzip -tq "$name-FULL-SC64.zip"
    test "$(unzip -p "$name-FULL-SC64.zip" sc64menu.n64 | sha256sum | cut -d' ' -f1)" = "$ROM_SHA"
    cmp RELEASE-NOTES.md <(unzip -p "$name-FULL-SC64.zip" RELEASE-NOTES.md)
    cmp RELEASE-NOTES.md <(tar -xOzf "$name-source.tar.gz" ./RELEASE-NOTES.md)
    sha256sum "$name-FULL-SC64.zip" "$name-source.tar.gz" | tee SHA256SUMS.txt
)
