$ErrorActionPreference = 'Stop'
$root = (Get-Location).Path
$out = Join-Path $env:RUNNER_TEMP 'single-export'
$game = Join-Path $out 'SingleMMORPG.exe'
$data = Join-Path $env:RUNNER_TEMP ('single-world-' + [guid]::NewGuid().ToString())
New-Item $out,$data -ItemType Directory -Force | Out-Null
& $env:GODOT --headless --path game --editor --import
if ($LASTEXITCODE -ne 0) { throw 'Editor import failed' }
& $env:GODOT --headless --path game --export-release 'Windows Desktop' $game
if ($LASTEXITCODE -ne 0 -or !(Test-Path $game)) { throw 'Windows export failed' }
if (!(Get-ChildItem $out -Recurse -Filter '*windows.template_release.x86_64.dll')) { throw 'Export missing native library' }
$p = Start-Process -PassThru -FilePath $game -ArgumentList @('--headless','--','--verify-install','--save-root',('"' + $data + '"')) -WorkingDirectory $out
if (!$p.WaitForExit(90000)) { $p.Kill(); throw 'Exported game timed out' }
if ($p.ExitCode -ne 0) { throw "Windows game exit: $($p.ExitCode)" }
$qa = Get-Content (Join-Path $data 'install-verification.json') -Raw | ConvertFrom-Json
if (!$qa.passed -or $qa.backend -cne 'Windows' -or $qa.npc_count -ne 1999 -or $qa.landmarks -ne 21 -or $qa.creatures -ne 633 -or $qa.ticks -lt 25) { throw 'No genuine save/reload verification from native world' }
$qa | ConvertTo-Json
$zip = Join-Path $root 'single-mmorpg-windows-amd64.zip'
python -c "from pathlib import Path; import sys,zipfile; root=Path(sys.argv[1]); z=zipfile.ZipFile(sys.argv[2],'x',zipfile.ZIP_DEFLATED); [z.write(p,p.relative_to(root).as_posix()) for p in sorted(root.rglob('*')) if p.is_file()]; z.close()" $out $zip
if ($LASTEXITCODE -ne 0) { throw 'Canonical package failed' }
Get-FileHash $zip -Algorithm SHA256
