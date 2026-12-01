<#
.SYNOPSIS
  Builds RecycleNative.dll (x64 Release, static CRT) and aobcheck.exe with CMake + MSVC, then
  checks every signature against an exe file.
.DESCRIPTION
  Runs at BelowNormal priority with at most 2 parallel build jobs (the game may be running).
  Output: <root>\out\RecycleNative.dll, RecycleNative.pdb, aobcheck.exe.
  Ends with OK (exit 0) or FAILED (exit N).
.PARAMETER CheckExe
  Exe file the signature check scans. Default: the offline copy C:\Tools\ghidra-proj\Maine-Win64-Shipping.exe.
  Pass '' to skip the check.
.PARAMETER DryRun
  Print the commands without running them.
#>
[CmdletBinding()]
param(
    [string]$CheckExe = 'C:\Tools\ghidra-proj\Maine-Win64-Shipping.exe',
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
$root  = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build'
$out   = Join-Path $root 'out'

function Invoke-Step([string]$Exe, [string[]]$StepArgs) {
    Write-Host "> $Exe $($StepArgs -join ' ')"
    if ($DryRun) { return }
    & $Exe @StepArgs
    if ($LASTEXITCODE -ne 0) { throw "$Exe exited $LASTEXITCODE" }
}

try {
    # Child processes (cmake, msbuild, cl) inherit BelowNormal from this process.
    if (-not $DryRun) { (Get-Process -Id $PID).PriorityClass = 'BelowNormal' }

    $cmake = (Get-Command cmake -ErrorAction SilentlyContinue).Source
    if (-not $cmake) {
        $cands = @((Join-Path $env:ProgramFiles 'CMake\bin\cmake.exe'),
                   (Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'))
        $cmake = $cands | Where-Object { Test-Path $_ } | Select-Object -First 1
    }
    if (-not $cmake -and -not $DryRun) { throw 'cmake not found (run scripts\ue4ss\install-cpp-toolchain.ps1 in the Grounded root)' }
    if (-not $cmake) { $cmake = 'cmake' }

    Invoke-Step $cmake @('-S', $root, '-B', $build, '-G', 'Visual Studio 17 2022', '-A', 'x64')
    Invoke-Step $cmake @('--build', $build, '--config', 'Release', '--parallel', '2')

    if (-not $DryRun) {
        New-Item -ItemType Directory -Force $out | Out-Null
        foreach ($f in 'RecycleNative.dll', 'RecycleNative.pdb', 'aobcheck.exe') {
            Copy-Item (Join-Path $build "Release\$f") $out -Force
        }
        $h = (Get-FileHash (Join-Path $out 'RecycleNative.dll') -Algorithm SHA256).Hash
        Write-Host "DLL: $out\RecycleNative.dll"
        Write-Host "SHA256: $h"
    }

    if ($CheckExe) {
        if (-not $DryRun -and -not (Test-Path $CheckExe)) { throw "check exe not found: $CheckExe" }
        Invoke-Step (Join-Path $out 'aobcheck.exe') @($CheckExe)
    }
    Write-Host 'OK (exit 0)'
    exit 0
} catch {
    Write-Host "ERROR: $_"
    Write-Host 'FAILED (exit 1)'
    exit 1
}
