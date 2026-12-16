// Copyright 2026 Azahar Emulator Project and ProjectBarista contributors
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include "core/frontend/barista/gamepad.h"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <memory>
#include <barista/barista.hpp>
#include "audio_core/audio_types.h"
#include "common/logging/log.h"
#include "core/3ds.h"
#include "core/frontend/barista/media.h"

namespace Barista {
namespace {

struct Session {
    barista::GamePad pad;
    AudioResampler resampler;
    std::atomic_bool reset_audio{false};
};

// Configuration changes are serialized by the frontend. Each producer retains
// its own reference until the corresponding thread-safe SDK call returns.
std::atomic<std::shared_ptr<Session>> session;
std::atomic_bool game_active{false};
std::string requested_endpoint;
std::string open_error;
std::vector<u8> idle_frame;

std::string Endpoint(const std::string& configured) {
#ifdef _WIN32
    // A portable profile may contain a Linux path. Windows always uses service discovery.
    return {};
#else
    if (!configured.empty()) {
        return configured;
    }
    if (const char* path = std::getenv("BARISTA_MUG_SOCKET")) {
        return path;
    }
    return {};
#endif
}

void Start() {
    auto current = std::make_shared<Session>();
    auto& pad = current->pad;
    const auto rc = pad.Open(requested_endpoint.c_str());
    if (rc != BARISTA_OK) {
        open_error = barista_status_string(rc);
        LOG_ERROR(Frontend, "Could not open Barista session: {}", open_error);
        return;
    }
    open_error.clear();
    pad.SetActive(game_active.load());
    if (!idle_frame.empty()) {
        pad.SetIdleFrame({BARISTA_RGB24, Width, Height, idle_frame.data(), idle_frame.size(), 0});
    }
    session.store(std::move(current));
}

Common::Rectangle<u32> FitScreen(const Common::Rectangle<u32>& bounds, u32 source_width,
                                 u32 source_height) {
    const u32 bounds_width = bounds.GetWidth();
    const u32 bounds_height = bounds.GetHeight();
    if (bounds_width == 0 || bounds_height == 0 || source_width == 0 || source_height == 0)
        return bounds;

    u32 width = bounds_width;
    u32 height = bounds_height;
    if (static_cast<u64>(bounds_width) * source_height >
        static_cast<u64>(bounds_height) * source_width) {
        width = static_cast<u32>(static_cast<u64>(bounds_height) * source_width / source_height);
    } else {
        height = static_cast<u32>(static_cast<u64>(bounds_width) * source_height / source_width);
    }
    const u32 left = bounds.left + (bounds_width - width) / 2;
    const u32 top = bounds.top + (bounds_height - height) / 2;
    return {left, top, left + width, top + height};
}

} // namespace

void Initialize(std::vector<u8> idle_rgb, const std::string& endpoint, bool enabled) {
    idle_frame = std::move(idle_rgb);
    Reconfigure(endpoint, enabled);
}

void Reconfigure(const std::string& endpoint, bool enabled) {
    const auto path = Endpoint(endpoint);
    if (enabled && path == requested_endpoint && session.load()) {
        return;
    }
    session.store(nullptr);
    requested_endpoint = path;
    open_error.clear();
    if (enabled) {
        Start();
    }
}

void Reconnect() {
    if (auto current = session.load()) {
        current->reset_audio = true;
        current->pad.Reconnect();
    }
}

void Shutdown() {
    game_active = false;
    session.store(nullptr);
    idle_frame.clear();
}

void SetGameActive(bool active) {
    game_active = active;
    if (auto current = session.load()) {
        current->reset_audio = true;
        current->pad.SetActive(active);
    }
}

Status GetStatus() {
    Status status{};
    status.game_active = game_active;
    status.endpoint = requested_endpoint;
    status.rejection_reason = open_error;
    if (auto current = session.load()) {
        barista_stats stats{};
        barista_connection_info info{};
        current->pad.Stats(stats);
        current->pad.ConnectionInfo(info);
        status.connected = info.connected != 0;
        status.endpoint_available = info.endpoint_available != 0;
        status.endpoint = info.endpoint;
        status.rejection_reason = info.rejection_reason;
        status.frames_sent = stats.frames_sent;
        status.audio_chunks_sent = info.audio_chunks_sent;
        status.input_reports = stats.input_reports;
        status.last_input_ms_ago = info.last_input_ms_ago;
#ifndef _WIN32
        barista_app_info owner{};
        if (!status.connected &&
            barista::GamePad::AppInfo(owner, requested_endpoint.c_str()) == BARISTA_OK) {
            status.lock_holder =
                std::string{owner.name} + " (PID " + std::to_string(owner.pid) + ")";
        }
#endif
    }
    return status;
}

bool WantsFrame() {
    if (!game_active) {
        return false;
    }
    const auto current = session.load();
    if (!current || !current->pad.Connected()) {
        return false;
    }
    // Avoid GPU readbacks at uncapped emulator speeds.
    using Clock = std::chrono::steady_clock;
    static thread_local Clock::time_point last_frame{};
    const auto now = Clock::now();
    if (now - last_frame < std::chrono::milliseconds(14)) {
        return false;
    }
    last_frame = now;
    return true;
}

void SubmitFrame(std::span<const u8> rgb, unsigned width, unsigned height) {
    if (auto current = session.load(); current && game_active) {
        current->pad.SubmitVideo({BARISTA_RGB24, width, height, rgb.data(), rgb.size(), 0});
    }
}

void SubmitAudio(std::span<const std::array<s16, 2>> samples) {
    if (!game_active || samples.empty()) {
        return;
    }
    const auto current = session.load();
    if (!current) {
        return;
    }
    if (!current->pad.Connected()) {
        current->reset_audio = true;
        return;
    }
    // The emulator serializes all mixed DSP and CSND submissions under csnd_mutex.
    if (current->reset_audio.exchange(false)) {
        current->resampler = {};
    }
    current->resampler.Push(
        samples, AudioCore::native_sample_rate,
        [&](const s16* data, std::size_t frames) { current->pad.SubmitAudio(data, frames); });
}

bool ReadInput(Input& report) {
    if (!Settings::values.barista_enable_input.GetValue()) {
        return false;
    }
    const auto current = session.load();
    barista_input input{};
    if (!current || current->pad.ReadInput(input) != BARISTA_OK) {
        return false;
    }
    report.buttons = input.buttons;
    report.circle_pad = Stick(input, 0);
    report.c_stick = Stick(input, 2);
    report.pressed = input.touch_pressure != 0;
    report.touch_x = input.touch_x;
    report.touch_y = input.touch_y;
    // The 3DS expects acceleration in g with X pointing left and gyro in degrees per second.
    report.acceleration = {-input.acceleration_g[0], input.acceleration_g[1],
                           input.acceleration_g[2]};
    report.gyro = {-input.gyro_dps[2], input.gyro_dps[0], input.gyro_dps[1]};
    return true;
}

bool MapTouch(const Input& report, float& out_x, float& out_y) {
    if (!report.pressed) {
        return false;
    }
    const auto layout = GetLayout();
    const auto& b = layout.bottom_screen;
    return layout.bottom_screen_enabled && MapPosition(report.touch_x, report.touch_y, b.left,
                                                       b.top, b.right, b.bottom, out_x, out_y);
}

Layout::FramebufferLayout GetLayout() {
    const auto mode = Settings::values.barista_screen_mode.GetValue();
    Layout::FramebufferLayout layout{};
    layout.width = Width;
    layout.height = Height;
    layout.is_rotated = true;
    layout.render_3d_mode = Settings::StereoRenderOption::Off;

    switch (mode) {
    case Settings::BaristaScreenMode::BottomScreen:
        // Preserve the native 4:3 bottom-screen aspect ratio in the GamePad frame.
        layout.top_screen_enabled = false;
        layout.bottom_screen_enabled = true;
        layout.bottom_screen =
            FitScreen({0, 0, Width, 480}, Core::kScreenBottomWidth, Core::kScreenBottomHeight);
        layout.top_screen =
            FitScreen({0, 0, Width, 480}, Core::kScreenTopWidth, Core::kScreenTopHeight);
        break;

    case Settings::BaristaScreenMode::TopScreen:
        // Preserve the native 5:3 top-screen aspect ratio in the GamePad frame.
        layout.top_screen_enabled = true;
        layout.bottom_screen_enabled = false;
        layout.top_screen =
            FitScreen({0, 0, Width, 480}, Core::kScreenTopWidth, Core::kScreenTopHeight);
        layout.bottom_screen =
            FitScreen({0, 0, Width, 480}, Core::kScreenBottomWidth, Core::kScreenBottomHeight);
        break;

    case Settings::BaristaScreenMode::SideBySide:
        // Allocate 5:3 and 4:3 slots, then letterbox within each. The unused
        // area is left black by the Barista framebuffer clear.
        layout.top_screen_enabled = true;
        layout.bottom_screen_enabled = true;
        layout.top_screen =
            FitScreen({0, 0, Width * 5 / 9, 480}, Core::kScreenTopWidth, Core::kScreenTopHeight);
        layout.bottom_screen = FitScreen({Width * 5 / 9, 0, Width, 480}, Core::kScreenBottomWidth,
                                         Core::kScreenBottomHeight);
        break;

    case Settings::BaristaScreenMode::TopBottom:
        // Each screen retains its native aspect ratio; side margins are black.
        layout.top_screen_enabled = true;
        layout.bottom_screen_enabled = true;
        layout.top_screen =
            FitScreen({0, 0, Width, 240}, Core::kScreenTopWidth, Core::kScreenTopHeight);
        layout.bottom_screen =
            FitScreen({0, 240, Width, 480}, Core::kScreenBottomWidth, Core::kScreenBottomHeight);
        break;
    }

    return layout;
}

} // namespace Barista
