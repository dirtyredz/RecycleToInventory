<#
.SYNOPSIS
  Installs (or removes) RecycleNative as Grounded's Win64\dwmapi.dll proxy.
.DESCRIPTION
  Dry run by default: prints what it would do. Pass -Apply to change files.
  Install copies out\RecycleNative.dll -> Win64\dwmapi.dll and out\RecycleNative.pdb -> Win64\,
  verifies SHA256, and writes Win64\RecycleNative.installed (the DLL hash) as the ownership marker.
  Remove archives the log to <mod root>.tmpogs, then deletes those files and the log, but only when the marker exists and dwmapi.dll still
  matches it; a dwmapi.dll that is not ours is never touched or overwritten.
  UE4SS's parked dwmapi.dll.off is never touched.
  Refuses while Maine-Win64-Shipping is running. Ends with OK (exit 0) or FAILED (exit N).
.PARAMETER GameDir
  Grounded install folder (the one containing Maine\).
.PARAMETER Remove
  Uninstall instead of install.
.PARAMETER Apply
  Make the changes. Without it the script is a dry run.
.PARAMETER DryRun
  Force a dry run even with -Apply.
#>
[CmdletBinding()]
param(
    [string]$GameDir = 'C:\Program Files (x86)\Steam\steamapps\common\Grounded',
    [switch]$Remove,
    [switch]$Apply,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root   = Split-Path -Parent $PSScriptRoot
$win64  = Join-Path $GameDir 'Maine\Binaries\Win64'
$proxy  = Join-Path $win64 'dwmapi.dll'
$pdb    = Join-Path $win64 'RecycleNative.pdb'
$marker = Join-Path $win64 'RecycleNative.installed'
$log    = Join-Path $win64 'RecycleNative.log'
$dry    = $DryRun -or -not $Apply

function Get-Sha256([string]$Path) { (Get-FileHash $Path -Algorithm SHA256).Hash }

function Invoke-Change([string]$Text, [scriptblock]$Action) {
    Write-Host ($(if ($dry) { "[dry-run] " } else { "" }) + $Text)
    if (-not $dry) { & $Action }
}

try {
    if (-not (Test-Path $win64)) { throw "not a Grounded install: $GameDir" }
    if (Get-Process -Name 'Maine-Win64-Shipping' -ErrorAction SilentlyContinue) {
        throw 'Maine-Win64-Shipping is running; close the game first'
    }
    $ours = (Test-Path $marker) -and (Test-Path $proxy) -and ((Get-Content $marker -Raw).Trim() -eq (Get-Sha256 $proxy))

    if ($Remove) {
        if (-not (Test-Path $proxy) -and -not (Test-Path $marker)) { Write-Host 'not installed; nothing to do' }
        elseif (-not $ours) { throw "dwmapi.dll is not ours (no marker or hash differs); left untouched: $proxy" }
        else {
            if (Test-Path $log) {
                $archive = Join-Path $root ('.tmp\logs\RecycleNative-{0:yyyyMMdd-HHmmss}.log' -f (Get-Date))
                Invoke-Change "archive $log -> $archive" {
                    New-Item -ItemType Directory -Force (Split-Path $archive) | Out-Null
                    Copy-Item $log $archive
                }
            }
            foreach ($f in $proxy, $pdb, $marker, $log) {
                if (Test-Path $f) { Invoke-Change "delete $f" { Remove-Item -Force $f } }
            }
        }
    } else {
        $dll = Join-Path $root 'out\RecycleNative.dll'
        $srcPdb = Join-Path $root 'out\RecycleNative.pdb'
        if (-not (Test-Path $dll)) { throw "missing $dll (run scripts\build.ps1)" }
        if ((Test-Path $proxy) -and -not $ours) { throw "a foreign dwmapi.dll exists; refusing to overwrite: $proxy" }
        $h = Get-Sha256 $dll
        Invoke-Change "copy $dll -> $proxy" { Copy-Item $dll $proxy -Force }
        if (Test-Path $srcPdb) { Invoke-Change "copy $srcPdb -> $pdb" { Copy-Item $srcPdb $pdb -Force } }
        Invoke-Change "write marker $marker ($h)" { Set-Content -Path $marker -Value $h -Encoding ascii }
        if (-not $dry -and (Get-Sha256 $proxy) -ne $h) { throw "hash mismatch after copying $proxy" }
    }
    Write-Host $(if ($dry) { 'OK (exit 0) - dry run, nothing changed; pass -Apply to make the change' } else { 'OK (exit 0)' })
    exit 0
} catch {
    Write-Host "ERROR: $_"
    Write-Host 'FAILED (exit 1)'
    exit 1
}
