#requires -Version 7.0
<#
Native Windows self-update smoke. Requires the actual Old/New Win64 launcher
binaries built from the intended sources with distinct embedded versions.
It never publishes releases, modifies production endpoints or fakes GitHub.
Headless local UI/backend + real EXE replacement are tested; the actual
exported game is checked separately by verify_windows_export.ps1.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$OldLauncher,
    [Parameter(Mandatory)][string]$NewLauncher,
    [Parameter(Mandatory)][string]$OldVersion,
    [Parameter(Mandatory)][string]$NewVersion,
    [switch]$KeepArtifacts
)
$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw 'This gate must run on native Windows, not Wine/cross-compile.' }
if ($OldVersion -eq $NewVersion) { throw 'Two distinct built launcher versions required.' }
$oldSource = (Resolve-Path -LiteralPath $OldLauncher).Path
$newSource = (Resolve-Path -LiteralPath $NewLauncher).Path
$oldHash = (Get-FileHash -LiteralPath $oldSource -Algorithm SHA256).Hash.ToLowerInvariant()
$newHash = (Get-FileHash -LiteralPath $newSource -Algorithm SHA256).Hash.ToLowerInvariant()
if ($oldHash -eq $newHash) { throw 'Old/new executable hashes identical.' }
$root = Join-Path ([IO.Path]::GetTempPath()) ('SINGLE-Win-QA-' + [Guid]::NewGuid().ToString('N'))
$folder = Join-Path $root 'Portable Games Игры'
$working = Join-Path $root 'Unrelated working directory'
$legacy = Join-Path $root 'Isolated LocalAppData'
$target = Join-Path $folder 'SINGLE MMORPG Launcher.exe'
$data = Join-Path $folder 'SINGLE-MMORPG'
$stage = Join-Path $folder '.launcher-next-qa'
$helperPath = Join-Path $stage 'update.exe'
$old = $null; $helper = $null; $newProcess = $null; $http = $null
$originalLocal = $env:LOCALAPPDATA
$passed = $false

function Start-OwnedProcess([string]$File, [string[]]$Arguments, [string]$Cwd) {
    $psi = [Diagnostics.ProcessStartInfo]::new()
    $psi.FileName = $File
    $psi.WorkingDirectory = $Cwd
    $psi.UseShellExecute = $false
    $psi.CreateNoWindow = $true
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    foreach ($arg in $Arguments) { [void]$psi.ArgumentList.Add($arg) }
    $p = [Diagnostics.Process]::new(); $p.StartInfo = $psi
    if (!$p.Start()) { throw "Unable to start $File" }
    return $p
}
function Invoke-LauncherPost([Net.Http.HttpClient]$Client,[string]$BaseUrl,[string]$Action) {
    $req = [Net.Http.HttpRequestMessage]::new([Net.Http.HttpMethod]::Post, $BaseUrl + 'api/' + $Action)
    $req.Content = [Net.Http.ByteArrayContent]::new([Text.Encoding]::UTF8.GetBytes('{}'))
    $req.Content.Headers.ContentType = [Net.Http.Headers.MediaTypeHeaderValue]::new('application/json')
    [void]$req.Headers.TryAddWithoutValidation('Origin', ([Uri]$BaseUrl).GetLeftPart([UriPartial]::Authority))
    try {
        $rsp = $Client.SendAsync($req).GetAwaiter().GetResult()
        try {
            [void]$rsp.EnsureSuccessStatusCode()
            return $rsp.Content.ReadAsStringAsync().GetAwaiter().GetResult() | ConvertFrom-Json
        } finally { $rsp.Dispose() }
    } finally { $req.Dispose() }
}
function Stop-Owned([Diagnostics.Process]$Process) {
    if ($null -ne $Process) {
        try {
            if (!$Process.HasExited) { $Process.Kill(); [void]$Process.WaitForExit(5000) }
        } catch { Write-Warning $_ }
        finally { $Process.Dispose() }
    }
}

try {
    foreach ($p in @($folder,$working,$legacy,$stage)) { [void][IO.Directory]::CreateDirectory($p) }
    $env:LOCALAPPDATA = $legacy  # never inspect or migrate the runner's real AppData
    Copy-Item -LiteralPath $oldSource -Destination $target
    Copy-Item -LiteralPath $newSource -Destination $helperPath

    $old = Start-OwnedProcess $target @('--no-browser') $working
    $stderr = $old.StandardError.ReadToEndAsync()
    $line = $old.StandardOutput.ReadLineAsync()
    if (!$line.Wait(30000) -or [string]::IsNullOrWhiteSpace($line.Result)) { throw 'Old launcher did not emit local UI endpoint.' }
    $url = $line.Result.Trim()
    if ($url -notmatch '^http://127\.0\.0\.1:[0-9]+/[0-9a-f]{48}/$') { throw 'Unsafe or malformed local UI endpoint.' }
    $http = [Net.Http.HttpClient]::new(); $http.Timeout = [TimeSpan]::FromSeconds(5)
    $state = $null
    for ($i=0; $i -lt 100; $i++) {
        $state = $http.GetStringAsync($url + 'api/state').GetAwaiter().GetResult() | ConvertFrom-Json
        if (!$state.busy) { break }
        Start-Sleep -Milliseconds 250
    }
    if ($null -eq $state -or $state.busy -or $state.launcherVersion -ne $OldVersion) { throw 'Old launcher never became ready with intended version.' }
    if ([IO.Path]::GetFullPath([string]$state.directory) -ine [IO.Path]::GetFullPath($data)) { throw 'Launcher did not use sibling portable root.' }
    if (!(Test-Path -LiteralPath (Join-Path $data 'games') -PathType Container) -or
        !(Test-Path -LiteralPath (Join-Path $data 'data') -PathType Container)) { throw 'Portable subfolders absent.' }
    if (Test-Path -LiteralPath (Join-Path $legacy 'SINGLE-MMORPG')) { throw 'Unexpected AppData fallback.' }
    if ($state.canPlay) { throw 'Fresh isolated install incorrectly claims local game available.' }
    $sentinel = Join-Path $data 'data/save-sentinel.txt'
    [IO.File]::WriteAllText($sentinel, 'portable existing save', [Text.Encoding]::UTF8)

    # Real verified helper/executable replacement on native Windows. It must
    # wait while old process owns the lock, not overwrite a running EXE.
    $helper = Start-OwnedProcess $helperPath @('--apply-update',$target,$data,$newHash,$NewVersion,'--no-browser') $working
    $helperOut = $helper.StandardOutput.ReadToEndAsync()
    $helperErr = $helper.StandardError.ReadToEndAsync()
    Start-Sleep -Milliseconds 800
    if ($helper.HasExited) { throw "Helper exited before old process unlocked ($($helper.ExitCode))." }
    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant() -ne $oldHash) { throw 'Running EXE was replaced before lock release.' }
    $quit = Invoke-LauncherPost $http $url 'quit'
    if (!$quit.ok -or !$old.WaitForExit(10000) -or $old.ExitCode -ne 0) { throw 'Old launcher failed controlled shutdown.' }
    if (!$helper.WaitForExit(60000)) { throw 'New helper did not complete replacement/startup.' }
    if ($helper.ExitCode -ne 0) { throw "Helper failed: exit $($helper.ExitCode): $($helperErr.Result)" }
    $ready = Join-Path $stage 'boot-ready'
    if (!(Test-Path -LiteralPath $ready -PathType Leaf)) { throw 'New launcher did not write startup acknowledgement.' }
    $receipt = Get-Content -LiteralPath $ready -Raw | ConvertFrom-Json
    if ($receipt.version -ne $NewVersion -or [int]$receipt.pid -le 0) { throw 'Unexpected version/PID in acknowledgement.' }
    $candidate = [Diagnostics.Process]::GetProcessById([int]$receipt.pid)
    if ($candidate.HasExited -or $candidate.MainModule.FileName -ine $target) {
        $candidate.Dispose(); throw 'Acknowledged PID is not the replaced launcher.'
    }
    $newProcess = $candidate
    if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant() -ne $newHash) { throw 'Replaced EXE differs from verified update.' }
    $backup = Join-Path $folder ('.launcher-prev-' + [IO.Path]::GetFileName($target))
    if ((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash.ToLowerInvariant() -ne $oldHash) { throw 'Previous EXE backup differs.' }
    if ([IO.File]::ReadAllText($sentinel,[Text.Encoding]::UTF8) -ne 'portable existing save') { throw 'Portable save sentinel changed.' }
    $passed = $true
    [pscustomobject]@{
        gate='native-windows-portable-self-update'; result='PASS'; oldVersion=$OldVersion; newVersion=$NewVersion
        oldHash=$oldHash; newHash=$newHash; portablePathVerified=$true; realGitHubCheckStatus=$state.status
        savedDataPreserved=$true; oldExeBackupVerified=$true; actualGameReleaseInstalled=$false
    } | ConvertTo-Json -Compress
} finally {
    Stop-Owned $newProcess; Stop-Owned $helper; Stop-Owned $old
    if ($null -ne $http) { $http.Dispose() }
    $env:LOCALAPPDATA = $originalLocal
    if ($passed -and !$KeepArtifacts) { Remove-Item -LiteralPath $root -Recurse -Force }
    else { Write-Host "QA artifacts: $root" }
}
