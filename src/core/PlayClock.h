#pragma once
// Seconds of play: the time everything in a help up is measured in. Real
// time, counted only while the game runs -- a menu, a pause or a load screen
// adds nothing, so an attempt interrupted by the inventory is exactly as old
// when the game goes on.
//
// The game side tells it, as often as it looks at the game, what a steady
// real clock says and whether the game is running (game/PlayTime.cpp); what
// counts is decided here, where it is tested. No Skyrim.

namespace fhu
{

class PlayClock
{
  public:
    // The most one step may add. The game is looked at about twice a second;
    // a step much longer than that is a hitch or a stretch nobody was
    // looking, and nothing timed should leap over it.
    static constexpr double kLongestStep = 1.0;

    // What the real clock reads now, in seconds from wherever it likes, and
    // whether the game is running. The time since the last reading counts if
    // the game was running at both ends of it. Returns the seconds of play
    // so far.
    double Advance(double realSeconds, bool running) noexcept;

    [[nodiscard]] double Seconds() const noexcept
    {
        return played_;
    }

  private:
    double played_{0.0};
    double lastReal_{0.0};
    bool lastRunning_{false};
    bool read_{false};
};

// The game's pulse: the player's own update, once a frame while the world is
// really being stepped. A game that says it is not paused may still not be
// running -- the last moments of a load, behind the fade, when the player
// is not updated yet (seen 2026-12-12: the mod began a help up a second
// before the game went on, and in a game that never came out of its load,
// went through a whole one). So the game counts as running only while the
// pulse is felt.
//
// How long ago the last update may have been: well over a frame of the
// slowest game, well under the half second between two looks.
inline constexpr double kPulseGap = 0.5;
// The time of a pulse that never was.
inline constexpr double kNoPulse = -1.0;

// Whether the pulse is felt at `realSeconds`, the last update having been at
// `lastPulseAt` on the same clock. Where the pulse cannot be taken at all
// (`known` false: no hook on this runtime) it is taken on trust.
[[nodiscard]] bool PulseFelt(double realSeconds, double lastPulseAt, bool known) noexcept;

} // namespace fhu
