#pragma once
// The player's own fall, for a game with no death-alternative mod: the
// player goes down into the engine's bleedout as a follower does, followers
// help them up as they help each other, and if nobody comes in time the
// player dies after all. This is the rule of it; the flag that keeps the
// player alive is the game side's (game/OwnFall.h). No Skyrim.

namespace fhu
{

// Whether the own fall is on: the menu's switch, no death-alternative mod
// in the load order (any it knows, supported or not: two writers of one flag
// fight), and no vanilla brawl running (a brawl puts the player down itself).
[[nodiscard]] bool OwnFallOn(bool switchOn, bool defeatMod, bool brawl) noexcept;

// How long the player may lie there with no helper on the way or by them
// before they die after all. A follower runs over and stands by them for 3 s
// in a usual fall; this leaves room for one who must come from afar.
inline constexpr double kOwnFallWaitSeconds = 20.0;

enum class OwnFallEnd
{
    None,
    Die, // the wait is over and nobody is helping: once per fall
};

class OwnFallWait
{
  public:
    // Each look: whether the player is down now, whether a helper is on the
    // way or by them, and the mod's clock.
    [[nodiscard]] OwnFallEnd Step(bool down, bool helped, double now) noexcept;

    // How long the player has lain there, by `now`; 0 when not down.
    [[nodiscard]] double Since(double now) const noexcept;

    // A load or a new game: whatever lay there before is gone.
    void Forget() noexcept;

  private:
    double downSince_{-1.0};
    bool ended_{false};
};

} // namespace fhu
