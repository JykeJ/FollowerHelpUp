# SKSE Menu Framework SDK

The menu page (`src/game/Menu.cpp`) is built against `SKSEMenuFramework.h`, which is
**not committed here**: it is third-party code carrying no licence notice in the file, so
this repo references it rather than redistributing it.

## Getting it

Download **"SKSEMenuFramework Header"** from the Files tab of
[SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) and
extract `SKSEMenuFramework.h` into this directory.

Last built against **3.11** (the header).

## What it is

A single self-contained header. It declares the ImGui API under namespace `ImGuiMCP` and
forwards every call into `SKSEMenuFramework.dll` through `GetProcAddress`, so there is
nothing to link.

## Runtime

The framework is a **soft** dependency: without `Data/SKSE/Plugins/SKSEMenuFramework.dll`
there is no page, `InstallMenu()` says so in the log, and followers run as far as
`DefaultRunDistance` in `FollowerHelpUp.ini` says.
