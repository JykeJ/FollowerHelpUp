#pragma once
// The page in SKSE Menu Framework: one slider per follower, how far they run
// to help someone up. Without the framework there is no page and everyone
// runs as far as the ini says.

namespace fhu::game
{

// Registers the page. Once, after the game's data is loaded. Returns quietly,
// with one line in the log, when the framework is not installed.
void InstallMenu();

} // namespace fhu::game
