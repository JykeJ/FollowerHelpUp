#pragma once
// FollowerHelpUp.log: prose for a human, one line per fact.
//
//   fhu::log::info("joined: {}", name);
//
// The file is written by the plugin itself (Log.cpp), not through the game
// library's logger.

#include <fmt/format.h>
#include <string_view>
#include <utility>

namespace fhu::log
{

enum class Level
{
    Debug,
    Info,
    Warn,
    Error,
};

// Opens FollowerHelpUp.log, new, in SKSE's log folder. Called first thing in
// SKSEPluginLoad, before anything can log.
// Never throws: a log that cannot be opened leaves the mod silent, not the
// game dead.
void Init() noexcept;

// What is written from here on: lines at this level and above. Any thread.
void SetLevel(Level level) noexcept;

// Whether a line at this level would be written: for the few places where
// putting the line together costs something. Any thread.
[[nodiscard]] bool Enabled(Level level) noexcept;

// Not for call sites -- the templates below are the API. One finished line,
// stamped and written out.
void Write(Level level, std::string_view text);

template <class... Args> void debug(fmt::format_string<Args...> f, Args &&...args)
{
    Write(Level::Debug, fmt::format(std::move(f), std::forward<Args>(args)...));
}
template <class... Args> void info(fmt::format_string<Args...> f, Args &&...args)
{
    Write(Level::Info, fmt::format(std::move(f), std::forward<Args>(args)...));
}
template <class... Args> void warn(fmt::format_string<Args...> f, Args &&...args)
{
    Write(Level::Warn, fmt::format(std::move(f), std::forward<Args>(args)...));
}
template <class... Args> void error(fmt::format_string<Args...> f, Args &&...args)
{
    Write(Level::Error, fmt::format(std::move(f), std::forward<Args>(args)...));
}

} // namespace fhu::log
