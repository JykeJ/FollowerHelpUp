#include "game/Menu.h"

#include "core/Distances.h"
#include "core/OwnFall.h"
#include "game/Glow.h"
#include "game/Log.h"
#include "game/OwnFall.h"
#include "game/PlayerDown.h"
#include "game/Settings.h"
#include "game/State.h"
#include "game/Tick.h"

#include <SKSEMenuFramework.h>

#include <cstddef>
#include <string>
#include <vector>

namespace fhu::game
{

namespace
{

namespace Im = ImGuiMCP;

// A grey line under a control, wrapped to the page.
void Note(const std::string &text)
{
    Im::PushTextWrapPos(0.0f);
    Im::TextDisabled("%s", text.c_str());
    Im::PopTextWrapPos();
}

// Drawn by the framework on its own thread, every frame the page is open:
// it reads the followers the tick last saw (game/State.h) and never the
// game's actors. The state lock is held for the whole of it.
void __stdcall Render()
{
    // The page is being looked at: the tick, asleep unless someone is down,
    // takes one look so that the list below is who is with the player now.
    RouseTick();

    const auto lock = LockState();

    const float iniDistance = CurrentSettings().defaultRunDistance;
    const std::vector<RosterRow> &roster = Roster();

    if (!CurrentSettings().enabled)
    {
        Im::TextWrapped("%s", "Follower Help Up is turned off (Enabled = false in SKSE\\Plugins\\FollowerHelpUp.ini). "
                              "Set it to true and load a save.");
        return;
    }

    // Shown only with a supported defeat mod: without one the player is never
    // down, and the switch would do nothing (what to set in it: Compatibility).
    if (AnyDefeatModLoaded())
    {
        bool helpPlayer = CurrentDistances().helpPlayer;
        if (Im::Checkbox("Followers help you up", &helpPlayer))
        {
            CurrentDistances().helpPlayer = helpPlayer;
            log::info("menu: followers help the player up: {}", helpPlayer ? "on" : "off");
        }
        Note("When your defeat mod puts you down. See Compatibility for its settings.");
    }
    // Without any death-alternative mod: the mod's own, off unless chosen
    // (game/OwnFall.h).
    else if (!AnyDeathModPresent())
    {
        bool ownFall = CurrentDistances().ownFall;
        if (Im::Checkbox("Fall instead of dying", &ownFall))
        {
            CurrentDistances().ownFall = ownFall;
            SetOwnFallSwitch(ownFall);
            log::info("menu: the player's own fall: {}", ownFall ? "on" : "off");
        }
        Note(fmt::format("A killing blow puts you down instead. A follower can help you up, a healing spell can, and "
                         "you stand up once your followers win the fight. If nobody comes within {:.0f} s, or every follower "
                         "in the fight is down too, you die. "
                         "Switching this off while down ends the fall.",
                         kOwnFallWaitSeconds));
    }
    bool playerHelps = CurrentDistances().playerHelps;
    if (Im::Checkbox("You help followers up", &playerHelps))
    {
        CurrentDistances().playerHelps = playerHelps;
        log::info("menu: the player helps followers up: {}", playerHelps ? "on" : "off");
    }
    Note("Stand by a downed follower until the ring fills. Costs stamina, as it does for them.");
    bool glow = CurrentDistances().glow;
    if (Im::Checkbox("Followers glow", &glow))
    {
        CurrentDistances().glow = glow;
        SetGlowOn(glow);
        log::info("menu: followers glow: {}", glow ? "on" : "off");
    }
    Note("Gold on helper and fallen while a help up holds. A moment of green on a follower too tired to help "
         "someone up, of red on one too hurt to.");
    Im::Separator();

    Im::TextUnformatted("Run distance");
    Note("How far each follower will run to help someone up. Off: never.");
    if (roster.empty())
        Im::TextUnformatted("No followers nearby. Followers told to wait show up when they rejoin you.");

    for (std::size_t i = 0; i < roster.size(); ++i)
    {
        const RosterRow &row = roster[i];
        const float distance = CurrentDistances().For(row.key, iniDistance);
        const bool own = CurrentDistances().Has(row.key);
        // The slider shows the distance as it is; a number typed into the
        // ini between two stops is not rounded until the slider is moved.
        const std::string label = RunDistanceLabel(distance);
        int step = RunDistanceStep(distance);

        // By place in the list: two of the same follower (a console copy)
        // share a key.
        Im::PushID(static_cast<int>(i));
        Im::SetNextItemWidth(Im::GetFontSize() * 14.0f);
        // The label is the slider's whole text: no number of its own, and no
        // typing one in, which would be read as a count of stops.
        const bool moved =
            Im::SliderInt("##run", &step, 0, kRunDistanceSteps, label.c_str(),
                          Im::ImGuiSliderFlags_AlwaysClamp | Im::ImGuiSliderFlags_NoInput);
        if (moved && RunDistanceAtStep(step) != distance)
            CurrentDistances().Set(row.key, row.name, RunDistanceAtStep(step));
        if (Im::IsItemDeactivatedAfterEdit())
            log::info("menu: {} [{}] runs {} now", row.name, row.key,
                      RunDistanceLabel(CurrentDistances().For(row.key, iniDistance)));
        Im::SameLine(0.0f, -1.0f);
        Im::TextUnformatted(row.name.c_str());
        if (!own)
        {
            Im::SameLine(0.0f, -1.0f);
            Im::TextDisabled("%s", "(default)");
        }
        Im::PopID();
    }

    Im::Separator();
    Note(fmt::format("Followers you have not set use the default: {}.", RunDistanceLabel(iniDistance)));
}

// The defeat mods found in this load order, and what to set in each. Only
// those found: a list of every supported one would read as if they worked
// together.
void __stdcall RenderCompatibility()
{
    std::size_t found = 0;
    for (const DefeatMod &mod : SupportedDefeatMods())
    {
        if (!mod.loaded)
            continue;
        if (found++ != 0)
            Im::Separator();
        Im::Text("%s detected", mod.name);
        Note(mod.advice);
    }
    if (found == 0)
    {
        Im::TextWrapped("%s", "No supported defeat mod detected.");
        Note("Followers help each other up, and you can help them. With a supported defeat mod installed, they "
             "help you up too.");
    }
    else if (found > 1)
    {
        Im::Separator();
        Note("More than one defeat mod is installed. They are meant to be used one at a time.");
    }
}

} // namespace

void InstallMenu()
{
    // Required (README); still, without it the mod loads and carries on with the ini's distance.
    if (!SKSEMenuFramework::IsInstalled())
    {
        log::warn("menu: SKSE Menu Framework is not installed -- it is required: without it there is no settings "
                  "page, and nothing can be switched off in game");
        return;
    }
    SKSEMenuFramework::SetSection("Follower Help Up");
    SKSEMenuFramework::AddSectionItem("Settings", Render);
    SKSEMenuFramework::AddSectionItem("Compatibility", RenderCompatibility);
    log::info("menu: pages \"Follower Help Up / Settings\" and \"Compatibility\" registered with SKSE Menu Framework");
}

} // namespace fhu::game
