<#
Runs a hack on the installed ADMG-101 in a hidden, muted window, presses the buttons you list and saves pictures.
It works on a temporary copy, so the player's library, saves and mods are never read or changed.

  powershell -ExecutionPolicy Bypass -File play-hack.ps1 pokeemerald.admgrom -Steps steps.txt -Pictures shots

The steps file has one step on each line. 60 frames are one second.
  wait 300          let the game run for 300 frames
  press A           press a button: A B START SELECT UP DOWN LEFT RIGHT L R
  press DOWN 16     hold it for 16 frames, which walks one tile (the first press may only turn the player)
  press A x 20      press it 20 times, half a second apart
  press R+START     press two at once
  picture sign      save sign.png

These save typing. All but continue need a build with the developer tools on:
  start             a new game with five Pokemon at level 20, all badges and the Pokedex
  continue          go on from the save given with -Save
  warp OldaleTown 2 go to warp 2 of a map, counted from 0 in its map.json
  turn x 3          three turns of a battle: get through the text and use the first move
  save              save the game, if the START menu hasn't been opened yet in this run

-Pictures is a folder for the pictures. It replaces the ones with the same names, so give it a folder of its own.
-Save starts from a save this script wrote. -KeepSave writes the save the game made, so the next run can go on from there.
It replaces the file you name, so don't name a save you play with.
Preparing a new build takes a few minutes. The last two are kept, so playing the same build again starts at once.

Exit code 0: the hack ran and did every step. 1: it didn't; the lines printed say why. 2: the check couldn't be made.
#>
param(
    [Parameter(Position = 0)][string] $Rom,
    [string] $Steps,
    [string] $Pictures = 'pictures',
    [string] $Save,
    [string] $KeepSave
)
$ErrorActionPreference = 'Stop'

function Stop-Check([string] $why) { Write-Host "Couldn't check: $why"; exit 2 }
function Stop-Failed([string] $why) { Write-Host "Result: $why"; exit 1 }
function Write-Json($value, [string] $path) { [IO.File]::WriteAllText($path, ($value | ConvertTo-Json -Depth 5)) }
function Get-FullPath([string] $path) { $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($path) }

# The debug menu's Warp to map warp, which asks for a group, a map and a warp. Each number starts at its last digit.
function Get-WarpSteps([string] $map, [int] $warp) {
    $file = Join-Path (Split-Path -Parent (Get-FullPath $Rom)) 'data\maps\map_groups.json'
    if (-not (Test-Path -LiteralPath $file)) { Stop-Check "the warp step needs data\maps\map_groups.json beside the ROM, and it isn't there." }
    $groups = Get-Content -Raw -Encoding UTF8 -LiteralPath $file | ConvertFrom-Json
    for ($group = 0; $group -lt $groups.group_order.Count; $group++) {
        $place = [array]::IndexOf(@($groups.($groups.group_order[$group])), $map)
        if ($place -ge 0) { break }
    }
    if ($place -lt 0) { Stop-Check "there's no map named $map. Use the name of a folder in data\maps, such as OldaleTown." }
    $count = @((Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path (Split-Path -Parent $file) "$map\map.json") | ConvertFrom-Json).warp_events).Count
    if (-not $count) { Stop-Check "$map has no warps. Warp to a map beside it and walk there with press." }
    if ($warp -ge $count) { Stop-Check "$map has no warp $warp. Its last one is $($count - 1)." }
    'press R+START', 'wait 60', 'press A', 'wait 40', 'press DOWN', 'wait 10', 'press A', 'wait 40'
    foreach ($value in $group, $place, $warp) {
        $digits = "$value".ToCharArray(); [array]::Reverse($digits)
        for ($i = 0; $i -lt $digits.Count; $i++) {
            if ($i) { 'press RIGHT' }
            if ($digits[$i] -ne '0') { "press UP x $($digits[$i])" }
        }
        'press A'; 'wait 20'
    }
    'wait 400'
}

# The longer steps as the short ones they stand for
function Expand-Step([string] $text) {
    switch -Regex ($text) {
        '^start$' { 'wait 1000', 'press START', 'wait 500', 'press SELECT', 'wait 1500', 'press R+START', 'wait 60', 'press A', 'wait 40', 'press DOWN x 6', 'press A', 'wait 400'; break }
        '^continue$' { 'wait 1000', 'press START', 'wait 500', 'press START', 'wait 250', 'press A', 'wait 400'; break }
        '^warp (\w+) (\d+)$' { Get-WarpSteps $Matches[1] ([int] $Matches[2]); break }
        '^turn(?: x (\d+))?$' { $times = if ($Matches[1]) { [int] $Matches[1] } else { 1 }; ('press B x 4', 'press UP', 'press LEFT', 'press A x 2', 'press B x 50') * $times; break }
        '^save$' { 'press START', 'wait 60', 'press UP x 3', 'press A', 'wait 200', 'press A', 'wait 200', 'press A', 'wait 200', 'press A', 'wait 200', 'press A', 'wait 600', 'press B x 4'; break }
        default { $text }
    }
}

# The steps as the game's own script format
function Read-Steps([string] $path) {
    $number = 0
    $button = '(?:A|B|START|SELECT|UP|DOWN|LEFT|RIGHT|L|R)'
    foreach ($line in Get-Content -Encoding UTF8 -LiteralPath $path) {
        $number++
        foreach ($text in Expand-Step ($line -replace '#.*').Trim()) {
            if (-not $text) { continue }
            if ($text -match '^wait (\d+)$') { @{ do = 'wait'; frames = [int] $Matches[1]; line = $number } }
            elseif ($text -match '^picture ([\w-]+)$') { @{ do = 'screenshot'; name = $Matches[1]; line = $number } }
            elseif ($text -match "^press ($button(?:\+$button)*)(?: (\d+))?(?: x (\d+))?`$") {
                $buttons = $Matches[1].ToUpper(); $hold = if ($Matches[2]) { [int] $Matches[2] } else { 4 }
                $times = if ($Matches[3]) { [int] $Matches[3] } else { 1 }
                for ($i = 0; $i -lt $times; $i++) {
                    @{ do = 'press'; buttons = $buttons; frames = $hold; line = $number }
                    @{ do = 'wait'; frames = $(if ($times -gt 1) { 30 } else { 8 }); line = $number }
                }
            }
            else { Stop-Check "line $number of the steps file isn't a step: $text. The top of play-hack.ps1 lists them." }
        }
    }
}

# Runs one of the launcher's own tools. Returns its exit code and leaves what it printed in the log.
function Invoke-Tool([string] $program, [string] $arguments, [string] $log, [int] $seconds) {
    $run = Start-Process -FilePath $program -ArgumentList $arguments -PassThru -WindowStyle Hidden -RedirectStandardOutput $log -RedirectStandardError "$log.errors"
    $null = $run.Handle # keeps the exit code readable once it has ended
    if (-not $run.WaitForExit($seconds * 1000)) { $run.Kill(); $run.WaitForExit(); return 'time' }
    $run.ExitCode
}

try {
    if (-not $Rom -or -not (Test-Path -LiteralPath $Rom -PathType Leaf)) { Stop-Check "there's no file $Rom. Build the hack first." }
    if (-not $Steps -or -not (Test-Path -LiteralPath $Steps -PathType Leaf)) { Stop-Check "there's no steps file $Steps. The top of play-hack.ps1 says how to write one." }
    if ($Save -and -not (Test-Path -LiteralPath $Save -PathType Leaf)) { Stop-Check "there's no save file $Save. Make one with -KeepSave." }
    $list = @(Read-Steps $Steps)
    if (-not $list) { Stop-Check 'the steps file is empty.' }

    $data = if ($env:ADMG101_DATA_ROOT) { $env:ADMG101_DATA_ROOT } else { Join-Path $env:LOCALAPPDATA 'ADMG101' }
    $current = Join-Path $data 'installations\current-host.json'
    if (-not (Test-Path -LiteralPath $current)) { Stop-Check "ADMG-101 isn't installed for this Windows user." }
    $installed = Get-Content -Raw -Encoding UTF8 -LiteralPath $current | ConvertFrom-Json
    $launcher = Split-Path -Parent $installed.Source
    $prepare = Join-Path $launcher 'prepare\ADMG101.Prepare.exe'
    $program = Join-Path $data "installations\execution-bundles\$($installed.BundleId)\ADMG101.NativeHost.exe"
    foreach ($file in $prepare, $program) { if (-not (Test-Path -LiteralPath $file)) { Stop-Check "ADMG-101 was moved or removed ($file is missing). Start its launcher once and try again." } }

    # The symbol table's footer is the last 16 bytes of the file
    $romPath = (Resolve-Path -LiteralPath $Rom).ProviderPath
    $stream = [IO.File]::OpenRead($romPath)
    try { $footer = New-Object byte[] 8; if ($stream.Length -ge 16) { $null = $stream.Seek(-16, 'End'); $null = $stream.Read($footer, 0, 8) } } finally { $stream.Dispose() }
    if ([Text.Encoding]::ASCII.GetString($footer) -ne 'ADMGSYMF') { Stop-Check 'this ROM has no symbol table, which ADMG-101 needs. Build it again with plain make, without ADMG_SYMBOLS=0 or RELEASE=1.' }

    # One at a time: a run deletes older prepared hacks, and preparing two at once needs twice the memory
    $turn = New-Object Threading.Mutex $false, 'play-hack'
    try { $mine = $turn.WaitOne(0) } catch [Threading.AbandonedMutexException] { $mine = $true }
    if (-not $mine) {
        Write-Host 'Waiting for another play-hack to finish. This one starts after it.'
        try { $mine = $turn.WaitOne(1800000) } catch [Threading.AbandonedMutexException] { $mine = $true }
        if (-not $mine) { Stop-Check 'another play-hack has been running for half an hour. Try again when it has finished.' }
    }

    $sha = (Get-FileHash -LiteralPath $romPath -Algorithm SHA1).Hash.ToLower()
    $id = 'rom-' + $sha.Substring(0, 16)
    $root = Join-Path ([IO.Path]::GetTempPath()) 'play-hack'
    $work = Join-Path $root $id
    $ready = Join-Path $work 'ready'
    if (-not (Test-Path -LiteralPath $ready)) {
        # A run that was cut off can leave its preparation going, still writing here and using memory
        Get-CimInstance Win32_Process -Filter "Name = 'ADMG101.Prepare.exe'" | Where-Object { $_.CommandLine -and $_.CommandLine.Contains("$root\") } | ForEach-Object { Start-Process taskkill.exe "/T /F /PID $($_.ProcessId)" -Wait -WindowStyle Hidden; Wait-Process -Id $_.ProcessId -Timeout 20 -ErrorAction SilentlyContinue }
        # Windows can run out of memory to promise while some is still free
        $memory = Get-CimInstance Win32_OperatingSystem
        $free = [math]::Floor([math]::Min($memory.FreePhysicalMemory, $memory.FreeVirtualMemory) / 1MB)
        if ($free -lt 6) { Stop-Check "preparing a hack needs about 6 GB of free memory (RAM), and $free GB is free. Close some programs and try again." }
        if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force }
        if (Test-Path -LiteralPath $root) { Get-ChildItem -LiteralPath $root | Sort-Object LastWriteTime -Descending | Select-Object -Skip 1 | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue }
        New-Item -ItemType Directory -Force -Path $work | Out-Null
        Copy-Item -LiteralPath $romPath -Destination (Join-Path $work 'hack.admgrom')
        $copy = Join-Path $work 'hack.admgrom'
        $recompiler = Join-Path $launcher 'recompiler\GBARecomp.exe'

        Write-Host 'Preparing the hack. This takes a few minutes.'
        Write-Json @{ schemaVersion = 1; romPath = $copy; recompilerPath = $recompiler; workDirectory = "$work\derive"; outputDirectory = "$work\recipe"
            gameId = $id; assemblyName = 'Game.GameFunctions'; displayName = 'Hack' } "$work\derive.json"
        $code = Invoke-Tool $prepare "derive `"$work\derive.json`"" "$work\derive.log" 900
        if ($code -eq 0) {
            $made = (Get-Content -Raw -Encoding UTF8 -LiteralPath "$work\recipe\profile.json" | ConvertFrom-Json).assembly
            Write-Json @{ schemaVersion = 1; gameId = $id; recipeDirectory = "$work\recipe"; romPath = $copy; workDirectory = "$work\build"; outputDirectory = "$work\game"
                assemblyName = $made.name; entryPoint = $made.entryPoint; expectedFunctionCount = $made.functionCount; expectedRamFunctionCount = $made.ramFunctionCount
                recompilerPath = $recompiler; runtimeDirectory = $installed.Source; referenceDirectory = "$launcher\prepare\refs\net10.0" } "$work\prepare.json"
            $code = Invoke-Tool $prepare "prepare `"$work\prepare.json`"" "$work\prepare.log" 1800
        }
        if ($code -ne 0) {
            # The tools write one JSON object on each line, and the last one says what went wrong
            $report = Get-ChildItem -Path "$work\*.log" | Sort-Object LastWriteTime | ForEach-Object { Get-Content -Encoding UTF8 -LiteralPath $_.FullName } | Where-Object { $_ -match '^\{.*"event":"report"' } | Select-Object -Last 1
            if ($report) { $report = $report | ConvertFrom-Json }
            if ($code -ne 'time' -and $report.machineFailure -and $report.error) { Stop-Check $report.error }
            $why = if ($code -eq 'time') { 'It took too long.' } elseif ($report.error) { $report.error } else {
                (Get-ChildItem -Path "$work\*.log", "$work\*.errors" | Sort-Object LastWriteTime | ForEach-Object { Get-Content -Encoding UTF8 -LiteralPath $_.FullName } | Where-Object { $_.Trim() } | Select-Object -Last 3) -join ' ' }
            Stop-Failed "ADMG-101 can't prepare this ROM. $why"
        }
        New-Item -ItemType Directory -Path "$work\profiles" | Out-Null
        Copy-Item -LiteralPath "$work\recipe\profile.json" -Destination "$work\profiles\$id.json"
        Set-Content -LiteralPath $ready -Value $sha
    }

    (Get-Item -LiteralPath $work).LastWriteTime = Get-Date
    $player = Join-Path $work 'player'
    if (Test-Path -LiteralPath $player) { Remove-Item -LiteralPath $player -Recurse -Force }
    New-Item -ItemType Directory -Path "$player\saves" | Out-Null
    # The game looks for its save under the hack's own ID, if it has one
    $owner = (Get-Content -Raw -Encoding UTF8 -LiteralPath "$work\recipe\profile.json" | ConvertFrom-Json).modGameId
    if (-not $owner) { $owner = $id }
    if ($Save) { Copy-Item -LiteralPath $Save -Destination "$player\saves\$owner.admgsave" }
    $frames = ($list | ForEach-Object { if ($_.frames) { $_.frames } else { 1 } } | Measure-Object -Sum).Sum
    Write-Json @{ name = 'hack'; timeoutFrames = $frames + 3600; steps = $list } "$work\steps.json"

    $arguments = "--game $id --profile-dir `"$work\profiles`" --rom `"$work\hack.admgrom`" --game-assembly `"$work\game\Game.GameFunctions.dll`" --user-data `"$player`" --scenario `"$work\steps.json`" --mute"
    # Pictures left from an earlier run would look like this run's
    $folder = Get-FullPath $Pictures
    New-Item -ItemType Directory -Force -Path $folder | Out-Null
    foreach ($step in $list) { if ($step.name) { Remove-Item -LiteralPath (Join-Path $folder "$($step.name).png") -Force -ErrorAction SilentlyContinue } }
    $code = Invoke-Tool $program $arguments "$work\play.log" ([int] (300 + $frames / 30))

    Get-ChildItem -Path "$player\scenarios\*\*.png" -ErrorAction SilentlyContinue | Copy-Item -Destination $folder -Force
    if ($code -eq 'time') { Stop-Failed 'the game took too long and was stopped. Try fewer steps.' }
    $log = @(Get-Content -Encoding UTF8 -LiteralPath "$work\play.log") + @(Get-Content -Encoding UTF8 -LiteralPath "$work\play.log.errors")
    if ($code -ne 0) {
        # An error can run over several lines; the ones after the first have no time in front
        $why = @(); $inside = $false
        foreach ($line in $log) {
            if ($line -match '^\d\d:\d\d:\d\d\.\d+ ') { $inside = $line -match '\[error\]|Exception|FAILED|Failed' }
            if ($line -match '^(WARNING: |   at )') { $inside = $false }
            if ($inside -and $line.Trim()) { $why += $line -replace '^\d\d:\d\d:\d\d\.\d+ (\[\w+\] )?' }
        }
        $why = @($why | Select-Object -First 8) -join ' '
        if ($why -match 'Step (\d+)') { Stop-Failed "the game ran, but stopped at line $($list[[int] $Matches[1] - 1].line) of the steps file. $why" }
        Stop-Failed "the game stopped with an error. $why"
    }
    if ($KeepSave) {
        $written = Get-ChildItem -Path "$player\saves\*.admgsave" -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($written) { Copy-Item -LiteralPath $written.FullName -Destination (Get-FullPath $KeepSave) -Force } else { Write-Host "Note: the game didn't save, so there's no save to keep." }
    }
    Write-Host "Result: the hack ran and every step was done. Pictures: $folder"
    exit 0
}
catch { Stop-Check $_.Exception.Message }
finally { if ($mine) { $turn.ReleaseMutex() } }
