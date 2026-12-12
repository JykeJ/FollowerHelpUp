#include "core/PlayClock.h"

#include <algorithm>
#include <cmath>

namespace fhu
{

double PlayClock::Advance(double realSeconds, bool running) noexcept
{
    // A reading that is no number is no reading: the next good one is
    // measured from the last good one.
    if (!std::isfinite(realSeconds))
        return played_;

    if (read_ && running && lastRunning_)
    {
        const double step = realSeconds - lastReal_;
        if (step > 0.0)
            played_ += (std::min)(step, kLongestStep);
    }
    lastReal_ = realSeconds;
    lastRunning_ = running;
    read_ = true;
    return played_;
}

bool PulseFelt(double realSeconds, double lastPulseAt, bool known) noexcept
{
    if (!known)
        return true;
    if (!std::isfinite(realSeconds) || !std::isfinite(lastPulseAt) || lastPulseAt < 0.0)
        return false;
    // A pulse taken a hair after the reading is as good as one before it.
    return realSeconds - lastPulseAt <= kPulseGap;
}

} // namespace fhu
