<#
.SYNOPSIS
    Spike S2: dumps the menus, runs every catalog command three ways, and
    times the palette window.

.DESCRIPTION
    In an Illustrator this script starts (never one already open):
      1. spike-probes.s2.dumpMenus writes every AIMenuSuite item to the S2 log.
      2. The draft catalog (S2-catalog.mjs) is joined with the command
         manager's ids and labels; dialogs, saves, Help and workspace
         commands are skipped.
      3. Each remaining command runs in a fresh scratch document with a
         selection, three ways: app.executeMenuCommand through COM,
         AIMenuSuite::InvokeMenuAction, and action playback of
         adobe_commandManager. Each run has a 5 s watchdog; a hang ends this
         script's Illustrator and starts a new one. View and Window commands
         run twice, so toggles end as they began.
      4. The palette window opens and closes 50 times, modeless and modal.
    Results: build\spikes\S2-sweep.jsonl and S2-windows.json.

.EXAMPLE
    .\modules\spike-probes\drivers\S2-sweep.ps1
    .\modules\spike-probes\drivers\S2-sweep.ps1 -Resume -SkipWindows
#>
[CmdletBinding()]
param(
    # Keeps build\spikes\S2-sweep.jsonl and skips commands already in it.
    [switch]$Resume,
    [switch]$SkipSweep,
    [switch]$SkipWindows,
    [int]$WatchdogSeconds = 5,
    [int]$MaxHangs = 60,
    [int]$WindowRuns = 50,
    # Only these catalog ids (for a quick check of the driver).
    [string[]]$Only
)

. (Join-Path $PSScriptRoot 'lib.ps1')

$sweepFile = Join-Path $script:Out 'S2-sweep.jsonl'
$planFile = Join-Path $script:Out 'S2-plan.json'
$infoFile = Join-Path $script:Out 'S2-command-info.json'
if (-not $Resume -and (Test-Path $sweepFile)) { Remove-Item $sweepFile }

# Scratch state for each run: one document, two layers, a few objects, two
# of them selected. fp() is a fingerprint read before and after a command.
$prepJsx = @'
function fp() {
    if (!app.documents.length) return { docs: 0 };
    var d = app.activeDocument;
    var sel = d.selection;
    return { docs: app.documents.length, items: d.pageItems.length, selected: sel ? sel.length : 0,
             layers: d.layers.length, swatches: d.swatches.length, zoom: Math.round(d.activeView.zoom * 1000) / 1000,
             artboards: d.artboards.length, symbols: d.symbols.length, mode: String(app.activeDocument.documentColorSpace) };
}
while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES);
var d = app.documents.add(DocumentColorSpace.RGB, 600, 400);
d.layers.add().name = "Layer 2";
var r = d.pathItems.rectangle(300, 50, 120, 80);
var e = d.pathItems.ellipse(300, 220, 100, 100);
var g = d.groupItems.add();
g.pathItems.star(200, 450, 50, 25, 5);
g.pathItems.rectangle(150, 400, 40, 40);
var t = d.textFrames.add();
t.contents = "Sample";
t.top = 100;
t.left = 50;
d.selection = null;
d.selection = [r, e];
ipt.stringify(fp());
'@

$fpJsx = ($prepJsx -split "while \(app.documents")[0]

function Invoke-Prep {
    $r = Invoke-JsxWatched $prepJsx 15 'prep'
    if ($r.state -ne 'ok') { return $null }
    return $r.value | ConvertFrom-Json
}

function Invoke-CommandOnce($command, [string]$way) {
    $id = $command.id | ConvertTo-Json -Compress
    switch ($way) {
        'com' { $run = "app.executeMenuCommand($id); var reply = { ok: true };" }
        default { $run = "var reply = ipt.request('spike-probes.s2.runCommand', { name: $id, way: '$way' });" }
    }
    $times = if ($command.twice) { 2 } else { 1 }
    $body = $fpJsx + "var before = fp(); var replies = []; for (var i = 0; i < $times; i++) { $run replies.push(reply); }" +
        " ipt.stringify({ before: before, after: fp(), replies: replies });"
    return Invoke-JsxWatched $body $WatchdogSeconds "$($command.id)-$way"
}

function Restart-Own {
    Stop-OwnIllustratorHard
    Start-Sleep -Seconds 2
    [void](Start-OwnIllustrator)
}

$summary = [ordered]@{ startedAt = (Get-Date).ToString('o') }
Enter-SpikeRun 'S2'
Write-Host 'S2: starting Illustrator ...'
$summary.startSeconds = Start-OwnIllustrator
try {
    # 1. The menu dump.
    $dump = Invoke-Core 'spike-probes.s2.dumpMenus'
    $summary.menuDump = $dump
    Write-Host "S2: AIMenuSuite lists $($dump.count) items."

    # 2. The catalog of commands to try.
    & node (Join-Path $PSScriptRoot 'S2-catalog.mjs') | Out-Host
    $catalog = Get-Content (Join-Path $script:Out 'menu-commands.json') -Raw | ConvertFrom-Json
    $names = @($catalog.commands | ForEach-Object { $_.id })
    $info = Invoke-Core 'spike-probes.s2.commandInfo' @{ names = $names }
    Write-JsonFile $infoFile $info
    & node (Join-Path $PSScriptRoot 'S2-catalog.mjs') --plan $infoFile --out $planFile | Out-Host
    $plan = Get-Content $planFile -Raw | ConvertFrom-Json
    $summary.catalog = [ordered]@{
        commands = $plan.Count
        withId = @($plan | Where-Object { $_.commandId -ne 0 }).Count
        withLabel = @($plan | Where-Object { $_.label }).Count
        skipped = @($plan | Where-Object { $_.skip }).Count
    }

    # 3. The sweep.
    if (-not $SkipSweep) {
        $done = @{}
        if ($Resume -and (Test-Path $sweepFile)) {
            Get-Content $sweepFile | ForEach-Object { $done[($_ | ConvertFrom-Json).id] = $true }
        }
        $hangs = 0
        $toRun = @($plan | Where-Object { -not $_.skip -and -not $done[$_.id] -and (-not $Only -or $Only -contains $_.id) })
        $n = 0
        foreach ($command in $toRun) {
            $n++
            $row = [ordered]@{ id = $command.id; path = $command.path; label = $command.label; twice = $command.twice; ways = [ordered]@{} }
            foreach ($way in 'com', 'invoke', 'action') {
                $before = Invoke-Prep
                if (-not $before) {
                    $row.ways[$way] = @{ state = 'prepFailed' }
                    $hangs++
                    Restart-Own
                    continue
                }
                $r = Invoke-CommandOnce $command $way
                $entry = [ordered]@{ state = $r.state; ms = [math]::Round($r.ms, 1) }
                if ($r.detail) { $entry.detail = $r.detail }
                if ($r.windows) { $entry.windows = $r.windows }
                if ($r.dialogs) { $entry.dialogs = $r.dialogs }
                if (($r.state -eq 'ok' -or $r.state -eq 'dialog') -and $r.value) {
                    $v = $r.value | ConvertFrom-Json
                    $entry.changed = (($v.before | ConvertTo-Json -Compress) -ne ($v.after | ConvertTo-Json -Compress))
                    $entry.after = $v.after
                    if ($way -ne 'com') {
                        $reply = $v.replies[0]
                        if ($entry.state -eq 'dialog') { }
                        elseif (-not $reply.ok) { $entry.state = 'error'; $entry.detail = "$($reply.error.code): $($reply.error.message)" }
                        elseif ($reply.result.lookupError -ne 0 -or $reply.result.commandId -eq 0) { $entry.state = 'noId'; $entry.detail = "lookup error $($reply.result.lookupError)" }
                        elseif ($reply.result.error -ne 0) { $entry.state = 'error'; $entry.detail = "AIErr $($reply.result.error)" }
                        else { $entry.nativeMs = $reply.result.ms }
                    }
                }
                $row.ways[$way] = $entry
                if ($r.state -eq 'hang' -or $r.state -eq 'crash') {
                    $hangs++
                    Write-Host "S2: $($r.state) on $($command.id) ($way); restarting."
                    Restart-Own
                    # The same command will hang the other ways too: record and move on.
                    foreach ($rest in @('com', 'invoke', 'action')) { if (-not $row.ways.Contains($rest)) { $row.ways[$rest] = @{ state = 'notRun'; detail = "after a $($r.state) on $way" } } }
                    break
                }
            }
            Write-JsonLine $sweepFile $row
            if ($n % 25 -eq 0) { Write-Host "S2: $n of $($toRun.Count) commands, $hangs hangs." }
            if ($hangs -ge $MaxHangs) { Write-Warning "S2: $hangs hangs; stopping the sweep. Run again with -Resume to go on."; break }
        }
        $summary.hangs = $hangs
    }

    # 4. Palette window timing.
    if (-not $SkipWindows) {
        Restart-Own
        if (-not (Wait-Cep 180)) { throw 'CEP did not start.' }
        $windows = [ordered]@{}
        foreach ($window in 'spike-palette-modeless', 'spike-palette-modal') {
            Write-Host "S2: opening $window $WindowRuns times ..."
            [void](Invoke-Core 'spike-probes.s2.windowBench' @{ window = $window; count = $WindowRuns })
            $deadline = (Get-Date).AddSeconds(30 + $WindowRuns * 6)
            $result = $null
            while ((Get-Date) -lt $deadline) {
                Start-Sleep -Seconds 2
                try { $result = Invoke-Core 'spike-probes.s2.windowResults' @{} 20 } catch { continue }
                if ($result.remaining -eq 0 -and @($result.times).Count -ge $WindowRuns) { break }
            }
            $windows[$window] = $result
            Write-Host "S2: $window reported $(@($result.times).Count) of $WindowRuns opens."
        }
        Write-JsonFile (Join-Path $script:Out 'S2-windows.json') $windows
    }
} finally {
    Write-Host 'S2: quitting Illustrator ...'
    Stop-OwnIllustrator
    Exit-SpikeRun 'S2'
    $summary.finishedAt = (Get-Date).ToString('o')
    Write-JsonFile (Join-Path $script:Out 'S2-summary.json') $summary
}
