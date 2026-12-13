#include "game/OwnFall.h"

#include "core/Distances.h"
#include "core/OwnFall.h"
#include "game/Log.h"
#include "game/PlayerDown.h"
#include "game/Settings.h"
#include "game/State.h"

#include <atomic>
#include <string>

namespace fhu::game
{
namespace
{

// Death-alternative mods this mod does not support, by the file each brings
// (studied 2026-12-12/13, D:\paratruper\knowledge\mods\player-bleedout-mods).
// With any of them the own fall stays off: they decide what a fall is, and
// some write the same essential flag.
constexpr const char *kOtherDeathPlugins[] = {"DeathDefianceSystem.esl", "LastManStanding.esp", "StayInTheFight.esp"};
struct Dll
{
    const wchar_t *file;
    const char *name;
};
constexpr Dll kOtherDeathDlls[] = {{L"PriceOfDefeat.dll", "PriceOfDefeat.dll"},
                                   {L"PlayerSelfRevive.dll", "PlayerSelfRevive.dll"}};

std::atomic<bool> g_otherDeathMod{false};
// The menu's switch, as saved (core/Distances.h), and the mod switched on in
// the ini: read here from the player's update, which takes no lock; told on
// each load and each click, and off from the start of a load to its end.
std::atomic<bool> g_switch{false};
RE::TESQuest *g_brawl{nullptr}; // DGIntimidateQuest, Skyrim.esm 0x47AE6

// The flag is ours: we set it, and take it off again.
std::atomic<bool> g_owned{false};
// The wait is over and the player is being let die: the flag stays off.
std::atomic<bool> g_dying{false};
std::atomic<bool> g_killedOnce{false};
double g_killedAt{0.0};
// How often the engine took the flag off on its own while it was ours.
std::atomic<int> g_engineCleared{0};
// Taken off for a save: put back on the next frame, said at debug.
std::atomic<bool> g_saved{false};

OwnFallWait g_wait;
bool g_wasDown{false};
double g_lastSaid{-100.0};

bool SwitchOn()
{
    return g_switch.load();
}

bool Brawling()
{
    return g_brawl && g_brawl->IsRunning();
}

// The flag is wanted whenever the own fall is on, a brawl or not: a brawl
// keeps the player alive its own way, and the flag only adds to that.
bool FlagWanted()
{
    return OwnFallOn(SwitchOn(), AnyDeathModPresent(), false) && !g_dying.load();
}

RE::PlayerCharacter *Player()
{
    return RE::PlayerCharacter::GetSingleton();
}

bool FlagSet(RE::PlayerCharacter *player)
{
    return player->GetActorRuntimeData().boolFlags.all(RE::Actor::BOOL_FLAGS::kEssential);
}

void SetFlag(RE::PlayerCharacter *player, bool on)
{
    auto &flags = player->GetActorRuntimeData().boolFlags;
    if (on)
        flags.set(RE::Actor::BOOL_FLAGS::kEssential);
    else
        flags.reset(RE::Actor::BOOL_FLAGS::kEssential);
}

// Off, if it is ours to take off.
void TakeFlagOff(const char *why)
{
    auto *player = Player();
    if (!player || !g_owned.exchange(false))
        return;
    SetFlag(player, false);
    log::debug("own fall: essential flag off ({})", why);
}

int LifeState(RE::PlayerCharacter *player)
{
    const auto *state = player->AsActorState();
    return state ? static_cast<int>(state->GetLifeState()) : -1;
}

float Health(RE::PlayerCharacter *player)
{
    auto *owner = player->AsActorValueOwner();
    return owner ? owner->GetActorValue(RE::ActorValue::kHealth) : 0.0f;
}

} // namespace

void InstallOwnFall()
{
    std::string found;
    if (auto *data = RE::TESDataHandler::GetSingleton())
    {
        for (const char *plugin : kOtherDeathPlugins)
            if (data->LookupModByName(plugin))
                found += fmt::format("{}{}", found.empty() ? "" : ", ", plugin);
        g_brawl = data->LookupForm<RE::TESQuest>(0x47AE6, "Skyrim.esm");
    }
    for (const Dll &dll : kOtherDeathDlls)
        if (REX::W32::GetModuleHandleW(dll.file))
            found += fmt::format("{}{}", found.empty() ? "" : ", ", dll.name);
    g_otherDeathMod = !found.empty();
    if (AnyDefeatModLoaded() || !found.empty())
        log::info("own fall: off for good -- a death-alternative mod is installed{}{}",
                  found.empty() ? "" : ": ", found);
    else
        log::info("own fall: can be switched on in the menu (no death-alternative mod installed); brawl quest {}",
                  g_brawl ? "found" : "NOT found");
}

bool AnyDeathModPresent() noexcept
{
    return AnyDefeatModLoaded() || g_otherDeathMod.load();
}

bool OwnFallActive()
{
    return OwnFallOn(SwitchOn(), AnyDeathModPresent(), Brawling());
}

bool PlayerDownByOwnFall()
{
    auto *player = Player();
    const auto *state = player ? player->AsActorState() : nullptr;
    return state && OwnFallActive() && !player->IsDead() && state->IsBleedingOut();
}

void KeepOwnFallFlag()
{
    auto *player = Player();
    if (!player)
        return;
    if (!FlagWanted())
    {
        TakeFlagOff(g_dying.load() ? "letting the player die" : "the own fall is off");
        return;
    }
    if (FlagSet(player))
        return;
    if (g_saved.exchange(false))
        log::debug("own fall: essential flag back on after the save");
    else if (g_owned.load())
    {
        // Ours, and gone without our word: the engine worked it out afresh.
        const int times = ++g_engineCleared;
        if (times <= 3 || times % 50 == 0)
            log::info("own fall: the engine took the essential flag off (time {}); put back", times);
    }
    else
        log::info("own fall: essential flag on (health {:.0f})", Health(player));
    SetFlag(player, true);
    g_owned = true;
}

void StepOwnFall(double now, bool helped, bool partyFighting)
{
    auto *player = Player();
    if (!player)
        return;
    const bool down = PlayerDownByOwnFall();
    // In the engine's bleedout with the switch on, and yet not ours: say why, once.
    static bool saidNotOurs = false;
    const auto *state = player->AsActorState();
    const bool engineDown = state && state->IsBleedingOut() && !player->IsDead();
    if (engineDown && SwitchOn() && !down && !saidNotOurs)
        log::info("own fall: the player is in bleedout but not by the own fall -- brawl quest running {}, "
                  "death-alternative mod {}",
                  Brawling(), AnyDeathModPresent());
    saidNotOurs = engineDown && !down;
    if (down && !g_wasDown)
        log::info("own fall: the player is down (health {:.0f}, life state {}, in combat {}, party fighting {})",
                  Health(player), LifeState(player), player->IsInCombat(), partyFighting);
    if (!down && g_wasDown)
    {
        log::info("own fall: the player is {} after {:.1f} s (health {:.0f}, life state {})",
                  player->IsDead() ? "dead" : "up", g_wait.Since(now), Health(player), LifeState(player));
        if (!player->IsDead())
            g_dying = false;
    }
    // While down, every two seconds: what the engine does with a player held this way.
    if (down && now - g_lastSaid >= 2.0)
    {
        g_lastSaid = now;
        log::info("own fall: down {:.1f} s -- health {:.0f}, life state {}, essential {}, in combat {}, party "
                  "fighting {}, helper {}, flag taken off by the engine {} time(s)",
                  g_wait.Since(now), Health(player), LifeState(player), FlagSet(player), player->IsInCombat(),
                  partyFighting, helped, g_engineCleared.load());
    }
    g_wasDown = down;

    if (g_wait.Step(down, helped, now) == OwnFallEnd::Die)
    {
        log::info("own fall: nobody came in {:.0f} s -- the player dies", kOwnFallWaitSeconds);
        g_dying = true;
        TakeFlagOff("letting the player die");
        player->KillImpl(nullptr, 0.0f, true, false);
        g_killedOnce = false;
        g_killedAt = now;
    }
    // Still alive a second later: the hard way, once.
    if (g_dying.load() && !player->IsDead() && !g_killedOnce.load() && now - g_killedAt >= 1.0)
    {
        g_killedOnce = true;
        log::warn("own fall: still alive 1 s after the kill (life state {}) -- killing outright", LifeState(player));
        player->KillImmediate();
    }
}

void OwnFallBeforeSave()
{
    if (g_owned.load())
    {
        TakeFlagOff("a save");
        g_saved = true;
    }
}

void OwnFallBeforeLoad()
{
    g_switch = false;
    TakeFlagOff("a load");
    g_saved = false;
    g_dying = false;
    g_killedOnce = false;
    g_wasDown = false;
    g_wait.Forget();
}

void SetOwnFallSwitch(bool on)
{
    g_switch = on && CurrentSettings().enabled;
    log::info("own fall: switch {}, brawl quest running {}", g_switch.load() ? "on" : "off", Brawling());
}

void OwnFallAfterLoad()
{
    g_switch = CurrentDistances().ownFall && CurrentSettings().enabled;
    auto *player = Player();
    if (!player)
        return;
    // Read before the next frame puts ours back: what the save itself brought.
    log::info("own fall: {}; the loaded player's essential flag is {}, life state {}, brawl quest running {}",
              SwitchOn() ? "on in this save" : "off in this save", FlagSet(player) ? "ON" : "off",
              LifeState(player), Brawling());
}

} // namespace fhu::game
