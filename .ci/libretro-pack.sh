#!/usr/bin/env bash
set -euo pipefail

version="$(git show -s --date=format:%Y%m%d --format=%ad HEAD)-$(git rev-parse --short HEAD)"
if [[ ${GITHUB_REF_TYPE:-} == tag ]]; then
    version=${GITHUB_REF_NAME//\//-}
fi
case "$OS" in
    linux|android) extension=so ;;
    windows) extension=dll ;;
    *) echo "Unsupported libretro target: $OS" >&2; exit 1 ;;
esac
core="$BUILD_DIR/$EXTRA_PATH/romano_libretro.$extension"
test -s "$core"
printf 'Romano source: %s/tree/%s\nAfter checkout run git submodule update --init --recursive.\n' \
    "https://github.com/${GITHUB_REPOSITORY:-ProjectBarista/Romano}" "$(git rev-parse HEAD)" > "$BUILD_DIR/SOURCE.txt"
python3 -m zipfile -c "romano-libretro-$OS-$TARGET-$version.zip" \
    "$core" LICENSE.txt misc/licenses/gplv2.txt "$BUILD_DIR/SOURCE.txt"
