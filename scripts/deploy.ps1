[CmdletBinding()]
param(
    [string]$QtPath = $env:QT_ROOT,
    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release",
    [string]$Version = "1.2.0",
    [string]$Generator = "Visual Studio 17 2022",
    [switch]$SkipBuild,
    [switch]$NoZip,
    [switch]$SkipInstaller
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $root "build"
$distRoot = Join-Path $root "dist"

if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot "build.ps1") -QtPath $QtPath -Configuration $Configuration -Generator $Generator
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed."
    }
}

$exe = Join-Path $buildDir "$Configuration\SoundSwitcher.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    throw "Executable not found: $exe. Build the project first or omit -SkipBuild."
}

$detectedQt = $QtPath
if (-not $detectedQt) {
    $detectedQt = $env:QT_ROOT
}
if (-not $detectedQt) {
    $configs = @()
    foreach ($base in @("C:\Qt", "V:\QT")) {
        if (Test-Path -LiteralPath $base) {
            $configs += Get-ChildItem -LiteralPath $base -Filter "Qt6Config.cmake" -Recurse -ErrorAction SilentlyContinue |
                Where-Object { $_.FullName -match "msvc.*_64\\lib\\cmake\\Qt6\\Qt6Config.cmake$" }
        }
    }
    if ($configs.Count -gt 0) {
        $detectedQt = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent (Split-Path -Parent ($configs[0].FullName))))
    }
}
if (-not $detectedQt) {
    throw "Qt was not found. Pass -QtPath <...\msvc2019_64>."
}

$windeployqt = Join-Path $detectedQt "bin\windeployqt.exe"
if (-not (Test-Path -LiteralPath $windeployqt)) {
    throw "windeployqt was not found in $detectedQt\bin."
}

$packageName = "SoundSwitcher-$Version-win64"
$packageDir = Join-Path $distRoot $packageName
if (Test-Path -LiteralPath $packageDir) {
    Remove-Item -LiteralPath $packageDir -Recurse -Force
}
New-Item -ItemType Directory -Path $packageDir -Force | Out-Null

$packageExe = Join-Path $packageDir "SoundSwitcher.exe"
Copy-Item -LiteralPath $exe -Destination $packageExe

$env:Path = (Join-Path $detectedQt "bin") + ";" + $env:Path

# windeployqt can locate the MSVC redistributable itself only when
# VCINSTALLDIR is known to the process. Derive it from vswhere when possible.
if (-not $env:VCINSTALLDIR) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path -LiteralPath $vswhere) {
        $vsInstalls = & $vswhere -all -products * -property installationPath
        foreach ($vsInstall in $vsInstalls) {
            $vcRoot = Join-Path $vsInstall "VC"
            if (Test-Path -LiteralPath (Join-Path $vcRoot "Redist\MSVC")) {
                $env:VCINSTALLDIR = $vcRoot + "\"
                Write-Host "Visual C++: $($env:VCINSTALLDIR)"
                break
            }
        }
    }
}

Write-Host "Deploying Qt dependencies with windeployqt..."
& $windeployqt `
    --release `
    --compiler-runtime `
    --no-translations `
    --no-system-dxc-compiler `
    --exclude-plugins qpdf `
    --skip-plugin-types qmltooling,generic,platforminputcontexts,networkinformation,tls `
    --qmldir (Join-Path $root "qml") `
    --dir $packageDir `
    $packageExe
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed."
}

# Fallback: copy the VC runtime explicitly if windeployqt could not find it.
$hasVcRuntime = Test-Path -LiteralPath (Join-Path $packageDir "vcruntime140.dll")
if (-not $hasVcRuntime -and $env:VCINSTALLDIR) {
    $redistRoot = Join-Path $env:VCINSTALLDIR "Redist\MSVC"
    if (Test-Path -LiteralPath $redistRoot) {
        $crtDirs = Get-ChildItem -Path (Join-Path $redistRoot "*\x64\Microsoft.VC143.CRT") -Directory -ErrorAction SilentlyContinue |
            Sort-Object FullName -Descending
        if ($crtDirs.Count -gt 0) {
            Copy-Item -Path (Join-Path $crtDirs[0].FullName "*.dll") -Destination $packageDir -Force
            $hasVcRuntime = Test-Path -LiteralPath (Join-Path $packageDir "vcruntime140.dll")
            if ($hasVcRuntime) {
                Write-Host "Copied MSVC runtime from $($crtDirs[0].FullName)"
            }
        }
    }
}
if (-not $hasVcRuntime) {
    Write-Warning "MSVC runtime DLLs were not copied. Install the VC++ 2015-2022 x64 redistributable on target machines."
} else {
    # The redistributable installer is redundant once its DLLs are next to the app.
    Remove-Item -LiteralPath (Join-Path $packageDir "vc_redist.x64.exe") -Force -ErrorAction SilentlyContinue
}

$readme = Join-Path $root "README.md"
if (Test-Path -LiteralPath $readme) {
    Copy-Item -LiteralPath $readme -Destination (Join-Path $packageDir "README.md")
}
$readmeEn = Join-Path $root "README.en.md"
if (Test-Path -LiteralPath $readmeEn) {
    Copy-Item -LiteralPath $readmeEn -Destination (Join-Path $packageDir "README.en.md")
}
$docs = Join-Path $root "docs"
if (Test-Path -LiteralPath $docs) {
    Copy-Item -LiteralPath $docs -Destination $packageDir -Recurse
}
foreach ($fileName in @("LICENSE", "THIRD-PARTY-NOTICES.md", "CHANGELOG.md")) {
    $source = Join-Path $root $fileName
    if (Test-Path -LiteralPath $source) {
        Copy-Item -LiteralPath $source -Destination (Join-Path $packageDir $fileName)
    }
}
$licenseDir = Join-Path $root "licenses"
if (Test-Path -LiteralPath $licenseDir) {
    Copy-Item -LiteralPath $licenseDir -Destination $packageDir -Recurse
}

$required = @(
    "SoundSwitcher.exe",
    "Qt6Core.dll",
    "Qt6Gui.dll",
    "Qt6Widgets.dll",
    "Qt6Quick.dll",
    "Qt6Qml.dll",
    "Qt6QuickControls2.dll",
    "Qt6Network.dll",
    "Qt6Svg.dll",
    "platforms\qwindows.dll",
    "qml\QtQuick\Controls\Basic\qtquickcontrols2basicstyleplugin.dll"
)
foreach ($relative in $required) {
    $target = Join-Path $packageDir $relative
    if (-not (Test-Path -LiteralPath $target)) {
        Write-Warning "Expected deployment file is missing: $relative"
    }
}

$sizeMb = [math]::Round((Get-ChildItem -LiteralPath $packageDir -Recurse -File | Measure-Object -Property Length -Sum).Sum / 1MB, 1)
Write-Host "Portable package: $packageDir ($sizeMb MB)" -ForegroundColor Green

if (-not $NoZip) {
    $zipPath = Join-Path $distRoot "$packageName-portable.zip"
    if (Test-Path -LiteralPath $zipPath) {
        Remove-Item -LiteralPath $zipPath -Force
    }

    $sevenZip = "C:\Program Files\7-Zip\7z.exe"
    if (Test-Path -LiteralPath $sevenZip) {
        Push-Location $distRoot
        try {
            & $sevenZip a -tzip -mx=9 $zipPath $packageName | Out-Null
            if ($LASTEXITCODE -ne 0) {
                throw "7-Zip failed to create the archive."
            }
        } finally {
            Pop-Location
        }
    } else {
        Compress-Archive -Path $packageDir -DestinationPath $zipPath -CompressionLevel Optimal
    }

    $hash = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash
    Set-Content -LiteralPath (Join-Path $distRoot "$packageName-portable.zip.sha256") -Value "$hash  $packageName-portable.zip" -Encoding ASCII
    Write-Host "Archive: $zipPath" -ForegroundColor Green
    Write-Host "SHA256:  $hash"
}

if (-not $SkipInstaller) {
    $isccCandidates = @()
    if ($env:ISCC_PATH) {
        $isccCandidates += $env:ISCC_PATH
    }
    $isccCandidates += @(
        (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 6\ISCC.exe"),
        (Join-Path ${env:ProgramFiles(x86)} "Inno Setup 6\ISCC.exe"),
        (Join-Path $env:ProgramFiles "Inno Setup 6\ISCC.exe")
    )

    $iscc = $null
    foreach ($candidate in $isccCandidates) {
        if ($candidate -and (Test-Path -LiteralPath $candidate)) {
            $iscc = $candidate
            break
        }
    }

    if (-not $iscc) {
        Write-Warning "Inno Setup 6 was not found. Install it to build the setup executable, or pass -SkipInstaller."
    } else {
        Write-Host "Building Inno Setup installer..."
        $issFile = Join-Path $root "installer\SoundSwitcher.iss"

        # Inno Setup needs a UTF-8 BOM to read the Russian strings correctly.
        $issBytes = [System.IO.File]::ReadAllBytes($issFile)
        $hasBom = $issBytes.Length -ge 3 -and $issBytes[0] -eq 0xEF -and $issBytes[1] -eq 0xBB -and $issBytes[2] -eq 0xBF
        if (-not $hasBom) {
            $issText = [System.IO.File]::ReadAllText($issFile, [System.Text.Encoding]::UTF8)
            $utf8Bom = New-Object System.Text.UTF8Encoding($true)
            [System.IO.File]::WriteAllText($issFile, $issText, $utf8Bom)
        }

        $installerLog = & $iscc "/DMyAppVersion=$Version" $issFile 2>&1
        if ($LASTEXITCODE -ne 0) {
            $installerLog | Select-Object -Last 30 | Out-String | Write-Host
            throw "Inno Setup compilation failed."
        }

        $setupPath = Join-Path $distRoot "SoundSwitcher-$Version-setup.exe"
        if (-not (Test-Path -LiteralPath $setupPath)) {
            throw "Setup executable was not produced: $setupPath"
        }

        $setupHash = (Get-FileHash -LiteralPath $setupPath -Algorithm SHA256).Hash
        Set-Content -LiteralPath "$setupPath.sha256" -Value "$setupHash  SoundSwitcher-$Version-setup.exe" -Encoding ASCII
        $installerLog | Select-Object -Last 3 | Out-String | Write-Host
        Write-Host "Installer: $setupPath" -ForegroundColor Green
        Write-Host "SHA256:    $setupHash"
    }
}

exit 0
