// Copyright 2026 Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include "input_common/barista.h"
#include "common/param_package.h"
#include "core/frontend/barista/gamepad.h"

#include <cmath>
#include <string>
#include <unordered_map>

namespace InputCommon {

namespace {

const std::unordered_map<std::string, Barista::Button> s_button_names = {
    {"a", Barista::Button::A},
    {"b", Barista::Button::B},
    {"x", Barista::Button::X},
    {"y", Barista::Button::Y},
    {"up", Barista::Button::Up},
    {"down", Barista::Button::Down},
    {"left", Barista::Button::Left},
    {"right", Barista::Button::Right},
    {"l", Barista::Button::L},
    {"r", Barista::Button::R},
    {"zl", Barista::Button::ZL},
    {"zr", Barista::Button::ZR},
    {"start", Barista::Button::Start},
    {"select", Barista::Button::Select},
    {"home", Barista::Button::Home},
    {"l3", Barista::Button::L3},
    {"r3", Barista::Button::R3},
    {"tv", Barista::Button::TV},
    {"sync", Barista::Button::Sync},
};

class BaristaButtonDevice : public Input::ButtonDevice {
public:
    explicit BaristaButtonDevice(Barista::Button button_) : button(button_) {}
    bool GetStatus() const override {
        Barista::Input report{};
        return Barista::ReadInput(report) && report.ButtonPressed(button);
    }

private:
    Barista::Button button;
};

class BaristaAnalogDevice : public Input::AnalogDevice {
public:
    explicit BaristaAnalogDevice(bool right_stick_) : right_stick(right_stick_) {}
    std::tuple<float, float> GetStatus() const override {
        Barista::Input report{};
        Barista::ReadInput(report);
        return right_stick ? report.c_stick : report.circle_pad;
    }

private:
    bool right_stick;
};

class BaristaTouchDevice : public Input::TouchDevice {
public:
    std::tuple<float, float, bool> GetStatus() const override {
        float x = 0.0f, y = 0.0f;
        Barista::Input report{};
        const bool pressed = Barista::ReadInput(report) && Barista::MapTouch(report, x, y);
        return {x, y, pressed};
    }
};

class BaristaMotionDevice : public Input::MotionDevice {
public:
    std::tuple<Common::Vec3<float>, Common::Vec3<float>> GetStatus() const override {
        Barista::Input report{};
        Barista::ReadInput(report);
        return {report.acceleration, report.gyro};
    }
};

class BaristaPoller : public Polling::DevicePoller {
public:
    explicit BaristaPoller(Polling::DeviceType type_) : type(type_) {}
    void Start() override {}
    void Stop() override {}

    Common::ParamPackage GetNextInput() override {
        Barista::Input report{};
        if (!Barista::ReadInput(report))
            return {};

        if (type == Polling::DeviceType::Button) {
            for (const auto& [name, btn] : s_button_names) {
                if (report.ButtonPressed(btn)) {
                    return Common::ParamPackage{
                        {"engine", "barista"},
                        {"button", name},
                    };
                }
            }
        } else if (type == Polling::DeviceType::Analog) {
            auto [lx, ly] = report.circle_pad;
            if (std::sqrt(lx * lx + ly * ly) > 0.5f) {
                return Common::ParamPackage{
                    {"engine", "barista"},
                    {"axis", "circle_pad"},
                };
            }
            auto [rx, ry] = report.c_stick;
            if (std::sqrt(rx * rx + ry * ry) > 0.5f) {
                return Common::ParamPackage{
                    {"engine", "barista"},
                    {"axis", "c_stick"},
                };
            }
        }
        return {};
    }

private:
    Polling::DeviceType type;
};

} // namespace

std::unique_ptr<Input::ButtonDevice> BaristaButtonFactory::Create(
    const Common::ParamPackage& params) {
    const auto button_str = params.Get("button", "a");
    auto it = s_button_names.find(button_str);
    if (it != s_button_names.end()) {
        return std::make_unique<BaristaButtonDevice>(it->second);
    }
    return std::make_unique<BaristaButtonDevice>(Barista::Button::A);
}

std::unique_ptr<Input::AnalogDevice> BaristaAnalogFactory::Create(
    const Common::ParamPackage& params) {
    const auto axis = params.Get("axis", "circle_pad");
    const bool is_right = (axis == "c_stick" || axis == "right");
    return std::make_unique<BaristaAnalogDevice>(is_right);
}

std::unique_ptr<Input::TouchDevice> BaristaTouchFactory::Create(
    const Common::ParamPackage& /*params*/) {
    return std::make_unique<BaristaTouchDevice>();
}

std::unique_ptr<Input::MotionDevice> BaristaMotionFactory::Create(
    const Common::ParamPackage& /*params*/) {
    return std::make_unique<BaristaMotionDevice>();
}

std::vector<std::unique_ptr<Polling::DevicePoller>> GetBaristaPollers(Polling::DeviceType type) {
    std::vector<std::unique_ptr<Polling::DevicePoller>> pollers;
    pollers.push_back(std::make_unique<BaristaPoller>(type));
    return pollers;
}

} // namespace InputCommon
