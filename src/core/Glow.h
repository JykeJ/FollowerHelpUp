#pragma once
// A short glow on a follower who cannot help someone up: green, the colour of
// the stamina bar, when they are too tired for it; red, the colour of the
// health bar, when they are too hurt -- at the start, or let go on the way.
// Once for each reason, never a light that stays on. No Skyrim.

#include "core/Choose.h"
#include "core/HelpUp.h"
#include "core/Ids.h"

#include <cstdint>
#include <span>
#include <vector>

namespace fhu
{

enum class Glow : std::uint8_t
{
    None,
    Tired, // green: not the stamina a raise costs, or fighting on after an attempt
    Hurt,  // red: their own health too low to go, or to go on
    Lifting // gold: helper and fallen, while the moment by them adds up
};

[[nodiscard]] Glow GlowFor(NoHelp why) noexcept;
[[nodiscard]] Glow GlowFor(HelpUpEnd end) noexcept;

// Whether a help up glows gold on both now: the helper by the fallen, within
// reach. Not on the way over; a knock does not let go (the ring shows that),
// a step away does, and it comes back on the next step within reach.
[[nodiscard]] bool HoldGlows(const HelpUpState &state) noexcept;

// What has glowed already, so that a reason glows once and a follower does
// not flicker.
class GlowMemory
{
public:
    // A follower glows at most once in this many seconds, whoever it is for.
    static constexpr double kGap = 4.0;

    // Whether `helper` glows now, for `fallen`, with `glow`. Each pair glows
    // once per reason: again only when the reason has changed, or gone and
    // come back. A reason that turns up inside the gap is passed over for good.
    [[nodiscard]] bool ShouldGlow(ActorId fallen, ActorId helper, Glow glow, double now);

    // Forgets those no longer down, or no longer waiting: falling again glows again.
    void KeepOnly(std::span<const ActorId> fallen);

    // A load or a new game.
    void Clear() noexcept;

private:
    struct Pair
    {
        ActorId fallen{0};
        ActorId helper{0};
        Glow glow{Glow::None};
    };
    struct Last
    {
        ActorId helper{0};
        double at{0.0};
    };
    std::vector<Pair> m_pairs;
    std::vector<Last> m_last;
};

} // namespace fhu
