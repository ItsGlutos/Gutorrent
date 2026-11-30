#Requires -Version 5.1
<#
.SYNOPSIS
    Publishes the current Gutorrent build to GitHub Releases.

.DESCRIPTION
    Pushes master, creates the v<version> tag, creates (or reuses) the GitHub
    release and uploads the Inno Setup installer produced by
    build-installer.ps1. The API token is read from the Git credential manager
    unless -Token is provided.

    The tag uses the application version from src/base/version.h, so every
    release built with build-installer.ps1 is discoverable by the built-in
    updater (ProgramUpdater).

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File dist\windows\publish-release.ps1 `
        -Notes "Novo tema, icone oficial e atualizacao automatica."
#>
param(
    [string]$Tag,
    [string]$Notes = '',
    [string]$NotesFile,
    [string]$Token,
    [switch]$SkipPush,
    [switch]$Force,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

if ($NotesFile) {
    if (-not (Test-Path $NotesFile)) { throw "Notes file not found: $NotesFile" }
    $Notes = Get-Content $NotesFile -Raw
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$repoSlug = 'ItsGlutos/Gutorrent'
$apiUrl = "https://api.github.com/repos/$repoSlug"
$userAgent = 'Gutorrent-Release'

# Read the application version exactly like build-installer.ps1 does.
$versionHeader = Get-Content (Join-Path $repoRoot 'src\base\version.h') -Raw
$versionPart = {
    param([string]$name)
    [int]([regex]::Match($versionHeader, "#define\s+$name\s+(\d+)").Groups[1].Value)
}
$major = & $versionPart 'QBT_VERSION_MAJOR'
$minor = & $versionPart 'QBT_VERSION_MINOR'
$bugfix = & $versionPart 'QBT_VERSION_BUGFIX'
$build = & $versionPart 'QBT_VERSION_BUILD'
$status = [regex]::Match($versionHeader, '#define\s+QBT_VERSION_STATUS\s+"([^"]*)"').Groups[1].Value

$appVersion = "$major.$minor.$bugfix"
if ($build -ne 0) { $appVersion += ".$build" }
if ($status) { $appVersion += "-$status" }

if (-not $Tag) { $Tag = "v$appVersion" }

$installer = Join-Path $repoRoot "dist\installer\Gutorrent-$appVersion-x64-setup.exe"
if (-not (Test-Path $installer)) {
    throw "Installer not found: $installer. Run build-installer.ps1 first."
}
$assetName = Split-Path $installer -Leaf

Write-Host "Version:   $appVersion"
Write-Host "Tag:       $Tag"
Write-Host "Installer: $installer"

if (-not $DryRun) {
    if (-not $SkipPush) {
        $dirty = git -C $repoRoot status --porcelain
        if ($dirty) { throw "Working tree is not clean. Commit the changes first." }

        # Every published change needs a new version, otherwise existing
        # installations would never see it as an update.
        $remoteTag = git -C $repoRoot ls-remote --tags origin "refs/tags/$Tag"
        if ($remoteTag -and -not $Force) {
            throw "Tag $Tag already exists. Bump the version in src/base/version.h (e.g. alpha2) before publishing."
        }

        Write-Host '==> Pushing master' -ForegroundColor Cyan
        git -C $repoRoot push origin master
        if ($LASTEXITCODE -ne 0) { throw 'git push origin master failed' }
    }

    $existingTag = git -C $repoRoot tag --list $Tag
    if (-not $existingTag) {
        git -C $repoRoot tag $Tag
        if ($LASTEXITCODE -ne 0) { throw "Could not create tag $Tag" }
    }
    git -C $repoRoot push origin $Tag
    if ($LASTEXITCODE -ne 0) { throw "Could not push tag $Tag" }

    if (-not $Token) {
        $credential = "protocol=https`nhost=github.com`n`n" | git credential fill
        $Token = ($credential | Where-Object { $_ -like 'password=*' }) -replace '^password=', ''
    }
    if (-not $Token) { throw 'No GitHub token available.' }

    $headers = @{
        Authorization = "token $Token"
        'User-Agent'  = $userAgent
        Accept        = 'application/vnd.github+json'
    }

    $release = $null
    try {
        $release = Invoke-RestMethod -Uri "$apiUrl/releases/tags/$Tag" -Headers $headers -Method Get
        Write-Host "Release $Tag already exists; reusing it." -ForegroundColor Yellow
    }
    catch {
        $release = $null
    }

    if (-not $release) {
        Write-Host '==> Creating GitHub release' -ForegroundColor Cyan
        $payload = @{
            tag_name         = $Tag
            target_commitish = 'master'
            name             = "Gutorrent $appVersion"
            body             = $Notes
            draft            = $false
            prerelease       = $false
        } | ConvertTo-Json -Depth 5

        $release = Invoke-RestMethod -Uri "$apiUrl/releases" -Headers $headers -Method Post `
            -ContentType 'application/json' -Body $payload
    }

    $uploaded = $release.assets | Where-Object { $_.name -eq $assetName }
    if ($uploaded) {
        Write-Host "Asset $assetName already attached." -ForegroundColor Yellow
    }
    else {
        Write-Host '==> Uploading installer' -ForegroundColor Cyan
        $uploadUrl = "https://uploads.github.com/repos/$repoSlug/releases/$($release.id)/assets?name=$([Uri]::EscapeDataString($assetName))"
        Invoke-RestMethod -Uri $uploadUrl -Headers $headers -Method Post `
            -ContentType 'application/octet-stream' -InFile $installer | Out-Null
    }

    Write-Host "Release published: $($release.html_url)" -ForegroundColor Green
}
else {
    Write-Host 'Dry run: nothing was pushed or published.' -ForegroundColor Yellow
}
exit 0
