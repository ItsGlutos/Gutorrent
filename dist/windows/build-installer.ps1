#Requires -Version 5.1
<#
.SYNOPSIS
    Builds Gutorrent (qBittorrent fork) and packages it with Inno Setup.

.DESCRIPTION
    Reproduces the full pipeline:
      1. configure + build qbittorrent.exe with CMake/Ninja against MSYS2 UCRT64;
      2. deploy the Qt runtime and MinGW DLLs into a staging folder;
      3. compile dist/windows/gutorrent.iss into an installer.

    Requirements: MSYS2 (UCRT64) with mingw-w64-ucrt-x86_64-{qt6-base, qt6-svg,
    qt6-tools, qt6-translations, libtorrent-rasterbar, boost, openssl, zlib,
    cmake, ninja}; Inno Setup 7.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File dist\windows\build-installer.ps1
    powershell -ExecutionPolicy Bypass -File dist\windows\build-installer.ps1 -SkipBuild
#>
param(
    [string]$BuildDir = 'C:\build-gutorrent',
    [string]$MsysRoot = 'C:\msys64',
    [int]$Jobs = 4,
    [string]$InnoSetup = 'C:\Program Files\Inno Setup 7\ISCC.exe',
    [switch]$SkipBuild,
    [switch]$SkipDeploy
)

$ErrorActionPreference = 'Stop'

$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$stage = Join-Path $BuildDir 'stage'
$ucrtBin = Join-Path $MsysRoot 'ucrt64\bin'

# Keep the installer version in sync with the application version header.
$versionHeader = Get-Content (Join-Path $repo 'src\base\version.h') -Raw
$versionPart = {
    param([string]$name)
    [int]([regex]::Match($versionHeader, "#define\s+$name\s+(\d+)").Groups[1].Value)
}
$appMajor = & $versionPart 'QBT_VERSION_MAJOR'
$appMinor = & $versionPart 'QBT_VERSION_MINOR'
$appBugfix = & $versionPart 'QBT_VERSION_BUGFIX'
$appBuild = & $versionPart 'QBT_VERSION_BUILD'
$appStatus = [regex]::Match($versionHeader, '#define\s+QBT_VERSION_STATUS\s+"([^"]*)"').Groups[1].Value

$appVersion = "$appMajor.$appMinor.$appBugfix"
if ($appBuild -ne 0) { $appVersion += ".$appBuild" }
if ($appStatus) { $appVersion += "-$appStatus" }
$appVersion4 = "$appMajor.$appMinor.$appBugfix.$appBuild"

if (-not (Test-Path $ucrtBin)) { throw "MSYS2 UCRT64 toolchain not found at $ucrtBin" }
$env:Path = "$ucrtBin;$MsysRoot\usr\bin;$env:Path"

function Invoke-Step([string]$Name, [scriptblock]$Action) {
    Write-Host "==> $Name" -ForegroundColor Cyan
    $global:LASTEXITCODE = 0
    & $Action
    if ($LASTEXITCODE -notin @(0, $null)) { throw "$Name failed (exit $LASTEXITCODE)" }
}

if (-not $SkipBuild) {
    Invoke-Step 'Configure (CMake/Ninja)' {
        & cmake -S $repo -B $BuildDir -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$MsysRoot\ucrt64"
    }
    Invoke-Step "Build qbittorrent.exe (jobs=$Jobs)" {
        & cmake --build $BuildDir --parallel $Jobs
    }
}

$exe = Join-Path $BuildDir 'qbittorrent.exe'
if (-not (Test-Path $exe)) { throw "Built executable not found: $exe" }

if (-not $SkipDeploy) {
    Write-Host '==> Stage application files' -ForegroundColor Cyan
    if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
    New-Item -ItemType Directory $stage | Out-Null
    Copy-Item $exe $stage
    Copy-Item (Join-Path $PSScriptRoot 'qt.conf') $stage
    Copy-Item (Join-Path $PSScriptRoot 'license.txt') $stage
    Copy-Item (Join-Path $PSScriptRoot 'README.txt') $stage
    # windeployqt may report a non-zero exit code for harmless missing optional
    # plugins, so validate the deployment by its result instead.
    & (Join-Path $ucrtBin 'windeployqt.exe') --release --compiler-runtime `
        --no-system-d3d-compiler --no-opengl-sw --dir $stage (Join-Path $stage 'qbittorrent.exe')
    $global:LASTEXITCODE = 0
    if (-not (Test-Path (Join-Path $stage 'Qt6Core.dll'))) {
        throw 'windeployqt did not deploy the Qt runtime'
    }
}

if (-not (Test-Path $InnoSetup)) { throw "Inno Setup compiler not found: $InnoSetup" }
Write-Host "==> Compile installer (Gutorrent $appVersion)" -ForegroundColor Cyan
Invoke-Step 'Compile installer (Inno Setup)' {
    & $InnoSetup "/DStageDir=$stage" "/DAppVersion=$appVersion" "/DAppVersion4=$appVersion4" `
        (Join-Path $PSScriptRoot 'gutorrent.iss')
}

$installer = Get-ChildItem (Join-Path $repo 'dist\installer') -Filter '*setup.exe' |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
Write-Host "Installer ready: $($installer.FullName)" -ForegroundColor Green
exit 0
