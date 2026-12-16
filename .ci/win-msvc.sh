#!/bin/bash -ex

mkdir build && cd build

if [ "$GITHUB_REF_TYPE" == "tag" ]; then
	export EXTRA_CMAKE_FLAGS=(-DENABLE_QT_UPDATE_CHECKER=ON)
fi

cmake .. -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER_LAUNCHER=ccache \
    -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
    -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake \
    -DVCPKG_TARGET_TRIPLET=x64-windows-release \
    -DENABLE_DISCORD_RPC=OFF \
    -DENABLE_BARISTA=ON \
	"${EXTRA_CMAKE_FLAGS[@]}"
ninja
ninja bundle
strip -s bundle/*.exe
mkdir -p bundle/licenses/libbarista
cp ../LICENSE.txt bundle/licenses/
cp ../externals/libbarista/{LICENSE,NOTICE.md} bundle/licenses/libbarista/

ccache -s -v

ctest --output-on-failure -C Release
