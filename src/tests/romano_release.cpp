// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ProjectBarista contributors

#include <catch2/catch_test_macros.hpp>

#include "citra_qt/romano_release.h"

TEST_CASE("Romano only offers a newer published release on the selected channel", "[updates]") {
    const std::string feed = R"([
        {"tag_name":"v1.10.0","draft":false,"prerelease":false},
        {"tag_name":"v1.2","draft":false,"prerelease":false},
        {"tag_name":"2.1.1-rc.3","draft":false,"prerelease":true},
        {"tag_name":"2.1.1-rc.2","draft":false,"prerelease":true},
        {"tag_name":"v4.0","draft":true,"prerelease":false},
        {"tag_name":"v5.0/other","draft":false,"prerelease":false},
        {"tag_name":null,"draft":false,"prerelease":false},
        {"tag_name":"v9.1","prerelease":false}
    ])";
    using UpdateChecker::SelectRelease;
    REQUIRE(SelectRelease(feed, "1.9", false) == "v1.10.0");
    REQUIRE(SelectRelease(feed, "v1.10", true) == "2.1.1-rc.3");
    REQUIRE(SelectRelease(feed, "1.10.0-rc1", false) == "v1.10.0");
    REQUIRE_FALSE(SelectRelease(feed, "v1.10", false));
    REQUIRE_FALSE(SelectRelease(feed, "v2.1.1", true));
    REQUIRE_FALSE(SelectRelease(feed, "a7a10ef", true));
    REQUIRE_FALSE(SelectRelease("invalid json", "1.1", true));
    REQUIRE_FALSE(SelectRelease("{}", "1.1", true));
}
