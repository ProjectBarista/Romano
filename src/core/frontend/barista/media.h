// Copyright 2026 ProjectBarista contributors
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <barista/barista.h>

namespace Barista {

constexpr unsigned Width = 854;
constexpr unsigned Height = 480;
constexpr unsigned AudioRate = 48000;

inline std::pair<float, float> Stick(const barista_input& input, std::size_t index) {
    // The SDK normalizes Y downwards, while the 3DS circle pad is positive up.
    return {std::clamp(input.sticks[index] / 32767.f, -1.f, 1.f),
            std::clamp(-input.sticks[index + 1] / 32767.f, -1.f, 1.f)};
}

inline bool MapPosition(float x, float y, unsigned left, unsigned top, unsigned right,
                        unsigned bottom, float& out_x, float& out_y) {
    // Clamp the physical edges to the last visible pixel, outside the ten padded columns.
    const float px = std::min(x * Width, float(Width - 1));
    const float py = std::min(y * Height, float(Height - 1));
    if (px < left || px >= right || py < top || py >= bottom) {
        return false;
    }
    out_x = (px - left) / (right - left);
    out_y = (py - top) / (bottom - top);
    return true;
}

// Keep the fractional position across DSP calls, including single-sample CSND updates.
class AudioResampler {
public:
    using Stereo = std::array<std::int16_t, 2>;

    template <typename Submit>
    void Push(std::span<const Stereo> samples, unsigned sample_rate, Submit&& submit) {
        for (const auto& sample : samples) {
            if (!started) {
                previous = sample;
                started = true;
            }
            while (phase < AudioRate) {
                for (std::size_t ch = 0; ch < 2; ++ch) {
                    const auto delta = static_cast<std::int64_t>(sample[ch]) - previous[ch];
                    output[used++] =
                        static_cast<std::int16_t>(previous[ch] + delta * phase / AudioRate);
                }
                phase += sample_rate;
                if (used == output.size()) {
                    submit(output.data(), used / 2);
                    used = 0;
                }
            }
            phase -= AudioRate;
            previous = sample;
        }
    }

private:
    // Five milliseconds per submission, well below the SDK's 100 ms limit.
    std::array<std::int16_t, AudioRate / 200 * 2> output{};
    std::size_t used{};
    unsigned phase{};
    Stereo previous{};
    bool started{};
};

} // namespace Barista
