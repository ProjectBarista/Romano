// Copyright 2025 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#pragma once

#include <string>

namespace UpdateChecker {
enum class Status { Error, NoReleases, Current, Available };

struct Result {
    Status status = Status::Error;
    std::string tag;
};

Result GetLatestRelease(bool include_prereleases);
} // namespace UpdateChecker
