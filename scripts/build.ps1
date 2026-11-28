[CmdletBinding()]
param(
    [string]$QtPath = $env:QT_ROOT,
    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release",
    [string]$Generator = "Visual Studio 17 2022",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $root "build"

function Find-QtPath {
    param([string]$Requested)

    $candidates = @()
    if ($Requested) {
        $candidates += $Requested
    }
    if ($env:QTDIR) {
        $candidates += $env:QTDIR
    }

    foreach ($base in @("C:\Qt", "V:\QT")) {
        if (-not (Test-Path -LiteralPath $base)) {
            continue
        }
        $configs = Get-ChildItem -LiteralPath $base -Filter "Qt6Config.cmake" -Recurse -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match "msvc.*_64\\lib\\cmake\\Qt6\\Qt6Config.cmake$" } |
            Sort-Object FullName -Descending
        foreach ($config in $configs) {
            $candidates += (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $config.FullName))))
        }
    }

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate "bin\windeployqt.exe"))) {
            return (Resolve-Path -LiteralPath $candidate).Path
        }
    }
    return $null
}

$QtPath = Find-QtPath -Requested $QtPath
if (-not $QtPath) {
    throw "Qt 6 for MSVC x64 was not found. Pass -QtPath <...\msvc2019_64> or set the QT_ROOT environment variable."
}

Write-Host "Qt:      $QtPath"
Write-Host "Project: $root"
Write-Host "Config:  $Configuration"

if ($Clean -and (Test-Path -LiteralPath $buildDir)) {
    Remove-Item -LiteralPath $buildDir -Recurse -Force
}

$configureArgs = @(
    "-S", $root,
    "-B", $buildDir,
    "-G", $Generator,
    "-DCMAKE_PREFIX_PATH:PATH=$QtPath"
)

if ($Generator -like "Visual Studio *") {
    $configureArgs += @("-A", "x64")
} else {
    if (-not (Get-Command ninja -ErrorAction SilentlyContinue)) {
        throw "The selected generator requires Ninja. Install Ninja and run the script from an MSVC developer environment."
    }
    if (-not (Get-Command cl -ErrorAction SilentlyContinue)) {
        throw "Ninja requires the MSVC environment. Run this from a Visual Studio Developer PowerShell or let the CI action set it up."
    }
}

& cmake @configureArgs
if ($LASTEXITCODE -ne 0) {
    throw "CMake configuration failed."
}

& cmake --build $buildDir --config $Configuration --parallel
if ($LASTEXITCODE -ne 0) {
    throw "Build failed."
}

$exe = Join-Path $buildDir "$Configuration\SoundSwitcher.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    throw "Build finished, but the executable was not found: $exe"
}

Write-Host ""
Write-Host "Built: $exe" -ForegroundColor Green
