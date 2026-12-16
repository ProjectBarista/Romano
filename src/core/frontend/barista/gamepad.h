// Copyright 2026 Azahar Emulator Project and ProjectBarista contributors
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <array>
#include <span>
#include <string>
#include <utility>
#include <vector>
#include "common/common_types.h"
#include "common/vector_math.h"
#include "core/frontend/framebuffer_layout.h"

namespace Barista {

struct Status {
    bool connected{};
    bool endpoint_available{};
    bool game_active{};
    std::string endpoint;
    u64 frames_sent{};
    u64 audio_chunks_sent{};
    u64 input_reports{};
    s64 last_input_ms_ago{-1};
    std::string rejection_reason;
    std::string lock_holder;
};

void Initialize(std::vector<u8> idle_rgb, const std::string& endpoint, bool enabled);
void Shutdown();
void SetGameActive(bool active);
bool WantsFrame();
void SubmitFrame(std::span<const u8> rgb, unsigned width, unsigned height);
void SubmitAudio(std::span<const std::array<s16, 2>> samples);
Status GetStatus();
void Reconfigure(const std::string& endpoint, bool enabled);
void Reconnect();

enum class Button : u32 {
    A = 0x8000,
    B = 0x4000,
    X = 0x2000,
    Y = 0x1000,
    Left = 0x800,
    Right = 0x400,
    Up = 0x200,
    Down = 0x100,
    ZL = 0x80,
    ZR = 0x40,
    L = 0x20,
    R = 0x10,
    Start = 0x8,
    Select = 0x4,
    Home = 0x2,
    Sync = 0x1,
    L3 = 0x800000,
    R3 = 0x400000,
    TV = 0x200000,
};

// One SDK snapshot per emulated HID tick, in the 3DS frontend's units.
struct Input {
    u32 buttons{};
    std::pair<float, float> circle_pad{};
    std::pair<float, float> c_stick{};
    bool pressed{};
    float touch_x{};
    float touch_y{};
    Common::Vec3<float> acceleration{};
    Common::Vec3<float> gyro{};

    bool ButtonPressed(Button button) const {
        return (buttons & static_cast<u32>(button)) != 0;
    }
};

bool ReadInput(Input& report);
bool MapTouch(const Input& report, float& out_x, float& out_y);
Layout::FramebufferLayout GetLayout();

} // namespace Barista
