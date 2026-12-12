#pragma once
// The run distances in the SKSE co-save: written when the game saves, read
// back when a save is loaded, forgotten when the game is left for another.
// What the records are and what a loaded set of them means is core's
// (core/SaveData.h).

namespace fhu::game
{

// Tells SKSE of our block ("FHUP") and what to call for it. In
// SKSEPluginLoad, before any save can be loaded.
void RegisterSaveData();

} // namespace fhu::game
