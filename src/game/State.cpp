#include "game/State.h"

namespace fhu::game
{

namespace
{

std::mutex g_mutex;
Distances g_distances;
std::vector<SaveRecord> g_carried;
std::vector<RosterRow> g_roster;

} // namespace

std::unique_lock<std::mutex> LockState()
{
    return std::unique_lock<std::mutex>(g_mutex);
}

Distances &CurrentDistances()
{
    return g_distances;
}

std::vector<SaveRecord> &CarriedRecords()
{
    return g_carried;
}

std::vector<RosterRow> &Roster()
{
    return g_roster;
}

void ResetState()
{
    g_distances.Clear();
    g_carried.clear();
    g_roster.clear();
}

} // namespace fhu::game
