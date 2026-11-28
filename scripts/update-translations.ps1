[CmdletBinding()]
param(
    [string]$QtPath = $env:QT_ROOT
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$tsFile = Join-Path $root "translations\soundswitcher_en.ts"
$qmFile = Join-Path $root "translations\soundswitcher_en.qm"

function Find-QtPath {
    param([string]$Requested)

    foreach ($candidate in @($Requested, $env:QTDIR, $env:QT_ROOT)) {
        if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate "bin\lupdate.exe"))) {
            return $candidate
        }
    }
    foreach ($base in @("C:\Qt", "V:\QT")) {
        if (-not (Test-Path -LiteralPath $base)) {
            continue
        }
        $configs = Get-ChildItem -LiteralPath $base -Filter "Qt6Config.cmake" -Recurse -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match "msvc.*_64\\lib\\cmake\\Qt6\\Qt6Config.cmake$" } |
            Sort-Object FullName -Descending
        foreach ($config in $configs) {
            $candidate = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $config.FullName)))
            if (Test-Path -LiteralPath (Join-Path $candidate "bin\lupdate.exe")) {
                return $candidate
            }
        }
    }
    return $null
}

$QtPath = Find-QtPath -Requested $QtPath
if (-not $QtPath) {
    throw "Qt was not found. Pass -QtPath <...\msvc2019_64>."
}

Push-Location $root
try {
    & (Join-Path $QtPath "bin\lupdate.exe") -recursive -no-obsolete -locations none -target-language en src qml -ts $tsFile
    if ($LASTEXITCODE -ne 0) {
        throw "lupdate failed."
    }

    & (Join-Path $QtPath "bin\lrelease.exe") $tsFile -qm $qmFile
    if ($LASTEXITCODE -ne 0) {
        throw "lrelease failed."
    }
} finally {
    Pop-Location
}

Write-Host "Updated: $tsFile"
Write-Host "Compiled: $qmFile"
