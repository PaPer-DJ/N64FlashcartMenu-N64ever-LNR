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
test "$(stat -c %s "$rom")" = 43974656
grep -Fx "Release commit: $GITHUB_SHA" BUILD-SOURCE.txt
grep -Fx "Menu SHA256: $ROM_SHA" BUILD-SOURCE.txt

# Only the complete source archive carries the checked-out dependencies.
tar --exclude='./.git' --exclude='*/.git' --exclude='./output' --exclude='./build' \
    --exclude='./filesystem' --exclude='./.hosttools' --exclude='./.n64inst' \
    -czf "$release/$name-source.tar.gz" .
tar -tzf "$release/$name-source.tar.gz" > "$RUNNER_TEMP/files.txt"
for path in src/menu/views/games_grid.c src/menu/rumble.c src/menu/welcome.h \
    libdragon/Makefile src/libs/miniz/miniz.c src/libs/minimp3/minimp3.h src/libs/libspng/spng/spng.c \
    assets/fonts/PixelMplus12-Bold.ttf tools/pack_descriptions.c tests/reproduce_110b4.sh \
    tests/restore_full_110b4.py tests/run_beta2.sh BUILD-SOURCE.txt LICENSE.md NOTICE \
    ART_SOURCE_NOTICE.txt RELEASE-NOTES.md GUIA-1.1.0.md README.md; do
    grep -Fx "./$path" "$RUNNER_TEMP/files.txt"
done
test "$(grep -Ec '^\./assets/images/boxart/.*\.png$' "$RUNNER_TEMP/files.txt")" -eq 2759
if grep -E '/back\.png$|/\.git(/|$)|^\./(filesystem|build|output)(/|$)|^\./[^/]+\.n64$' "$RUNNER_TEMP/files.txt"; then
    echo 'Unexpected build or artwork files in source archive' >&2
    exit 1
fi

cp "$rom" "$dist/sc64menu.n64"
cp LICENSE.md NOTICE ARTWORK.md ART_SOURCE_NOTICE.txt CHANGELOG.md BUILD-VERSIONS.md \
   LEEME.txt GUIA-1.1.0.md RELEASE-NOTES.md README.md README-upstream.md README-N64ever.md \
   assets/fonts/PixelMplus-README.md assets/fonts/Firple-LICENSE.txt "$dist/"
cp BUILD-SOURCE.txt "$dist/SOURCE_COMMIT.txt"
cp "$RUNNER_TEMP/host-tests.txt" "$dist/HOST-TESTS.txt"
printf 'N64ever-LNR %s stable FULL SC64\nInternal version: v1.1.0-beta.4-FULL\nSource: %s\n' \
    "$LNR_VERSION" "$GITHUB_SHA" > "$dist/VERSION.txt"
(
    cd "$dist"
    echo "$ROM_SHA  sc64menu.n64" > SHA256SUMS.txt
    sha256sum -c SHA256SUMS.txt
    zip -q "$release/$name-FULL-SC64.zip" ./*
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
