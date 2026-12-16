#!/usr/bin/env bash
set -euo pipefail

tag=$(git rev-parse --short HEAD)
if [[ ${GITHUB_REF_TYPE:-} == tag ]]; then
    tag=${GITHUB_REF_NAME//\//-}
fi

docker build -f docker/romano-room/Dockerfile -t "romano-room:$tag" .
mkdir -p build
filename="romano-room-$TARGET-$tag.dockerimage"
docker save --output "build/$filename" "romano-room:$tag"
if [[ -n ${GITHUB_ENV:-} ]]; then
    echo "DOCKER_IMAGE_PATH=artifacts/$filename" >> "$GITHUB_ENV"
fi
