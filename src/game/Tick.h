#pragma once
// The mod's pulse. It does not watch a fight: it sleeps until one of the
// followers goes into bleedout (the engine's own event), a game is loaded or
// the menu's page is opened, then looks twice a second, on the game's own
// thread, for as long as there is something to see to (core/Wake.h,
// game/HelpUp.h), and sleeps again.

namespace fhu::game
{

// Starts the pacing thread and listens for the bleedout event. Once, after
// the game's data is loaded.
void InstallTick();

// There may be work, or someone wants the list of followers fresh: the next
// half second looks. From any thread.
void RouseTick();

// A save was loaded or a new game begun: whatever the tick remembered of the
// last game is not true of this one. Called with the state lock held
// (game/State.h).
void ResetTick();

} // namespace fhu::game
