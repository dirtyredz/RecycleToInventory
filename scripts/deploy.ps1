<#
.SYNOPSIS
  Installs (or removes) the RecycleNativeLoader mod and RecycleNative.dll into a Grounded UE4SS install.
.DESCRIPTION
  Copies out\RecycleNative.dll (+ .pdb) and dist\RecycleNativeLoader\* into
  <GameDir>\Maine\Binaries\Win64\ue4ss\Mods\RecycleNativeLoader\, verifying SHA256 after each copy.
  Refuses to run while Maine-Win64-Shipping is running. Ends with OK (exit 0) or FAILED (exit N).
.PARAMETER GameDir
  Grounded install folder (the one containing Maine\).
.PARAMETER Remove
  Delete the installed mod folder instead.
.PARAMETER DryRun
  Print what would happen; change nothing.
#>
[CmdletBinding()]
param(
    [string]$GameDir = 'C:\Program Files (x86)\Steam\steamapps\common\Grounded',
    [switch]$Remove,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root   = Split-Path -Parent $PSScriptRoot
$target = Join-Path $GameDir 'Maine\Binaries\Win64\ue4ss\Mods\RecycleNativeLoader'

function Copy-Verified([string]$Src, [string]$Dst) {
    Write-Host "copy $Src -> $Dst"
    if ($DryRun) { return }
    New-Item -ItemType Directory -Force (Split-Path $Dst) | Out-Null
    Copy-Item $Src $Dst -Force
    if ((Get-FileHash $Src -Algorithm SHA256).Hash -ne (Get-FileHash $Dst -Algorithm SHA256).Hash) {
        throw "hash mismatch after copying $Dst"
    }
}

try {
    if (-not (Test-Path (Join-Path $GameDir 'Maine\Binaries\Win64'))) { throw "not a Grounded install: $GameDir" }
    if (Get-Process -Name 'Maine-Win64-Shipping' -ErrorAction SilentlyContinue) {
        throw 'Maine-Win64-Shipping is running; close the game first'
    }

    if ($Remove) {
        Write-Host "remove $target"
        if (-not $DryRun -and (Test-Path $target)) { Remove-Item -Recurse -Force $target }
    } else {
        $dll = Join-Path $root 'out\RecycleNative.dll'
        $pdb = Join-Path $root 'out\RecycleNative.pdb'
        if (-not (Test-Path $dll)) { throw "missing $dll (run scripts\build.ps1)" }
        Copy-Verified $dll (Join-Path $target 'RecycleNative.dll')
        if (Test-Path $pdb) { Copy-Verified $pdb (Join-Path $target 'RecycleNative.pdb') }
        Copy-Verified (Join-Path $root 'dist\RecycleNativeLoader\Scripts\main.lua') (Join-Path $target 'Scripts\main.lua')
        Copy-Verified (Join-Path $root 'dist\RecycleNativeLoader\enabled.txt') (Join-Path $target 'enabled.txt')
    }
    Write-Host 'OK (exit 0)'
    exit 0
} catch {
    Write-Host "ERROR: $_"
    Write-Host 'FAILED (exit 1)'
    exit 1
}
