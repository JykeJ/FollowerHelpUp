#pragma once
// The game's pulse (core/PlayClock.h): the player's own update, once a frame
// while the world is really being stepped. One vtable slot, gone with the
// DLL. Whoever needs something done once a frame on the game thread is
// called from here -- the help up ring puts its point on the screen
// (game/HelpUpRing.h).

namespace fhu::game
{

// Once, after the game's data is loaded. Not on VR, whose slot is another:
// the pulse is then not known and the game's own word stands.
void InstallPlayerPulse();

// Whether the pulse can be taken at all on this runtime.
[[nodiscard]] bool PlayerPulseKnown() noexcept;

// When the player was last updated, in seconds of the steady clock
// (game/PlayTime.cpp reads the same one); kNoPulse if never. Any thread.
[[nodiscard]] double LastPlayerPulse() noexcept;

} // namespace fhu::game
