#include "core/OwnFall.h"

namespace fhu
{

bool OwnFallOn(bool switchOn, bool defeatMod, bool brawl) noexcept
{
    return switchOn && !defeatMod && !brawl;
}

OwnFallEnd OwnFallWait::Step(bool down, bool helped, double now) noexcept
{
    if (!down)
    {
        Forget();
        return OwnFallEnd::None;
    }
    if (downSince_ < 0.0)
        downSince_ = now;
    // A helper on the way or by them holds the end off; once the wait is
    // over, the end comes the moment nobody is helping any more.
    if (ended_ || helped || now - downSince_ < kOwnFallWaitSeconds)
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
    ended_ = false;
}

} // namespace fhu
