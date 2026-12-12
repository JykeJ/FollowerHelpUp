// FollowerHelpUp.ini: the text of the file into the numbers the mod runs on.

#include "core/Settings.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using fhu::ParseSettings;
using fhu::Settings;

namespace
{

[[nodiscard]] bool AnyNoteNames(const std::vector<std::string> &notes, std::string_view word)
{
    return std::ranges::any_of(notes, [&](const std::string &note) { return note.find(word) != std::string::npos; });
}

} // namespace

TEST_CASE("settings: an empty file gives the defaults")
{
    std::vector<std::string> notes;
    const Settings settings = ParseSettings("", notes);

    REQUIRE(notes.empty());
    REQUIRE(settings.enabled);
    REQUIRE(settings.logLevel == "info");
    REQUIRE(settings.defaultRunDistance == 1536.0f);
}

TEST_CASE("settings: values are read by section and key")
{
    std::vector<std::string> notes;
    const Settings settings = ParseSettings("[General]\n"
                                            "Enabled = false\n"
                                            "LogLevel = debug\n"
                                            "[HelpUp]\n"
                                            "DefaultRunDistance = 600 ; a short leash\n",
                                            notes);

    REQUIRE(notes.empty());
    REQUIRE_FALSE(settings.enabled);
    REQUIRE(settings.logLevel == "debug");
    REQUIRE(settings.defaultRunDistance == 600.0f);
}

TEST_CASE("settings: a run distance of zero is allowed -- nobody helps unless the menu says so")
{
    std::vector<std::string> notes;
    const Settings settings = ParseSettings("[HelpUp]\nDefaultRunDistance = 0\n", notes);

    REQUIRE(notes.empty());
    REQUIRE(settings.defaultRunDistance == 0.0f);
}

TEST_CASE("settings: a run distance that makes no sense leaves the default and says so")
{
    for (const char *bad : {"-5", "4000", "abc", ""})
    {
        std::vector<std::string> notes;
        const Settings settings =
            ParseSettings(std::string("[HelpUp]\nDefaultRunDistance = ") + bad + "\n", notes);

        CAPTURE(bad);
        REQUIRE(settings.defaultRunDistance == 1536.0f);
        REQUIRE(notes.size() == 1);
        REQUIRE(AnyNoteNames(notes, "DefaultRunDistance"));
    }
}

TEST_CASE("settings: an unknown key, an unknown section and a stray line are each noted, and nothing fails")
{
    std::vector<std::string> notes;
    const Settings settings = ParseSettings("Stray = 1\n"
                                            "[General]\n"
                                            "Speed = 3\n"
                                            "just words\n"
                                            "[Potions]\n"
                                            "Give = true\n"
                                            "[HelpUp]\n"
                                            "DefaultRunDistance = 800\n",
                                            notes);

    REQUIRE(settings.defaultRunDistance == 800.0f);
    REQUIRE(notes.size() == 4);
    REQUIRE(AnyNoteNames(notes, "Stray"));
    REQUIRE(AnyNoteNames(notes, "Speed"));
    REQUIRE(AnyNoteNames(notes, "just words"));
    REQUIRE(AnyNoteNames(notes, "Potions"));
}

TEST_CASE("settings: a log level nobody knows leaves info and says so")
{
    std::vector<std::string> notes;
    const Settings settings = ParseSettings("[General]\nLogLevel = loud\n", notes);

    REQUIRE(settings.logLevel == "info");
    REQUIRE(notes.size() == 1);
}

TEST_CASE("settings: a file saved with a byte-order mark and Windows line ends reads the same")
{
    std::vector<std::string> notes;
    const Settings settings = ParseSettings("\xEF\xBB\xBF[HelpUp]\r\nDefaultRunDistance = 1024\r\n", notes);

    REQUIRE(notes.empty());
    REQUIRE(settings.defaultRunDistance == 1024.0f);
}

// The file a player installs says what the code does when there is no file.
TEST_CASE("settings: the shipped ini is the defaults, with no notes")
{
    std::ifstream file(FHU_ASSETS_DIR "/FollowerHelpUp.ini", std::ios::binary);
    REQUIRE(file);
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    std::vector<std::string> notes;
    const Settings settings = ParseSettings(text, notes);

    REQUIRE(notes.empty());
    REQUIRE(settings == Settings{});
}

TEST_CASE("settings: the balance of a raise is read from [Balance]")
{
    std::vector<std::string> notes;
    const Settings defaults = ParseSettings("", notes);
    REQUIRE(defaults.holdSeconds == 3.0);
    REQUIRE(defaults.raiseHealthPercent == 30.0f);
    REQUIRE(defaults.staminaCostPercent == 30.0f);
    REQUIRE(defaults.coverPercent == 50.0f);
    REQUIRE(defaults.retreatHealthPercent == 25.0f);
    REQUIRE(defaults.restSeconds == 5.0);
    REQUIRE(defaults.oncePerFight);

    const Settings settings = ParseSettings("[Balance]\n"
                                            "HoldSeconds = 4.5\n"
                                            "RaiseHealthPercent = 50\n"
                                            "StaminaCostPercent = 0\n"
                                            "CoverPercent = 75\n"
                                            "RetreatHealthPercent = 10\n"
                                            "RestSeconds = 2\n"
                                            "OncePerFight = false\n",
                                            notes);
    REQUIRE(notes.empty());
    REQUIRE(settings.holdSeconds == 4.5);
    REQUIRE(settings.raiseHealthPercent == 50.0f);
    REQUIRE(settings.staminaCostPercent == 0.0f);
    REQUIRE(settings.coverPercent == 75.0f);
    REQUIRE(settings.retreatHealthPercent == 10.0f);
    REQUIRE(settings.restSeconds == 2.0);
    REQUIRE_FALSE(settings.oncePerFight);
}

TEST_CASE("settings: a balance number out of range is brought to the nearest end, with a note")
{
    std::vector<std::string> notes;
    const Settings settings = ParseSettings("[Balance]\n"
                                            "HoldSeconds = 0\n"
                                            "RaiseHealthPercent = 500\n"
                                            "CoverPercent = -20\n"
                                            "RestSeconds = abc\n",
                                            notes);
    REQUIRE(settings.holdSeconds == 0.5);
    REQUIRE(settings.raiseHealthPercent == 90.0f);
    REQUIRE(settings.coverPercent == 0.0f);
    // Not a number at all: the default stands.
    REQUIRE(settings.restSeconds == 5.0);
    REQUIRE(notes.size() == 4);
    REQUIRE(AnyNoteNames(notes, "HoldSeconds"));
    REQUIRE(AnyNoteNames(notes, "RaiseHealthPercent"));
    REQUIRE(AnyNoteNames(notes, "CoverPercent"));
    REQUIRE(AnyNoteNames(notes, "RestSeconds"));
}
