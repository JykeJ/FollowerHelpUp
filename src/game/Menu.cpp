#include "game/Menu.h"

#include "core/Distances.h"
#include "game/Log.h"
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

    Im::TextWrapped("%s", "How far each follower runs through a fight to help another follower up. "
                          "Off: this follower never helps.");
    Im::Separator();

    if (!CurrentSettings().enabled)
    {
        Im::TextWrapped("%s", "The mod is switched off: Enabled = false in SKSE\\Plugins\\FollowerHelpUp.ini. "
                              "Set it to true and load a save.");
        return;
    }

    bool helpPlayer = CurrentDistances().helpPlayer;
    if (Im::Checkbox("Followers help me up", &helpPlayer))
    {
        CurrentDistances().helpPlayer = helpPlayer;
        log::info("menu: followers help the player up: {}", helpPlayer ? "on" : "off");
    }
    Im::TextDisabled("%s", "When a death-alternative mod puts you down instead of letting you die. "
                           "Supported: Death Alternative - Your Money or Your Life, Acheron (and Acheron NG), "
                           "Shadow of Skyrim.");
    bool playerHelps = CurrentDistances().playerHelps;
    if (Im::Checkbox("I help followers up", &playerHelps))
    {
        CurrentDistances().playerHelps = playerHelps;
        log::info("menu: the player helps followers up: {}", playerHelps ? "on" : "off");
    }
    Im::TextDisabled("%s", "Stand by a downed follower: the ring fills while you stay, and costs you stamina as it "
                           "costs a follower.");
    Im::Separator();

    if (roster.empty())
        Im::TextUnformatted("No followers near you. A follower told to wait elsewhere is listed when they are back.");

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
            Im::TextDisabled("%s", "(ini default)");
        }
        Im::PopID();
    }

    Im::Separator();
    Im::TextWrapped("Followers the menu has not touched use DefaultRunDistance from FollowerHelpUp.ini (%s).",
                    RunDistanceLabel(iniDistance).c_str());
}

} // namespace

void InstallMenu()
{
    // A soft dependency: without the framework there is no page, and the mod
    // carries on with the ini's distance for everyone.
    if (!SKSEMenuFramework::IsInstalled())
    {
        log::info("menu: SKSE Menu Framework is not installed -- no page; everyone runs as far as "
                  "DefaultRunDistance in the ini says");
        return;
    }
    SKSEMenuFramework::SetSection("Follower Help Up");
    SKSEMenuFramework::AddSectionItem("Run distance", Render);
    log::info("menu: page \"Follower Help Up / Run distance\" registered with SKSE Menu Framework");
}

} // namespace fhu::game
