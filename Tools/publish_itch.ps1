# Package the game and push it to itch.io, where the itch app updates everyone's copy.
#
#   powershell -ExecutionPolicy Bypass -File Tools\publish_itch.ps1
#   powershell -ExecutionPolicy Bypass -File Tools\publish_itch.ps1 -SkipPackage   # push the last build again
#
# Needs the editor closed (packaging). The first time, run  D:\Tools\butler\butler.exe login  once and approve it in
# the browser. The itch page is Tools\itch_target.txt: "username/project-name:windows".
# Only the changed parts upload, so after the first push an update is quick.
#   ... -NoAnnounce   # push without posting to Discord
param([switch]$SkipPackage, [switch]$NoAnnounce)

$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot
$Butler = 'D:\Tools\butler\butler.exe'
$TargetFile = Join-Path $PSScriptRoot 'itch_target.txt'
$Bundle = 'D:\Builds\DCD\Windows'

if (-not (Test-Path $TargetFile)) { throw "Write your itch page into $TargetFile, like: yourname/dungeon-crawler-denver:windows" }
$Target = (Get-Content $TargetFile -Raw).Trim()

if (-not $SkipPackage) {
    & powershell -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'package_game.ps1')
    $Status = Get-Content 'D:\Builds\package_status.txt' -Raw
    if ($Status -notmatch 'PACKAGE_OK') { throw "Packaging failed: $Status" }
}

# The build stamp the package wrote, so the itch app shows the same number as the main menu.
$Ini = Get-Content (Join-Path $Root 'Config\DefaultGame.ini') -Raw
$Stamp = if ($Ini -match '(?m)^Stamp=(.+)$') { $Matches[1].Trim() } else { Get-Date -Format 'yyyy-MM-dd.HHmm' }

# Never ship a Saved folder (2026-12-07). Running the packaged game from $Bundle writes saves, profiles and settings there,
# and build 2026-12-07.1732 carried test ones: the itch app wrote them over every player's own. The old
# --ignore 'DungeonCrawlerDenver/Saved' matched nothing. Move any Saved folder out of the bundle, then refuse if one is left.
$SavedOut = Join-Path (Split-Path $Bundle) ("SavedFromBundle_" + (Get-Date -Format 'yyyyMMdd_HHmmss'))
Get-ChildItem $Bundle -Directory -Recurse -Filter 'Saved' -ErrorAction SilentlyContinue | Sort-Object { $_.FullName.Length } -Descending | ForEach-Object {
    $Dest = Join-Path $SavedOut ($_.FullName.Substring($Bundle.Length).TrimStart('\').Replace('\', '_'))
    New-Item -ItemType Directory -Force (Split-Path $Dest) | Out-Null
    Move-Item $_.FullName $Dest
    Write-Host "Moved $($_.FullName) out of the bundle (to $Dest)."
}
if (Get-ChildItem $Bundle -Directory -Recurse -Filter 'Saved' -ErrorAction SilentlyContinue) { throw "A Saved folder is still in $Bundle. Not pushing." }
if (Get-ChildItem $Bundle -Recurse -Include '*.sav', 'GameUserSettings.ini' -ErrorAction SilentlyContinue) { throw "Save files are in $Bundle. Not pushing." }

& $Butler push $Bundle $Target --userversion $Stamp --ignore '*.pdb' --ignore '**/Saved/**' --ignore '*.sav' --ignore 'Manifest_*.txt'
if ($LASTEXITCODE -ne 0) { throw "butler push failed ($LASTEXITCODE)" }
& $Butler status $Target
Write-Host "Pushed build $Stamp to $Target. The itch app will offer it to everyone."

# Tell the friends' Discord (Tools/announce_discord.py). A failed post never fails the push.
# Only once itch has finished processing the build (Zoe, 2026-12-07: "make sure that the message doesn't go out until
# the build is actually live"). While itch processes a build, butler status lists it with no version; the VERSION column
# only takes this stamp once the build is live. (Matching the stamp, not the tick: PowerShell 5.1 garbles the tick.)
function Test-Live {
    $Out = (& $Butler status $Target 2>&1 | Out-String)
    return $Out.Contains($Stamp)
}
$Live = $false
if (-not $NoAnnounce) {
    $Deadline = (Get-Date).AddMinutes(45)
    while (-not ($Live = Test-Live) -and (Get-Date) -lt $Deadline) {
        Write-Host "Waiting for itch to finish processing $Stamp ..."
        Start-Sleep -Seconds 30
    }
    if (-not $Live) {
        Write-Warning "itch has not finished processing $Stamp after 45 minutes, so nothing was posted. Post it later with: python Tools\announce_discord.py $Stamp"
    } else {
        Write-Host "Build $Stamp is live on itch."
    }
}
if ($Live -and (Test-Path (Join-Path $PSScriptRoot 'discord_webhook.txt'))) {
    & python (Join-Path $PSScriptRoot 'announce_discord.py') $Stamp
    if ($LASTEXITCODE -ne 0) { Write-Warning "The Discord post failed; the build is still on itch." }
}
