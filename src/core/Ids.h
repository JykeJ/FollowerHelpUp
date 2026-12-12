#pragma once
// How core names an actor: by the number the game gives it. Core never sees
// the actor itself.

#include <cstdint>

namespace fhu
{

using ActorId = std::uint32_t;

// The player's reference id, the same in every game.
inline constexpr ActorId kPlayerId = 0x14;

} // namespace fhu
