#pragma once
// The plugin's precompiled header: the game library, which every file under
// src/game includes anyway. src/core and the tests are built without it and
// never see it.

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

// The file the game library generates to declare the plugin to SKSE writes
// its strings as "..."sv, and is compiled with this header.
using namespace std::literals;
