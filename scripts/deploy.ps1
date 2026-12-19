param(
    [string]$GameDir = "C:\Program Files (x86)\Steam\steamapps\common\Cyberpunk 2077"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot

$PluginDest = Join-Path $GameDir "red4ext\plugins\AtelierBodyCompat"
$ScriptsDest = Join-Path $GameDir "r6\scripts\AtelierBodyCompat"

New-Item -ItemType Directory -Force -Path $PluginDest | Out-Null
New-Item -ItemType Directory -Force -Path $ScriptsDest | Out-Null

Remove-Item -Force (Join-Path $ScriptsDest "*.reds") -ErrorAction SilentlyContinue
Copy-Item -Force (Join-Path $RepoRoot "plugin\build\AtelierBodyCompat.dll") (Join-Path $PluginDest "AtelierBodyCompat.dll")
Copy-Item -Force (Join-Path $RepoRoot "r6\scripts\AtelierBodyCompat\*.reds") $ScriptsDest

Write-Host "Deployed AtelierBodyCompat.dll -> $PluginDest"
Write-Host "Deployed Redscript files -> $ScriptsDest"
