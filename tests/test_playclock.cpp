// Seconds of play (core/PlayClock.h): real time that counts only while the
// game runs.

#include "core/PlayClock.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>

using fhu::kNoPulse;
using fhu::kPulseGap;
using fhu::PlayClock;
using fhu::PulseFelt;

TEST_CASE("play clock: time counts between two looks at a running game", "[playclock]")
{
    PlayClock clock;
    REQUIRE(clock.Seconds() == 0.0);
    // The first look has nothing before it. The real clock starts wherever.
    REQUIRE(clock.Advance(1000.0, true) == 0.0);
    REQUIRE(clock.Advance(1000.5, true) == Catch::Approx(0.5));
    REQUIRE(clock.Advance(1001.0, true) == Catch::Approx(1.0));
    REQUIRE(clock.Seconds() == Catch::Approx(1.0));
}

TEST_CASE("play clock: a paused game adds nothing, at either end of a step", "[playclock]")
{
    PlayClock clock;
    clock.Advance(0.0, true);
    clock.Advance(0.5, true);
    // Into a menu: the half second that ends in it is not counted, nor the
    // minute spent there, nor the half second that begins in it.
    REQUIRE(clock.Advance(1.0, false) == Catch::Approx(0.5));
    REQUIRE(clock.Advance(61.0, false) == Catch::Approx(0.5));
    REQUIRE(clock.Advance(61.5, true) == Catch::Approx(0.5));
    // Running again.
    REQUIRE(clock.Advance(62.0, true) == Catch::Approx(1.0));
}

TEST_CASE("play clock: a long gap between two looks adds one step at the most", "[playclock]")
{
    // Nobody looked for a minute -- the mod was asleep, or the game hung:
    // whatever is being timed does not leap a minute ahead.
    PlayClock clock;
    clock.Advance(0.0, true);
    REQUIRE(clock.Advance(60.0, true) == PlayClock::kLongestStep);
    REQUIRE(clock.Advance(60.25, true) == Catch::Approx(PlayClock::kLongestStep + 0.25));
}

TEST_CASE("play clock: a real clock that goes back, or is no number, adds nothing", "[playclock]")
{
    PlayClock clock;
    clock.Advance(10.0, true);
    REQUIRE(clock.Advance(9.0, true) == 0.0);
    // And it goes on from the new reading.
    REQUIRE(clock.Advance(9.5, true) == Catch::Approx(0.5));
    const double nan = std::numeric_limits<double>::quiet_NaN();
    REQUIRE(clock.Advance(nan, true) == Catch::Approx(0.5));
    REQUIRE(clock.Advance(10.0, true) == Catch::Approx(1.0));
}

TEST_CASE("pulse: a player updated a moment ago is a game that runs", "[playclock]")
{
    REQUIRE(PulseFelt(1000.0, 999.98, true));
    // Up to the gap, and a pulse taken a hair after the reading.
    REQUIRE(PulseFelt(1000.0, 1000.0 - kPulseGap, true));
    REQUIRE(PulseFelt(1000.0, 1000.01, true));
}

TEST_CASE("pulse: a game that does not update the player is not running, whatever it says", "[playclock]")
{
    // Seen in play 2026-12-12: the last update at :03.2, a look at :04.27
    // with no menu pausing the game -- and the mod began a help up.
    REQUIRE_FALSE(PulseFelt(4.27, 3.2, true));
    REQUIRE_FALSE(PulseFelt(1000.0, 1000.0 - kPulseGap - 0.01, true));
    // Never updated yet: a game just started, still at its first load.
    REQUIRE_FALSE(PulseFelt(1000.0, kNoPulse, true));
    // A reading that is no number feels nothing.
    REQUIRE_FALSE(PulseFelt(std::numeric_limits<double>::quiet_NaN(), 999.9, true));
    REQUIRE_FALSE(PulseFelt(1000.0, std::numeric_limits<double>::quiet_NaN(), true));
}

TEST_CASE("pulse: where it cannot be taken, the game's own word stands", "[playclock]")
{
    REQUIRE(PulseFelt(1000.0, kNoPulse, false));
    REQUIRE(PulseFelt(1000.0, 3.2, false));
}

TEST_CASE("pulse: a load in the middle of a help up adds nothing to it", "[playclock]")
{
    // The clock is told the game runs only while the pulse is felt: the
    // looks behind the fade count for nothing, the first one after it
    // starts the count again.
    PlayClock clock;
    double pulse = 10.0;
    clock.Advance(10.0, PulseFelt(10.0, pulse, true));
    pulse = 10.5;
    REQUIRE(clock.Advance(10.5, PulseFelt(10.5, pulse, true)) == Catch::Approx(0.5));
    // The load: no update for four seconds, a look every half second, the
    // first of them more than the gap after the last update.
    for (int look = 0; look < 8; ++look)
    {
        const double at = 11.1 + 0.5 * look;
        REQUIRE(clock.Advance(at, PulseFelt(at, pulse, true)) == Catch::Approx(0.5));
    }
    // The game goes on.
    pulse = 14.9;
    REQUIRE(clock.Advance(15.0, PulseFelt(15.0, pulse, true)) == Catch::Approx(0.5));
    pulse = 15.4;
    REQUIRE(clock.Advance(15.5, PulseFelt(15.5, pulse, true)) == Catch::Approx(1.0));
}
