#pragma once
// The glow on a follower who cannot help (core/Glow.h): an effect shader,
// played on them for a moment. Nothing of it is saved: before a save, every
// glow of ours still on is ended (ForgetGlowsBeforeSave).

#include "core/Glow.h"

#include <span>

namespace RE
{
class Actor;
}

namespace fhu::game
{

// How a shader of Skyrim.esm is used: as it is, or copied while the game
// runs and given our own texture (assets/Textures/FollowerHelpUp) and colour.
enum class Recolour : unsigned char
{
    None,
    Green,
    Gold,
    Same // TEST BUILD: copied, nothing changed -- whether a copy shows at all
};

struct GlowShader
{
    const char *name;
    unsigned int formId; // in Skyrim.esm: the shader, or the one copied
    Recolour recolour;
};

// TEST BUILD: the shaders to choose from, for each colour, and which is in
// use. The choice is the menu's, lives until the game is closed, and is not
// saved. Once a set is chosen in play, it is fixed here and the choice goes.
[[nodiscard]] std::span<const GlowShader> GlowShaders(Glow glow);
[[nodiscard]] int ChosenGlowShader(Glow glow);
void ChooseGlowShader(Glow glow, int index);

// TEST BUILD: the switch, on until the game is closed; not saved yet.
[[nodiscard]] bool GlowOn();
void SetGlowOn(bool on);

// Plays the glow on `actor` for a moment, if the switch is on (or `always`).
// `seconds` 0: the usual moment. Game thread. Never on the player.
void FlashGlow(RE::Actor *actor, Glow glow, bool always = false, float seconds = 0.0f);

// The gold of a help up on `actor` (the helper or the one they raise): kept
// on while `on`, started again if it ended (a save ends it), and let fade
// when not. Game thread; the player too.
struct HoldGlow
{
    double startedAt{-1.0}; // when it was last put on; -1 while it is not
    bool seen{false};       // found among the game's effects once put on
    bool lost{false};       // put on and never found: no more for this help up
};
void KeepHoldGlow(HoldGlow &glow, RE::Actor *actor, bool on, double now);

// TEST BUILD: each tick -- a gold that outlives its lifetime is ended, and said.
void TickGlows(double now);

// From the menu's thread: the glow, played on every follower nearby, to see it.
void PreviewGlow(Glow glow);

// Before the game writes a save: a glow of ours that is still on is ended,
// and points at the shader of Skyrim.esm it was copied from, so that the
// save never names a shader that exists only while the game runs.
void ForgetGlowsBeforeSave();

} // namespace fhu::game
