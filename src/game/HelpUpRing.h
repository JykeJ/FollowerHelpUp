// Our own code, first written in our fork of Follower Tactics (branch overhead-probe, commit 3c461da).
#pragma once
// The ring of a help up: drawn by us over the place the fallen lies, through
// SKSE Menu Framework's HUD callback and its ImGui draw list, empty while the
// helper runs over and filling for the moment they hold by them. Without the
// framework there is no ring and everything else works. Nothing of it is in
// the save or on the actor.

#include <cstdint>

namespace RE
{
class Actor;
} // namespace RE

namespace fhu::game
{

// Once, after the game's data is loaded: registers the HUD callback.
// Without the framework, and on VR, nothing is done and nothing is drawn.
void InstallHelpUpRings();

// Each frame on the game thread, from the player's update
// (game/PlayerPulse.cpp): where each ring is on the screen, the camera and
// the point read as one consistent pair. Nothing while no ring is shown.
void ProjectHelpUpRings();

// An attempt begun: `helper` raising `target`. An empty ring over `target`.
void ShowHelpUpRing(RE::Actor *helper, RE::Actor *target);

// Each tick while it lasts: the ring filled to `progress`, 0 to 1, and
// growing by `perSecond` by itself until told again.
void UpdateHelpUpRing(std::uint32_t helperId, float progress, float perSecond);

// The fallen stood: the ring closes, stays whole for a moment and goes by
// itself.
void FinishHelpUpRing(std::uint32_t helperId);

// The attempt over with the fallen still down: the ring goes at once.
void HideHelpUpRing(std::uint32_t helperId);

// Every ring goes: a load, a new game.
void HideAllHelpUpRings();

} // namespace fhu::game
