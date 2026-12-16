#!/usr/bin/env bash
set -euo pipefail

commit=$(git rev-parse HEAD)
version="$(git show -s --date=format:%Y%m%d --format=%ad HEAD)-$(git rev-parse --short HEAD)"
tag=$(git describe --tags HEAD 2>/dev/null || echo unknown)
if [[ ${GITHUB_REF_TYPE:-} == tag ]]; then
    tag=$GITHUB_REF_NAME
    version=${tag//\//-}
fi
export prefix="romano-unified-source-$version"
mkdir -p artifacts
export work
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

# Archive the exact gitlinks. Never silently ship an incomplete source tree.
git submodule status --recursive > "$work/submodules"
if grep -E '^[-+U]' "$work/submodules"; then
    echo 'Source archive requires a recursive checkout at its pinned revisions.' >&2
    exit 1
fi
git archive --prefix="$prefix/" --output="$work/source.tar" "$commit"
git submodule foreach --quiet --recursive '
    git archive --prefix="$prefix/$displaypath/" --output="$work/dependency.tar" "$sha1" &&
    tar --concatenate --file="$work/source.tar" "$work/dependency.tar"
'

mkdir "$work/$prefix"
printf '%s\n' "$commit" > "$work/$prefix/GIT-COMMIT"
printf '%s\n' "$tag" > "$work/$prefix/GIT-TAG"
tar --append --file="$work/source.tar" --directory="$work" "$prefix/GIT-COMMIT" "$prefix/GIT-TAG"
xz -T0 -c "$work/source.tar" > "artifacts/$prefix.tar.xz"
(cd artifacts && sha256sum "$prefix.tar.xz" > "$prefix.tar.xz.sha256sum")
