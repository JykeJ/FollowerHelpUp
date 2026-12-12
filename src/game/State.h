#pragma once
// What the mod knows about the game being played: the run distances the
// player set, the records of the save this build could not read, and who the
// followers were at the last tick.
//
// All of it is guarded by ONE lock. Each way in -- the tick, the co-save's
// callbacks, the SKSE messages, the menu's page -- takes it first and holds
// it until it is done; nothing below takes it again. The functions here are
// called with the lock held.

#include "core/SaveData.h"
#include "core/Distances.h"

#include <mutex>
#include <string>
#include <vector>

namespace fhu::game
{

// The lock. `const auto lock = LockState();` at the top of every way in.
[[nodiscard]] std::unique_lock<std::mutex> LockState();

// The run distances the player set in the menu, by follower key
// (core/Distances.h). Everyone else runs as far as the ini says.
[[nodiscard]] Distances &CurrentDistances();

// The records of the loaded save that this build could not read: written
// back as they came (core/SaveData.h).
[[nodiscard]] std::vector<SaveRecord> &CarriedRecords();

// The followers near the player at the last tick, for the menu's page: the
// page is drawn off the game thread and must not walk the game's actors.
struct RosterRow
{
    std::string key;
    std::string name;

    friend bool operator==(const RosterRow &, const RosterRow &) = default;
};
[[nodiscard]] std::vector<RosterRow> &Roster();

// A new game, or a return to an earlier save: what was true of the last game
// is not true of this one.
void ResetState();

} // namespace fhu::game
