// Adapted from Follower Pawns' parser of the same name (ours), trimmed to this mod's keys.
#include "core/Settings.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <iterator>
#include <format>
#include <optional>
#include <system_error>

namespace fhu
{
namespace
{

[[nodiscard]] std::string_view Trim(std::string_view s) noexcept
{
    const auto space = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
    while (!s.empty() && space(s.front()))
        s.remove_prefix(1);
    while (!s.empty() && space(s.back()))
        s.remove_suffix(1);
    return s;
}

[[nodiscard]] char Lower(char c) noexcept
{
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

// Whatever its case: a player types "defaultrundistance" as readily as the name.
[[nodiscard]] bool SameText(std::string_view a, std::string_view b) noexcept
{
    return std::ranges::equal(a, b, [](char x, char y) { return Lower(x) == Lower(y); });
}

[[nodiscard]] std::optional<double> ReadNumber(std::string_view s) noexcept
{
    double value = 0.0;
    const char *end = s.data() + s.size();
    const auto [stopped, error] = std::from_chars(s.data(), end, value);
    if (error != std::errc{} || stopped != end || !std::isfinite(value))
        return std::nullopt;
    return value;
}

// Each reader below takes the value's text and either sets the field and
// returns true, or says why not and leaves the field as it was.

[[nodiscard]] bool Switch(bool &into, std::string_view value, std::string &why)
{
    for (const std::string_view yes : {"true", "yes", "on", "1"})
        if (SameText(value, yes))
            return into = true, true;
    for (const std::string_view no : {"false", "no", "off", "0"})
        if (SameText(value, no))
            return into = false, true;
    why = "expected true or false";
    return false;
}

[[nodiscard]] bool LogLevel(std::string &into, std::string_view value, std::string &why)
{
    for (const std::string_view level : {"debug", "info", "warn", "error"})
        if (SameText(value, level))
            return into = level, true;
    why = "expected debug, info, warn or error";
    return false;
}

// A run distance: what the menu's slider offers, 0 to 3072.
[[nodiscard]] bool RunDistance(float &into, std::string_view value, std::string &why)
{
    const auto number = ReadNumber(value);
    if (!number)
        return why = "not a number", false;
    if (*number < kRunDistanceMin || *number > kRunDistanceMax)
        return why = std::format("must be between {} and {}", kRunDistanceMin, kRunDistanceMax), false;
    into = static_cast<float>(*number);
    return true;
}

// A number of the balance: one outside its range is brought to the nearest
// end of it and said so, and still counts as read.
template <class T>
[[nodiscard]] bool Held(T &into, std::string_view value, double least, double most, std::string &why,
                        std::vector<std::string> &notes, std::string_view key)
{
    const auto number = ReadNumber(value);
    if (!number)
        return why = "not a number", false;
    const double held = std::clamp(*number, least, most);
    if (held != *number)
        notes.push_back(std::format("[Balance] {} = {} is outside {} to {} -- {} is used", key, value, least, most,
                                    held));
    into = static_cast<T>(held);
    return true;
}

struct Entry
{
    std::string_view section;
    std::string_view key;
    bool (*read)(Settings &, std::string_view value, std::string &why, std::vector<std::string> &notes);
};

// Every setting there is: where it lives in the file and what it accepts.
// A key added to Settings is added here and to assets/FollowerHelpUp.ini,
// and tests/test_settings.cpp holds the three to each other.
constexpr Entry kEntries[] = {
    {"General", "Enabled", [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &) { return Switch(s.enabled, v, why); }},
    {"General", "LogLevel",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &) { return LogLevel(s.logLevel, v, why); }},

    {"HelpUp", "DefaultRunDistance",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &) { return RunDistance(s.defaultRunDistance, v, why); }},

    {"Balance", "HoldSeconds",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &n) {
         return Held(s.holdSeconds, v, 0.5, 10.0, why, n, "HoldSeconds");
     }},
    {"Balance", "RaiseHealthPercent",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &n) {
         return Held(s.raiseHealthPercent, v, 5.0, 90.0, why, n, "RaiseHealthPercent");
     }},
    {"Balance", "StaminaCostPercent",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &n) {
         return Held(s.staminaCostPercent, v, 0.0, 100.0, why, n, "StaminaCostPercent");
     }},
    {"Balance", "CoverPercent",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &n) {
         return Held(s.coverPercent, v, 0.0, 100.0, why, n, "CoverPercent");
     }},
    {"Balance", "RetreatHealthPercent",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &n) {
         return Held(s.retreatHealthPercent, v, 0.0, 90.0, why, n, "RetreatHealthPercent");
     }},
    {"Balance", "RestSeconds",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &n) {
         return Held(s.restSeconds, v, 0.0, 30.0, why, n, "RestSeconds");
     }},
    {"Balance", "OncePerFight",
     [](Settings &s, std::string_view v, std::string &why, std::vector<std::string> &) {
         return Switch(s.oncePerFight, v, why);
     }},
};

// The section's name as the table spells it, or nothing for one it does not
// have.
[[nodiscard]] std::string_view KnownSection(std::string_view name) noexcept
{
    for (const Entry &entry : kEntries)
        if (SameText(entry.section, name))
            return entry.section;
    return {};
}

} // namespace

Settings ParseSettings(std::string_view iniText, std::vector<std::string> &notes)
{
    Settings settings;

    // Notepad's "UTF-8 with BOM" puts three bytes in front of the first line.
    if (iniText.starts_with("\xEF\xBB\xBF"))
        iniText.remove_prefix(3);

    enum class In
    {
        Nothing, // before the first [Section]
        Known,
        Unknown, // a section this build has no settings in: its lines are skipped
    };
    In in = In::Nothing;
    std::string_view section;

    int lineNumber = 0;
    while (!iniText.empty())
    {
        const auto newline = iniText.find('\n');
        std::string_view line = iniText.substr(0, newline);
        iniText.remove_prefix(newline == std::string_view::npos ? iniText.size() : newline + 1);
        ++lineNumber;

        // A comment runs from ; or # to the end of the line, wherever it starts.
        line = Trim(line.substr(0, line.find_first_of(";#")));
        if (line.empty())
            continue;

        if (line.front() == '[' && line.back() == ']')
        {
            const std::string_view name = Trim(line.substr(1, line.size() - 2));
            section = KnownSection(name);
            in = section.empty() ? In::Unknown : In::Known;
            if (in == In::Unknown)
                notes.push_back(
                    std::format("line {}: unknown section [{}] -- its lines are skipped", lineNumber, name));
            continue;
        }

        const auto equals = line.find('=');
        const std::string_view key = Trim(line.substr(0, equals));
        if (equals == std::string_view::npos || key.empty())
        {
            notes.push_back(std::format("line {}: neither a [Section] nor Key = value: {}", lineNumber, line));
            continue;
        }
        const std::string_view value = Trim(line.substr(equals + 1));

        if (in == In::Unknown)
            continue;
        if (in == In::Nothing)
        {
            notes.push_back(std::format("line {}: {} is outside any section -- skipped", lineNumber, key));
            continue;
        }

        const auto entry = std::ranges::find_if(
            kEntries, [&](const Entry &e) { return e.section == section && SameText(e.key, key); });
        if (entry == std::end(kEntries))
        {
            notes.push_back(std::format("line {}: [{}] has no setting {} -- skipped", lineNumber, section, key));
            continue;
        }

        std::string why;
        if (!entry->read(settings, value, why, notes))
            notes.push_back(std::format("line {}: [{}] {} = {} -- {}; the default stands", lineNumber, section,
                                        entry->key, value, why));
    }

    return settings;
}

} // namespace fhu
