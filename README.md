<p align="center">
  <img src="dist/romano.svg" width="128" alt="Romano">
</p>

# Romano

[![Romano desktop](https://github.com/ProjectBarista/Romano/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/ProjectBarista/Romano/actions/workflows/build.yml)

Romano is ProjectBarista’s Nintendo 3DS emulator for Windows and Linux. It builds on [Azahar](https://github.com/azahar-emu/azahar) and Citra. Play on your PC, or use a Wii U GamePad as the second screen and controller.

## Using a GamePad

1. Pair your GamePad in [Barista](https://github.com/ProjectBarista/Barista) using a compatible Wi-Fi adapter. Select **Screen + controller**.
2. In Romano, open **Emulation → Configure → Barista**. Enable the integration and choose whether to use the GamePad’s buttons, sticks, touch and motion.
3. Choose **Bottom Screen** to put the touchscreen on the GamePad. You can also show the top screen or both screens, side by side or stacked. Start a game to stream video and audio.

Windows discovers the local service automatically. On Linux, leave the socket field blank for automatic discovery. The Barista tab shows the connection, the app holding the GamePad and stream counters. If another emulator is using the GamePad, disconnect it there before reconnecting in Romano.

Romano uses its own settings and data directories. If it finds an existing Azahar profile on first launch, it offers to copy it. Keep a backup of saves before importing. Portable installations can use a `user` folder beside the executable.

## Builds

[GitHub Actions](https://github.com/ProjectBarista/Romano/actions/workflows/build.yml) produces a Windows x64 archive, a Linux x86-64 AppImage and a source archive with pinned dependencies. It also checks Linux ARM64. macOS builds are paused. Tagged desktop builds check [Romano releases](https://github.com/ProjectBarista/Romano/releases) for updates.

Clone recursively to get the pinned [libbarista](https://github.com/ProjectBarista/libbarista) SDK and other dependencies. The desktop build links the client statically. Barista runs separately.

```sh
git clone --recurse-submodules https://github.com/ProjectBarista/Romano.git
cd Romano
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DENABLE_BARISTA=ON
cmake --build build
ctest --test-dir build -C Release --output-on-failure
```

Use CMake 3.25 or newer, a C++20 compiler, Qt 6 and the graphics and audio dependencies for your platform. See the [build workflow](.github/workflows/build.yml), [Linux build script](.ci/linux.sh) and [Windows MSVC build script](.ci/win-msvc.sh) for the CI environments. The Windows client needs the Windows SDK with C++/WinRT. If FFmpeg 7 is unavailable, configure with `-DENABLE_FFMPEG=OFF` to omit recording. Use `-DENABLE_BARISTA=OFF` for a build without GamePad support.

## Android

The [Android workflow](https://github.com/ProjectBarista/Romano/actions/workflows/android.yml) checks APKs separately. The standard package is `io.github.projectbarista.romano`. The Play variant adds `.googleplay`. Both can coexist with Azahar. CI uses a development signing key. Android builds leave GamePad support and automatic update checks off.

## Development and credits

Use `main` for Romano development. The `upstream` branch tracks unmodified Azahar history for comparison and cherry-picking. Please read [Contributing](CONTRIBUTING.md) and the [AI policy](AI-POLICY.md) before submitting changes. Report Romano-specific bugs [here](https://github.com/ProjectBarista/Romano/issues).

Romano continues the work of the Azahar, Lime3DS and Citra contributors. The emulator is distributed under [GPL version 3 or later](LICENSE.txt). Individual files and bundled dependencies retain their notices and licenses, including [libbarista’s 0BSD license](https://github.com/ProjectBarista/libbarista/blob/642bafcfccba8cf9480280308f96cbe47c0aa7fc/LICENSE).

Romano is an independent project. It is unaffiliated with Nintendo and the upstream projects.
