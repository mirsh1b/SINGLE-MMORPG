param(
    [string]$Tag = 'v0.1.1',
    [string]$GameVersion = '0.1.1',
    [string]$LauncherVersion = '0.1.3',
    [string]$PreviousVersion = '0.1.2',
    [switch]$UsePublishedPrevious
)
$ErrorActionPreference = 'Stop'
$root = (Get-Location).Path
$out = Join-Path $root 'SINGLE-MMORPG-Launcher.exe'
$old = Join-Path $env:RUNNER_TEMP 'single-previous-launcher.exe'
$game = Join-Path $root 'single-mmorpg-windows-amd64.zip'
$manifest = Join-Path $root 'launcher-manifest-v1.json'
Push-Location launcher
try {
    if ($UsePublishedPrevious) {
        # Actual public stable 0.1.2, not a version-stamped new-source fixture.
        if ($PreviousVersion -ne '0.1.2') { throw 'Unexpected previous stable version' }
        Invoke-WebRequest -Uri 'https://github.com/mirsh1b/SINGLE-MMORPG/releases/download/v0.1.0/SINGLE-MMORPG-Launcher.exe' -OutFile $old
        if ((Get-FileHash $old -Algorithm SHA256).Hash.ToLowerInvariant() -cne 'b574f74b5c48b9904daa013c93958179e75b6fb564030f6e7f587db3fc6ebf41') { throw 'Previous public launcher integrity failure' }
    } else {
        go build -trimpath -ldflags "-H windowsgui -X main.launcherVersion=$PreviousVersion" -o $old .
        if ($LASTEXITCODE -ne 0) { throw 'Previous launcher build failed' }
    }
    go build -trimpath -ldflags "-H windowsgui -X main.launcherVersion=$LauncherVersion" -o $out .
    if ($LASTEXITCODE -ne 0) { throw 'Candidate launcher build failed' }
} finally { Pop-Location }
python tools/launcher/build_manifest.py --tag $Tag --game $GameVersion windows-x86_64 $game SingleMMORPG.exe --launcher $LauncherVersion windows-x86_64 $out --out $manifest
if ($LASTEXITCODE -ne 0) { throw 'Manifest inventory generation failed' }
$env:SINGLE_QA_WINDOWS_PACKAGE = $game
$env:SINGLE_QA_WINDOWS_MANIFEST = $manifest
Push-Location launcher
try {
    go test -count=1 -v -run '^TestHostedWindowsActual(InstallUpdateAndOffline|ExportInstall)$' .
    if ($LASTEXITCODE -ne 0) { throw 'Actual portable install/update/offline test failed' }
} finally { Pop-Location }
./tools/launcher/verify_windows_export.ps1 -GamePackage $game -Manifest $manifest -Launcher $out -ExpectedEntry 'SingleMMORPG.exe'
./tools/launcher/test_windows_portable.ps1 -OldLauncher $old -NewLauncher $out -OldVersion $PreviousVersion -NewVersion $LauncherVersion
