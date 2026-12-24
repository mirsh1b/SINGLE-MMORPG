#requires -Version 7.0
<#
Independently verify a real produced Windows export and manifest on native
Windows, then start the exported Godot executable headless in an isolated
directory. This is not a fabricated release and does not upload anything.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GamePackage,
    [Parameter(Mandatory)][string]$Manifest,
    [Parameter(Mandatory)][string]$Launcher,
    [string]$ExpectedEntry = 'offline-mmorpg.exe',
    [string]$SmokeScript = '',
    [int]$QuitAfter = 180,
    [switch]$KeepArtifacts
)
$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw 'Windows export startup gate requires native Windows.' }
if ($QuitAfter -lt 30 -or $QuitAfter -gt 10000) { throw 'Invalid smoke frame count.' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$packagePath = (Resolve-Path -LiteralPath $GamePackage).Path
$manifestPath = (Resolve-Path -LiteralPath $Manifest).Path
$launcherPath = (Resolve-Path -LiteralPath $Launcher).Path
$m = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json -AsHashtable
if ($m.schemaVersion -ne 1 -or $m.channel -ne 'stable') { throw 'Unexpected release manifest schema/channel.' }
$g = $m.game.platforms.'windows-x86_64'
$l = $m.launcher.platforms.'windows-x86_64'
if (!$g -or !$l -or !$g.files -or $g.entrypoint -cne $ExpectedEntry) { throw 'Missing actual Windows packages/entrypoint.' }
if ($g.files.Count -gt 10000 -or $g.files.Count -lt 1) { throw 'Unexpected file inventory count.' }

function Check-Asset($Package,[string]$Path) {
    $file = Get-Item -LiteralPath $Path
    if ($Package.asset -cne $file.Name -or [int64]$Package.size -ne $file.Length -or $Package.sha256 -cnotmatch '^[a-f0-9]{64}$') {
        throw "Asset metadata differs: $($file.Name)"
    }
    $address = [Uri]$Package.url
    if ($address.Scheme -cne 'https' -or $address.Host -cne 'github.com' -or
        !$address.AbsolutePath.StartsWith('/mirsh1b/SINGLE-MMORPG/releases/download/',[StringComparison]::Ordinal)) {
        throw 'Manifest asset is not from the canonical repository.'
    }
    if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant() -cne $Package.sha256) { throw "Asset hash differs: $Path" }
}
function Assert-PeX64([string]$Path,[bool]$Dll) {
    $f = [IO.File]::OpenRead($Path)
    try {
        $r = [IO.BinaryReader]::new($f)
        if ($f.Length -lt 1024 -or $r.ReadUInt16() -ne 0x5A4D) { throw "Not a PE binary: $Path" }
        $f.Position = 0x3c; $header = $r.ReadUInt32()
        if ($header -gt $f.Length - 24) { throw "Invalid PE offset: $Path" }
        $f.Position = $header
        if ($r.ReadUInt32() -ne 0x00004550 -or $r.ReadUInt16() -ne 0x8664) { throw "Not AMD64 PE: $Path" }
        if ($Dll) {
            $f.Position = $header + 22
            if (($r.ReadUInt16() -band 0x2000) -eq 0) { throw "Not a native DLL: $Path" }
        }
    } finally { $f.Dispose() }
}
function Assert-RelativePath([string]$Name) {
    if ([string]::IsNullOrWhiteSpace($Name) -or ([Text.Encoding]::UTF8.GetByteCount($Name)) -gt 240 -or $Name -match '^[\/]|\\|:|[\x00-\x1F]') { throw "Unsafe package path: $Name" }
    foreach ($part in $Name.Split('/')) {
        if (!$part -or $part -eq '.' -or $part -eq '..' -or $part.EndsWith('.') -or $part.EndsWith(' ') -or $part.Trim() -cne $part -or $part -match '[*?"<>|\x7F]' -or
            $part -match '^(?i:con|prn|aux|nul|clock\$|com[0-9]|lpt[0-9])(?:\.|$)') { throw "Unsafe Windows path component: $Name" }
    }
}
Check-Asset $g $packagePath
Check-Asset $l $launcherPath
Assert-PeX64 $launcherPath $false
if (!$g.files.ContainsKey($ExpectedEntry)) { throw 'Entrypoint not in manifest inventory.' }
$root = Join-Path ([IO.Path]::GetTempPath()) ('SINGLE-Windows-Export-' + [Guid]::NewGuid().ToString('N'))
$stage = Join-Path $root 'Installed Game Игры'
$save = Join-Path $root 'Portable save data'
$passed = $false
$process = $null
try {
    [void][IO.Directory]::CreateDirectory($stage)
    [void][IO.Directory]::CreateDirectory($save)
    $known = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $declared = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach ($key in $g.files.Keys) {
        Assert-RelativePath $key
        if (!$known.Add($key) -or $g.files[$key] -cnotmatch '^[a-f0-9]{64}$') { throw "Manifest duplicate/path/hash invalid: $key" }
        [void]$declared.Add($key)
    }
    $seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $files = 0; [int64]$total = 0
    $archive = [IO.Compression.ZipFile]::OpenRead($packagePath)
    try {
        if ($archive.Entries.Count -gt 10000) { throw 'Oversized archive inventory.' }
        foreach ($entry in $archive.Entries) {
            $isDir = $entry.FullName.EndsWith('/')
            $name = $entry.FullName.TrimEnd('/')
            Assert-RelativePath $name
            if (!$seen.Add($name)) { throw "Case-colliding ZIP member: $name" }
            $mode = ($entry.ExternalAttributes -shr 16) -band 0xF000
            if ($mode -eq 0xA000) { throw "Symlink ZIP entry: $name" }
            $target = [IO.Path]::GetFullPath((Join-Path $stage $name))
            if (!$target.StartsWith($stage + [IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)) { throw "Escaped stage: $name" }
            if ($isDir) { [void][IO.Directory]::CreateDirectory($target); continue }
            if (!$declared.Contains($name) -or $entry.Length -gt 1GB) { throw "Undeclared or oversized file: $name" }
            $total += $entry.Length
            if ($total -gt 2GB) { throw 'Expanded package exceeds limit.' }
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$target,$false)
            if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant() -cne $g.files[$name]) { throw "Installed file SHA mismatch: $name" }
            $files++
        }
    } finally { $archive.Dispose() }
    if ($files -ne $g.files.Count) { throw 'ZIP does not contain every declared file.' }
    $entrypoint = Join-Path $stage $ExpectedEntry
    Assert-PeX64 $entrypoint $false
    $nativeDlls = @($g.files.Keys | Where-Object { $_ -match '(?i)(^|/)(?:lib)?mmo\.windows\..*\.dll$' })
    if ($nativeDlls.Count -eq 0) { throw 'Godot Windows GDExtension DLL is missing from export.' }
    foreach ($dll in $nativeDlls) { Assert-PeX64 (Join-Path $stage $dll) $true }

    # Launch the actual packaged Godot executable under a real Windows process.
    # A headless gate is intentional on hosted Windows Server; it does not
    # claim physical-GPU FPS or player-controlled full game acceptance.
    $psi = [Diagnostics.ProcessStartInfo]::new()
    $psi.FileName = $entrypoint; $psi.WorkingDirectory = $stage
    $psi.UseShellExecute = $false; $psi.CreateNoWindow = $true
    $psi.RedirectStandardOutput = $true; $psi.RedirectStandardError = $true
    $engineLog = Join-Path $root 'actual-engine.log'
    foreach ($arg in @('--headless','--verbose','--log-file',$engineLog,'--quit-after',[string]$QuitAfter)) { [void]$psi.ArgumentList.Add($arg) }
    if ($SmokeScript) {
        if (!$SmokeScript.StartsWith('res://',[StringComparison]::Ordinal)) { throw 'Smoke script must be an exported res:// path.' }
        [void]$psi.ArgumentList.Add('--script'); [void]$psi.ArgumentList.Add($SmokeScript)
    }
    foreach ($arg in @('--','--save-root',$save)) { [void]$psi.ArgumentList.Add($arg) }
    $process = [Diagnostics.Process]::new(); $process.StartInfo = $psi
    if (!$process.Start()) { throw 'Real exported executable did not start.' }
    $stdoutTask = $process.StandardOutput.ReadToEndAsync()
    $stderrTask = $process.StandardError.ReadToEndAsync()
    if (!$process.WaitForExit(90000)) { throw 'Real Godot export timed out.' }
    $output = $stdoutTask.Result + [Environment]::NewLine + $stderrTask.Result
    if (!(Test-Path -LiteralPath $engineLog -PathType Leaf)) { throw "Engine log missing: $output" }
    $output += [Environment]::NewLine + (Get-Content -LiteralPath $engineLog -Raw)
    [IO.File]::WriteAllText((Join-Path $root 'godot-smoke.log'),$output)
    if ($process.ExitCode -ne 0) { throw "Godot export exit $($process.ExitCode): $output" }
    if ($output -notmatch 'Godot Engine v4\.8') { throw 'No Godot 4.8 engine start evidence from actual export.' }
    if ($output -match '(?im)SCRIPT ERROR|\bERROR:|Failed to load GDExtension|Cannot load library|No loader found') { throw "Godot reported startup errors: $output" }
    $passed = $true
    [pscustomobject]@{
        gate='native-windows-export-verified-startup'; result='PASS'; gameVersion=$m.game.version
        gameAssetSha256=$g.sha256; launcherAssetSha256=$l.sha256; filesVerified=$files
        nativeDlls=$nativeDlls; headlessExportStarted=$true; realWindows=$true; actualGameplayFullQA=$false
    } | ConvertTo-Json -Depth 4 -Compress
} finally {
    if ($null -ne $process) {
        if (!$process.HasExited) { $process.Kill(); [void]$process.WaitForExit(5000) }
        $process.Dispose()
    }
    if ($passed -and !$KeepArtifacts) { Remove-Item -LiteralPath $root -Recurse -Force }
    else { Write-Host "QA artifacts: $root" }
}
