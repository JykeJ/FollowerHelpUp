#include "core/OwnFall.h"

namespace fhu
{

bool OwnFallOn(bool switchOn, bool defeatMod, bool brawl, bool beast) noexcept
{
    return switchOn && !defeatMod && !brawl && !beast;
}

OwnFallEnd OwnFallWait::Step(const OwnFallSeen &seen, double now) noexcept
{
    if (!seen.down)
    {
        Forget();
        return OwnFallEnd::None;
    }
    if (downSince_ < 0.0)
        downSince_ = now;
    if (ended_)
        return OwnFallEnd::None;

    if (seen.partyFighting)
    {
        fought_ = true;
        calmSince_ = -1.0;
    }
    else if (calmSince_ < 0.0)
    {
        calmSince_ = now;
        calmStanding_ = seen.followerStanding;
    }
    // Someone has to have stood all through the calm: one the engine stands
    // up once it is over did not win it.
    if (!seen.partyFighting && !seen.followerStanding)
        calmStanding_ = false;
    if (!seen.partyDown)
        partyDownSince_ = -1.0;
    else if (partyDownSince_ < 0.0)
        partyDownSince_ = now;

    const double lain = now - downSince_;
    if (lain >= kOwnFallMaxSeconds)
        return Die(OwnFallDeath::Cap);
    // Every follower in the fight down as well, for a moment: nobody is left
    // to come, and a follower the engine stands up later is no rescue.
    if (partyDownSince_ >= 0.0 && now - partyDownSince_ >= kOwnFallWipeSeconds)
        return Die(OwnFallDeath::PartyDown);
    // Won: there was a fight, it is over, and someone of ours stood as it
    // ended and stands still. Without the fight it was a fall or a trap; with
    // nobody standing as it ended the enemies merely left the fallen, and the
    // engine stands a follower up out of combat by itself -- all stay deadly.
    const bool won = fought_ && !seen.partyFighting && calmStanding_ && seen.followerStanding;
    if (won && !stood_ && now - calmSince_ >= kOwnFallCalmSeconds)
    {
        stood_ = true;
        return OwnFallEnd::StandUp;
    }
    if (seen.helped || won || lain < kOwnFallWaitSeconds)
        return OwnFallEnd::None;
    return Die(OwnFallDeath::NobodyCame);
}

OwnFallEnd OwnFallWait::Die(OwnFallDeath why) noexcept
{
    ended_ = true;
    death_ = why;
    return OwnFallEnd::Die;
}

double OwnFallWait::Since(double now) const noexcept
{
    return downSince_ < 0.0 ? 0.0 : now - downSince_;
}

void OwnFallWait::Forget() noexcept
{
    downSince_ = -1.0;
    calmSince_ = -1.0;
    fought_ = false;
    calmStanding_ = false;
    partyDownSince_ = -1.0;
    death_ = OwnFallDeath::None;
    stood_ = false;
    ended_ = false;
}

} // namespace fhu
