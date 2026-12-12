<#
.SYNOPSIS
    Copy the built plugin into a Mod Organizer 2 mod folder.

.DESCRIPTION
    Copies build\plugin\FollowerHelpUp.dll to <ModFolder>\SKSE\Plugins\.
    The settings file assets\FollowerHelpUp.ini is copied only when the mod
    folder has none yet, so numbers edited for a play test survive the next
    deploy; -OverwriteIni puts the defaults back.

    Close the game first: a running Skyrim keeps the .dll locked.

.PARAMETER ModFolder
    The mod's folder inside Mod Organizer 2's "mods" directory.

.EXAMPLE
    .\tools\deploy.ps1
    .\tools\deploy.ps1 -ModFolder 'E:\MO2\mods\Follower Help Up'
#>
[CmdletBinding()]
param(
    [string] $ModFolder = 'D:\MODLIST\MO2\mods\Follower Help Up',
    [switch] $OverwriteIni
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot

$dll = Join-Path $repo 'build\plugin\FollowerHelpUp.dll'
if (-not (Test-Path $dll)) {
    throw "No $dll -- build first: tools\build.ps1 -Preset plugin -Test"
}

$mods = Split-Path -Parent $ModFolder
if (-not (Test-Path $mods)) {
    throw "No folder $mods -- pass the mod's folder with -ModFolder"
}

$target = Join-Path $ModFolder 'SKSE\Plugins'
New-Item -ItemType Directory -Force $target | Out-Null
Copy-Item $dll $target -Force

$ini = Join-Path $repo 'assets\FollowerHelpUp.ini'
$targetIni = Join-Path $target 'FollowerHelpUp.ini'
if ((Test-Path $ini) -and ($OverwriteIni -or -not (Test-Path $targetIni))) {
    Copy-Item $ini $targetIni -Force
}

Write-Host "Deployed to $target"
Get-ChildItem $target | ForEach-Object {
    Write-Host ('  {0,10}  {1}  {2}' -f $_.Length, $_.LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss'), $_.Name)
}
