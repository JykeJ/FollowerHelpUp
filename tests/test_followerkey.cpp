// The name a follower goes by in the save (core/FollowerKey.h).

#include "core/FollowerKey.h"

#include <catch2/catch_test_macros.hpp>

#include <string>

using fhu::FollowerKeyOf;
using fhu::FormOrigin;

namespace
{
constexpr FormOrigin kNowhere{};
}

TEST_CASE("follower key: the base record names them when a plugin defines it", "[followerkey]")
{
    // Lydia: base record A2C8E, placed as A2C94, both in Skyrim.esm.
    REQUIRE(FollowerKeyOf({"Skyrim.esm", 0xA2C8E}, {"Skyrim.esm", 0xA2C94}, 0x000A2C94) == "Skyrim.esm-A2C8E");
    // A copy made in the console: the same base, so the same key.
    REQUIRE(FollowerKeyOf({"Skyrim.esm", 0xA2C8E}, kNowhere, 0xFF000DE0) == "Skyrim.esm-A2C8E");
}

TEST_CASE("follower key: else the reference, else the id they have now", "[followerkey]")
{
    // Placed in the world, their record made up from a template.
    REQUIRE(FollowerKeyOf(kNowhere, {"Hirelings.esp", 0xD62}, 0x2A000D62) == "Hirelings.esp-D62");
    // Made at run time from a made-up record.
    REQUIRE(FollowerKeyOf(kNowhere, kNowhere, 0xFF000DE0) == "dynamic-FF000DE0");
    REQUIRE(FollowerKeyOf(kNowhere, kNowhere, 0) == "dynamic-00000000");
}

TEST_CASE("follower key: a file name outside plain ASCII still gives a key that survives the save", "[followerkey]")
{
    // A file name in the system's code page (here Cyrillic in Windows-1251):
    // every byte of the key is printable ASCII.
    const std::string key = FollowerKeyOf({"\xCB\xE8\xE4\xE8\xFF.esp", 0xD62}, kNowhere, 0);
    REQUIRE(key == "%CB%E8%E4%E8%FF.esp-D62");
    // The per cent sign is written out too, so two names never share a key.
    REQUIRE(FollowerKeyOf({"100%.esp", 0x1}, kNowhere, 0) == "100%25.esp-1");
    REQUIRE(FollowerKeyOf({"%CB.esp", 0x1}, kNowhere, 0) != FollowerKeyOf({"\xCB.esp", 0x1}, kNowhere, 0));
    // Spaces and the rest of plain ASCII stay as they are.
    REQUIRE(FollowerKeyOf({"Orb Of Divines.esp", 0xD62}, kNowhere, 0) == "Orb Of Divines.esp-D62");
}
