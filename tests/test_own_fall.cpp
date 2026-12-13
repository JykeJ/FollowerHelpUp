// The player's own fall, for those with no death-alternative mod
// (core/OwnFall.h): when it is on at all, and when the wait for a helper
// ends. No Skyrim.

#include "core/OwnFall.h"

#include <catch2/catch_test_macros.hpp>

using namespace fhu;

TEST_CASE("the own fall is on only when asked for, with no defeat mod and outside a brawl", "[ownfall]")
{
    REQUIRE(OwnFallOn(/*switchOn*/ true, /*defeatMod*/ false, /*brawl*/ false));
    REQUIRE_FALSE(OwnFallOn(false, false, false));
    // Another mod decides what a fall is: two writers of one flag fight.
    REQUIRE_FALSE(OwnFallOn(true, true, false));
    // A vanilla brawl puts the player down itself, and that is not a death.
    REQUIRE_FALSE(OwnFallOn(true, false, true));
}

TEST_CASE("nobody came in time: the player dies; a raise or a stand-up starts the wait over", "[ownfall]")
{
    OwnFallWait wait;
    REQUIRE(wait.Step(/*down*/ true, /*helped*/ false, 100.0) == OwnFallEnd::None);
    REQUIRE(wait.Step(true, false, 100.0 + kOwnFallWaitSeconds - 0.5) == OwnFallEnd::None);
    REQUIRE(wait.Step(true, false, 100.0 + kOwnFallWaitSeconds) == OwnFallEnd::Die);

    // Up again: the next fall waits the whole time afresh.
    OwnFallWait fresh;
    REQUIRE(fresh.Step(true, false, 0.0) == OwnFallEnd::None);
    REQUIRE(fresh.Step(false, false, 5.0) == OwnFallEnd::None);
    REQUIRE(fresh.Step(true, false, 10.0) == OwnFallEnd::None);
    REQUIRE(fresh.Step(true, false, 10.0 + kOwnFallWaitSeconds - 0.5) == OwnFallEnd::None);
}

TEST_CASE("a helper on the way or by them holds the end off until they give up", "[ownfall]")
{
    OwnFallWait wait;
    REQUIRE(wait.Step(true, false, 0.0) == OwnFallEnd::None);
    REQUIRE(wait.Step(true, true, kOwnFallWaitSeconds + 3.0) == OwnFallEnd::None);
    // The helper gave up (too hurt, knocked away for good): the wait is long over.
    REQUIRE(wait.Step(true, false, kOwnFallWaitSeconds + 4.0) == OwnFallEnd::Die);
}

TEST_CASE("a death is said once; the wait only counts while the player lies there", "[ownfall]")
{
    OwnFallWait wait;
    REQUIRE(wait.Step(true, false, 0.0) == OwnFallEnd::None);
    REQUIRE(wait.Step(true, false, kOwnFallWaitSeconds) == OwnFallEnd::Die);
    REQUIRE(wait.Step(true, false, kOwnFallWaitSeconds + 0.5) == OwnFallEnd::None);

    // Forgotten on a load: a player loaded lying down waits from the load.
    OwnFallWait loaded;
    REQUIRE(loaded.Step(true, false, 0.0) == OwnFallEnd::None);
    loaded.Forget();
    REQUIRE(loaded.Step(true, false, kOwnFallWaitSeconds) == OwnFallEnd::None);
    REQUIRE(loaded.Since(kOwnFallWaitSeconds + 1.0) == 1.0);
}
