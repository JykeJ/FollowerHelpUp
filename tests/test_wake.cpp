// When the mod looks at the game at all: only after something asked it to
// (core/Wake.h). No Skyrim.

#include "core/Wake.h"

#include <catch2/catch_test_macros.hpp>

using namespace fhu;

TEST_CASE("the mod starts awake, for one look at the game it finds itself in", "[wake]")
{
    Wake wake;
    REQUIRE(wake.Awake());
}

TEST_CASE("a look that found nothing to do puts it to sleep; a follower going down wakes it", "[wake]")
{
    Wake wake;
    const auto mark = wake.Mark();
    wake.RestIfQuiet(mark);
    REQUIRE_FALSE(wake.Awake());
    // Asleep stays asleep, however long.
    REQUIRE_FALSE(wake.Awake());

    wake.Rouse();
    REQUIRE(wake.Awake());
}

TEST_CASE("a follower who goes down while a look is under way is not slept through", "[wake]")
{
    Wake wake;
    const auto mark = wake.Mark();
    // The look sees nobody down; before it ends, someone goes down.
    wake.Rouse();
    wake.RestIfQuiet(mark);
    REQUIRE(wake.Awake());

    // The next look starts from there, and with nothing new may rest.
    const auto next = wake.Mark();
    wake.RestIfQuiet(next);
    REQUIRE_FALSE(wake.Awake());
}

TEST_CASE("being roused twice is being roused", "[wake]")
{
    Wake wake;
    wake.RestIfQuiet(wake.Mark());
    wake.Rouse();
    wake.Rouse();
    REQUIRE(wake.Awake());
    wake.RestIfQuiet(wake.Mark());
    REQUIRE_FALSE(wake.Awake());
}
