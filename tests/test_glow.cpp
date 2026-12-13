// Who glows, and in what colour, when a follower cannot help someone up
// (core/Glow.h). No Skyrim.

#include "core/Glow.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace fhu;

namespace
{
constexpr ActorId kLydia = 0xA2C94, kJenassa = 0xE1BA9, kFaendal = 0x1348C;
} // namespace

TEST_CASE("too tired or resting glows green, too hurt glows red, nothing else glows", "[glow]")
{
    REQUIRE(GlowFor(NoHelp::Tired) == Glow::Tired);
    REQUIRE(GlowFor(NoHelp::Resting) == Glow::Tired);
    REQUIRE(GlowFor(NoHelp::Hurt) == Glow::Hurt);
    for (NoHelp why : {NoHelp::None, NoHelp::Self, NoHelp::Down, NoHelp::NotInFight, NoHelp::Busy,
                       NoHelp::SwitchedOff, NoHelp::NoDistance, NoHelp::TooFar, NoHelp::CannotBeDrawn})
        REQUIRE(GlowFor(why) == Glow::None);

    REQUIRE(GlowFor(HelpUpEnd::HelperHurt) == Glow::Hurt);
    for (HelpUpEnd end : {HelpUpEnd::None, HelpUpEnd::Raised, HelpUpEnd::AlreadyUp, HelpUpEnd::TargetGone,
                          HelpUpEnd::HelperDown, HelpUpEnd::Timeout, HelpUpEnd::Unreached, HelpUpEnd::CombatOver,
                          HelpUpEnd::Abandoned, HelpUpEnd::WalkedAway})
        REQUIRE(GlowFor(end) == Glow::None);
}

TEST_CASE("a follower glows once for a reason, not every tick it lasts", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    REQUIRE_FALSE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.5));
    REQUIRE_FALSE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 60.0));
}

TEST_CASE("no reason to glow never glows", "[glow]")
{
    GlowMemory memory;
    REQUIRE_FALSE(memory.ShouldGlow(kJenassa, kLydia, Glow::None, 10.0));
}

TEST_CASE("a new reason glows again, once the last glow is a while ago", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Hurt, 10.0 + GlowMemory::kGap));
}

TEST_CASE("a reason gone and back glows again", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    REQUIRE_FALSE(memory.ShouldGlow(kJenassa, kLydia, Glow::None, 11.0));
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 20.0));
}

TEST_CASE("a follower does not flicker: one glow in a gap, whoever it is for", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    // Another one down, the same follower too tired for them as well.
    REQUIRE_FALSE(memory.ShouldGlow(kFaendal, kLydia, Glow::Tired, 10.0));
    // A reason that changes inside the gap is passed over, not kept for later.
    REQUIRE_FALSE(memory.ShouldGlow(kJenassa, kLydia, Glow::Hurt, 11.0));
    REQUIRE_FALSE(memory.ShouldGlow(kJenassa, kLydia, Glow::Hurt, 30.0));
}

TEST_CASE("each follower has a gap of their own", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    REQUIRE(memory.ShouldGlow(kJenassa, kFaendal, Glow::Hurt, 10.0));
}

TEST_CASE("someone no longer down is forgotten: falling again glows again", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    memory.KeepOnly(std::vector<ActorId>{});
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 30.0));
}

TEST_CASE("those still down are kept", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    memory.KeepOnly(std::vector<ActorId>{kJenassa});
    REQUIRE_FALSE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 30.0));
}

TEST_CASE("cleared on a load: everything glows afresh", "[glow]")
{
    GlowMemory memory;
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 10.0));
    memory.Clear();
    REQUIRE(memory.ShouldGlow(kJenassa, kLydia, Glow::Tired, 1.0));
}
