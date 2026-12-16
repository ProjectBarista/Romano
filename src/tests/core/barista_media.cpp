// Copyright 2026 ProjectBarista contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <vector>
#include "core/frontend/barista/media.h"

namespace {

void Check(bool result, const char* message) {
    if (!result) {
        std::fprintf(stderr, "%s\n", message);
        std::exit(1);
    }
}

void CheckSticks() {
    barista_input input{};
    input.sticks[0] = -32768;
    input.sticks[1] = 32767;
    input.sticks[2] = 32767;
    input.sticks[3] = -32768;
    Check(Barista::Stick(input, 0) == std::pair{-1.f, -1.f}, "Circle pad orientation");
    Check(Barista::Stick(input, 2) == std::pair{1.f, 1.f}, "C-stick orientation");
}

void CheckTouch() {
    float x{}, y{};
    // A 640 x 480 bottom screen centered in 854 visible pixels.
    Check(Barista::MapPosition(.5f, .5f, 107, 0, 747, 480, x, y) && x == .5f && y == .5f,
          "Bottom screen center");
    Check(!Barista::MapPosition(0.f, .5f, 107, 0, 747, 480, x, y), "Left pillarbox");
    Check(!Barista::MapPosition(.5f, .25f, 267, 240, 587, 480, x, y), "Upper screen");
    Check(Barista::MapPosition(.5f, 1.f, 267, 240, 587, 480, x, y) && y > .99f && y < 1.f,
          "Bottom edge must stay within the last 3DS pixel");
    Check(Barista::MapPosition(1.f, .5f, 474, 98, 854, 383, x, y) && x > .99f && x < 1.f,
          "GamePad right edge must exclude padding");
}

void CheckAudio() {
    constexpr unsigned native_rate = 32728;
    std::vector<Barista::AudioResampler::Stereo> input(native_rate);
    for (std::size_t i = 0; i < input.size(); ++i) {
        input[i] = {static_cast<std::int16_t>(i), static_cast<std::int16_t>(-int(i))};
    }
    auto convert = [&](std::size_t stride) {
        Barista::AudioResampler resampler;
        std::vector<std::int16_t> result;
        std::span samples{input};
        while (!samples.empty()) {
            const auto count = std::min(stride, samples.size());
            resampler.Push(samples.first(count), native_rate,
                           [&](const std::int16_t* data, std::size_t frames) {
                               Check(frames > 0 && frames <= 4800, "Invalid SDK audio packet");
                               result.insert(result.end(), data, data + frames * 2);
                           });
            samples = samples.subspan(count);
        }
        return result;
    };
    const auto mixed = convert(160);
    Check(mixed.size() == 48000 * 2, "48 kHz stereo duration");
    Check(mixed.back() < -32720 && mixed[mixed.size() - 2] > 32720, "Stereo channel order");
    Check(mixed == convert(1), "Single-sample DSP calls must preserve interpolation");
    Check(mixed == convert(4096), "Large CSND chunks must preserve interpolation");
}

} // namespace

int main() {
    CheckSticks();
    CheckTouch();
    CheckAudio();
    return 0;
}
