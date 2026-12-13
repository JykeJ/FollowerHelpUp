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

    const double lain = now - downSince_;
    if (lain >= kOwnFallMaxSeconds)
    {
        ended_ = true;
        return OwnFallEnd::Die;
    }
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
    ended_ = true;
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
    stood_ = false;
    ended_ = false;
}

} // namespace fhu
