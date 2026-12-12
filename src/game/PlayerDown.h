#pragma once
// The player down instead of dead. Vanilla Skyrim has no such state: a
// death-alternative mod puts the player down, each its own way, and stands
// them up its own way. Each mod we support is a source here; the help up
// itself (game/HelpUp.cpp) asks only these three things.
//
// Supported: Death Alternative - Your Money or Your Life (daymoyl.esm), through
// its mod events (read 2026-12-12; D:\paratruper\knowledge\mods\player-bleedout-mods).
// Its player lies in an animation with full health, not the engine's bleedout,
// so health cannot stand them up: only its own event can.

namespace fhu::game
{

// Listen to every source. Once, when the game's data is loaded.
void InstallPlayerDown();

// Forget what was heard: a load or a new game. The sources start over.
void ForgetPlayerDown();

// A source has the player down now. Any thread.
[[nodiscard]] bool PlayerDown() noexcept;

// Shadow of Skyrim (Shadow of Skyrim.esp, Syclonix) has the player in the
// engine's own bleedout, kept there for a few seconds, and stands them up
// itself within half a second of their health going above nothing (read in
// its scripts 1.3.4, 2026-12-12). So the usual raise works; this says the
// player will stand a moment after it, not at once.
[[nodiscard]] bool ShadowOfSkyrimHolds();
// Its quest runs: the mod is switched on.
[[nodiscard]] bool ShadowOfSkyrimRunning();

// Ask the source that has the player down to stand them up, with this share
// of their maximum health. False when no source has them down. Game thread.
bool RaisePlayer(float healthShare);

} // namespace fhu::game
