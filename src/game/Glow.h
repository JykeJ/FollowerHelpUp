#pragma once
// The glow on a follower who cannot help (core/Glow.h): one of the game's own
// effect shaders, played on them for a moment. Nothing of it is saved.

#include "core/Glow.h"

#include <span>

namespace RE
{
class Actor;
}

namespace fhu::game
{

// A shader of Skyrim.esm the glow may use.
struct GlowShader
{
    const char *name;
    unsigned int formId;
};

// TEST BUILD: the shaders to choose from, for each colour, and which is in
// use. The choice is the menu's, lives until the game is closed, and is not
// saved. Once a pair is chosen in play, it is fixed here and the choice goes.
[[nodiscard]] std::span<const GlowShader> GlowShaders(Glow glow);
[[nodiscard]] int ChosenGlowShader(Glow glow);
void ChooseGlowShader(Glow glow, int index);

// TEST BUILD: the switch, on until the game is closed; not saved yet.
[[nodiscard]] bool GlowOn();
void SetGlowOn(bool on);

// Plays the glow on `actor` for a moment, if the switch is on (or `always`).
// Game thread. Never on the player.
// `seconds` 0: the usual moment.
void FlashGlow(RE::Actor *actor, Glow glow, bool always = false, float seconds = 0.0f);

// From the menu's thread: the glow, played on every follower nearby, to see it.
void PreviewGlow(Glow glow);

} // namespace fhu::game
