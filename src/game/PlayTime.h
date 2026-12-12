#pragma once
// The time everything in a help up is measured in: seconds of play
// (core/PlayClock.h), read off a steady real clock and the game's own word on
// whether it is running.

namespace fhu::game
{

struct PlayTime
{
    double seconds{0.0}; // of play so far, this run of the game
    bool running{false}; // the game is going on: no pausing menu, time not frozen, the player being updated
};

// Read at every look at the game, and whenever something timed ends. Game
// thread.
[[nodiscard]] PlayTime ReadPlayTime();

} // namespace fhu::game
