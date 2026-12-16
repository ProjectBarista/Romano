// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ProjectBarista contributors

#pragma once

#include <array>
#include <charconv>
#include <optional>
#include <string>
#include <string_view>
#include <json.hpp>

namespace UpdateChecker {

// Compare release components numerically, including on upgrades such as v1.9 -> v1.10.
// Sort a final release after test, alpha, beta and rc builds with the same version.
using Version = std::array<unsigned, 5>;

inline std::optional<Version> ParseVersion(std::string_view tag) {
    if (tag.starts_with('v')) {
        tag.remove_prefix(1);
    }
    const auto number = [&tag](unsigned& out) {
        if (tag.empty()) {
            return false;
        }
        const auto [end, error] = std::from_chars(tag.data(), tag.data() + tag.size(), out);
        if (error != std::errc{} || (tag.front() == '0' && end - tag.data() > 1)) {
            return false;
        }
        tag.remove_prefix(end - tag.data());
        return true;
    };
    Version version{0, 0, 0, 4, 0};
    if (!number(version[0]) || !tag.starts_with('.')) {
        return {};
    }
    tag.remove_prefix(1);
    if (!number(version[1])) {
        return {};
    }
    if (tag.starts_with('.')) {
        tag.remove_prefix(1);
        if (!number(version[2])) {
            return {};
        }
    }
    if (tag.empty()) {
        return version;
    }
    constexpr std::array<std::string_view, 4> stages{"-test", "-alpha", "-beta", "-rc"};
    for (unsigned i = 0; i < stages.size(); ++i) {
        if (!tag.starts_with(stages[i])) {
            continue;
        }
        version[3] = i;
        tag.remove_prefix(stages[i].size());
        if (tag.empty()) {
            return version;
        }
        if (tag.starts_with('.')) {
            tag.remove_prefix(1);
        }
        if (number(version[4]) && tag.empty()) {
            return version;
        }
        return {};
    }
    return {};
}

inline std::optional<std::string> SelectRelease(const std::string& body, std::string_view current,
                                                bool include_prereleases) {
    auto highest = ParseVersion(current);
    if (!highest) {
        return {};
    }
    const auto releases = nlohmann::json::parse(body, nullptr, false);
    if (!releases.is_array()) {
        return {};
    }
    std::optional<std::string> selected;
    for (const auto& release : releases) {
        const auto tag = release.find("tag_name");
        const auto draft = release.find("draft");
        const auto prerelease = release.find("prerelease");
        if (tag == release.end() || !tag->is_string() || draft == release.end() ||
            *draft != false || prerelease == release.end() || !prerelease->is_boolean()) {
            continue;
        }
        const auto& name = tag->get_ref<const std::string&>();
        const auto version = ParseVersion(name);
        if (!version || *version <= *highest ||
            (!include_prereleases && (prerelease->get<bool>() || (*version)[3] != 4))) {
            continue;
        }
        highest = version;
        selected = name;
    }
    return selected;
}

} // namespace UpdateChecker
