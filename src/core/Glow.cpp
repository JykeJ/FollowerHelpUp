#include "core/Glow.h"

#include <algorithm>

namespace fhu
{

Glow GlowFor(NoHelp why) noexcept
{
    switch (why)
    {
    case NoHelp::Tired:
    case NoHelp::Resting:
        return Glow::Tired;
    case NoHelp::Hurt:
        return Glow::Hurt;
    default:
        return Glow::None;
    }
}

Glow GlowFor(HelpUpEnd end) noexcept
{
    return end == HelpUpEnd::HelperHurt ? Glow::Hurt : Glow::None;
}

bool HoldGlows(const HelpUpState &state) noexcept
{
    return !state.walking && state.inReach;
}

bool GlowMemory::ShouldGlow(ActorId fallen, ActorId helper, Glow glow, double now)
{
    auto pair = std::ranges::find_if(m_pairs, [&](const Pair &p) { return p.fallen == fallen && p.helper == helper; });
    if (pair == m_pairs.end())
    {
        if (glow == Glow::None)
            return false;
        m_pairs.push_back({fallen, helper, Glow::None});
        pair = std::prev(m_pairs.end());
    }
    if (pair->glow == glow)
        return false;
    pair->glow = glow;
    if (glow == Glow::None)
        return false;

    auto last = std::ranges::find(m_last, helper, &Last::helper);
    if (last != m_last.end() && now - last->at < kGap)
        return false;
    if (last == m_last.end())
        m_last.push_back({helper, now});
    else
        last->at = now;
    return true;
}

void GlowMemory::KeepOnly(std::span<const ActorId> fallen)
{
    std::erase_if(m_pairs, [&](const Pair &p) { return std::ranges::find(fallen, p.fallen) == fallen.end(); });
}

void GlowMemory::Clear() noexcept
{
    m_pairs.clear();
    m_last.clear();
}

} // namespace fhu
