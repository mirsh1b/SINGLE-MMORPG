$ErrorActionPreference = 'Stop'
$root = (Get-Location).Path
$out = Join-Path $root 'SINGLE-MMORPG-Launcher.exe'
$old = Join-Path $env:RUNNER_TEMP 'single-launcher-0.1.1.exe'
$game = Join-Path $root 'single-mmorpg-windows-amd64.zip'
$manifest = Join-Path $root 'launcher-manifest-v1.json'
Push-Location launcher
try {
    go build -trimpath -ldflags '-H windowsgui -X main.launcherVersion=0.1.1' -o $old .
    if ($LASTEXITCODE -ne 0) { throw 'Previous launcher build failed' }
    go build -trimpath -ldflags '-H windowsgui -X main.launcherVersion=0.1.2' -o $out .
    if ($LASTEXITCODE -ne 0) { throw 'Candidate launcher build failed' }
} finally { Pop-Location }
python tools/launcher/build_manifest.py --tag v0.1.0 --game 0.1.0 windows-x86_64 $game SingleMMORPG.exe --launcher 0.1.2 windows-x86_64 $out --out $manifest
if ($LASTEXITCODE -ne 0) { throw 'Manifest inventory generation failed' }
$env:SINGLE_QA_WINDOWS_PACKAGE = $game
$env:SINGLE_QA_WINDOWS_MANIFEST = $manifest
Push-Location launcher
try {
    go test -count=1 -v -run '^TestHostedWindowsActual(InstallUpdateAndOffline|ExportInstall)$' .
    if ($LASTEXITCODE -ne 0) { throw 'Actual portable install/update/offline test failed' }
} finally { Pop-Location }
./tools/launcher/verify_windows_export.ps1 -GamePackage $game -Manifest $manifest -Launcher $out -ExpectedEntry 'SingleMMORPG.exe'
./tools/launcher/test_windows_portable.ps1 -OldLauncher $old -NewLauncher $out -OldVersion '0.1.1' -NewVersion '0.1.2'
