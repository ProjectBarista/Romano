// Copyright 2025-2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#include <httplib.h>
#include "citra_qt/romano_release.h"
#include "citra_qt/update_checker.h"
#include "common/logging/log.h"
#include "common/scm_rev.h"

std::optional<std::string> UpdateChecker::GetLatestRelease(bool include_prereleases) {
    if (!ParseVersion(Common::g_build_fullname)) {
        return {}; // Untagged development build.
    }

    httplib::Client client{"https://api.github.com"};
    client.set_connection_timeout(15);
    client.set_read_timeout(15);
    client.set_write_timeout(15);
    client.set_follow_location(false);

    // Only offer published releases from this fork. Download pages are opened by the GUI.
    const auto result = client.Get("/repos/ProjectBarista/Romano/releases?per_page=30",
                                   {{"User-Agent", "ProjectBarista-Romano"},
                                    {"Accept", "application/vnd.github+json"}});
    if (!result || result->status != 200) {
        LOG_WARNING(Frontend, "Could not check for Romano updates");
        return {};
    }
    return SelectRelease(result->body, Common::g_build_fullname, include_prereleases);
}
