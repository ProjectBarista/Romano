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
    using UpdateChecker::Status;
    const auto newer = SelectRelease(feed, "1.9", false);
    REQUIRE(newer.status == Status::Available);
    REQUIRE(newer.tag == "v1.10.0");
    REQUIRE(SelectRelease(feed, "v1.10", true).tag == "2.1.1-rc.3");
    REQUIRE(SelectRelease(feed, "1.10.0-rc1", false).status == Status::Available);
    REQUIRE(SelectRelease(feed, "v1.10", false).status == Status::Current);
    REQUIRE(SelectRelease(feed, "v2.1.1", true).status == Status::Current);
    REQUIRE(SelectRelease(feed, "a7a10ef", true).status == Status::Error);
    REQUIRE(SelectRelease("invalid json", "1.1", true).status == Status::Error);
    REQUIRE(SelectRelease("{}", "1.1", true).status == Status::Error);
    REQUIRE(SelectRelease("[]", "v1.0", false).status == Status::NoReleases);
}

TEST_CASE("Romano development builds compare publication times on the selected channel", "[updates]") {
    using UpdateChecker::SelectRelease;
    using UpdateChecker::Status;
    constexpr auto feed = R"([
        {"tag_name":"v1.0","draft":false,"prerelease":false,"published_at":"2026-01-01T00:00:00Z"},
        {"tag_name":"v1.1-rc1","draft":false,"prerelease":true,"published_at":"2026-02-01T00:00:00Z"},
        {"tag_name":"v4.0","draft":true,"prerelease":false,"published_at":"2027-01-01T00:00:00Z"}
    ])";
    constexpr auto built = "2026-01-20T00:00:00Z";
    REQUIRE(SelectRelease(feed, "b89f930", false, built).status == Status::Current);
    REQUIRE(SelectRelease(feed, "b89f930", true, built).status == Status::Available);
    REQUIRE(SelectRelease(feed, "b89f930", true, built).tag == "v1.1-rc1");
    REQUIRE(SelectRelease(feed, "b89f930", false, "2025-12-10T00:00:00Z").status ==
            Status::Available);
    REQUIRE(SelectRelease(feed, "b89f930", false, "2026-01-01T00:00:00Z").status == Status::Current);
    REQUIRE(SelectRelease("[]", "b89f930", false, built).status == Status::NoReleases);
    REQUIRE(SelectRelease("[{}]", "b89f930", false, built).status == Status::Error);
    REQUIRE(SelectRelease(feed, "v2.0", true, "2025-01-01T00:00:00Z").status == Status::Current);
}
