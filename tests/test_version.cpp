#include "core/Version.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cctype>

TEST_CASE("version: the mod has a name")
{
    REQUIRE(fhu::kModName == "Follower Help Up");
}

// What the log's first line and the report say of the build that wrote them.
TEST_CASE("version: the build carries its version as numbers and dots")
{
    const std::string_view version = fhu::Version();
    REQUIRE_FALSE(version.empty());
    REQUIRE(std::isdigit(static_cast<unsigned char>(version.front())) != 0);
    REQUIRE(std::ranges::count(version, '.') == 2);
    REQUIRE(std::ranges::all_of(
        version, [](char c) { return c == '.' || std::isdigit(static_cast<unsigned char>(c)) != 0; }));
}
