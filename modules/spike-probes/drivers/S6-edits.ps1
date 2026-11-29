<#
.SYNOPSIS
    Spike S6: edits from notifiers, undo kinds, and a stress run.

.DESCRIPTION
    In an Illustrator this script starts (never one already open):
      1. Save kinds: with the probe adding a marker layer in the write
         notifiers (insertInPre: added before the write, removed after), runs
         Save, Save As, Export As PNG, Export for Screens and the probe's own
         copy write; records whether the notifiers fired, the saved state, and
         whether the marker landed in the file (reopened with the probe off).
         Then stripInPre: a marker in the document, stripped for the write and
         put back after; is the file free of it, and is the document saved?
      2. Undo kinds: a scripted step, then a probe edit in each undo kind
         (standard, silent, append), run now and deferred to idle; then undo
         and redo, reading the layers after each.
      3. The notifier sequence around undo and redo, logged by the probe.
      4. Stress: 200 layer reorders, undos and redos while the probe keeps a
         marker layer last (as Bottom Cue will) in each undo kind, with the
         swatch logger on; checks for crashes, loops and runaway history.
         -KeepHow move reorders the marker's layer group instead of deleting
         and re-inserting the marker.
    The save kinds are listed in -InsertKinds and -StripKinds; menuSave runs
    the native Save command as a menu click would, where save is a script's
    save(). Results: build\spikes\<ReportName>.json (S6-edits by default); the
    probe's own lines go to <logs>\spikes\S6-<day>.jsonl.

.EXAMPLE
    .\modules\spike-probes\drivers\S6-edits.ps1
    .\modules\spike-probes\drivers\S6-edits.ps1 -StressOps 30
    .\modules\spike-probes\drivers\S6-edits.ps1 -InsertKinds menuSave -StripKinds menuSave, save -SkipUndo -KeepHow move -ReportName S6-followups
#>
[CmdletBinding()]
param(
    [int]$StressOps = 200,
    # Keep-last undo kinds for the stress run; "none" runs it with the probe
    # off, as a control.
    [string[]]$StressModes = @('none', 'standard', 'silent', 'append'),
    [ValidateSet('reinsert', 'move')]
    [string]$KeepHow = 'reinsert',
    [string[]]$InsertKinds = @('save', 'saveAs', 'exportPng', 'exportForScreens', 'writeCopy'),
    [string[]]$StripKinds = @('save', 'saveAs', 'writeCopy'),
    [string]$ReportName = 'S6-edits',
    [switch]$SkipSaves,
    [switch]$SkipUndo,
    [switch]$SkipStress,
    # Only the notifier sequence around Undo and Redo run as menu commands
    # (app.undo() runs no command, so no command notifier fires for it).
    [switch]$MenuUndoOnly
)

. (Join-Path $PSScriptRoot 'lib.ps1')

$work = Join-Path $script:Out 's6'
if (-not (Test-Path $work)) { New-Item -ItemType Directory -Path $work | Out-Null }
function Js([string]$text) { return ($text | ConvertTo-Json -Compress) }
function Mark([string]$text) { [void](Invoke-Core 'spike-probes.mark' @{ spike = 'S6'; text = $text }) }

$helpers = @'
var MARKER = "IPT S6 marker";
function titles(d) { var t = []; for (var i = 0; i < d.layers.length; i++) t.push(d.layers[i].name); return t; }
function hasMarker(d) { for (var i = 0; i < d.layers.length; i++) if (d.layers[i].name === MARKER) return true; return false; }
function closeAll() { while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); }
function tryUndo() { try { app.undo(); return true; } catch (e) { return false; } }
function tryRedo() { try { app.redo(); return true; } catch (e) { return false; } }
'@

function Read-FileMarker([string]$path) {
    $read = $helpers + @"
closeAll();
var d = app.open(new File($(Js $path)));
var r = { marker: hasMarker(d), layers: titles(d) };
d.close(SaveOptions.DONOTSAVECHANGES);
ipt.stringify(r);
"@
    return (Invoke-Jsx $read 300) | ConvertFrom-Json
}

# One save kind with the probe in a marker mode. Returns what happened.
function Test-SaveKind([string]$kind, [string]$mode) {
    $base = Join-Path $work "$kind-$mode.ai"
    $other = Join-Path $work "$kind-$mode-as.ai"
    $png = Join-Path $work "$kind-$mode.png"
    $screens = Join-Path $work "$kind-$mode-screens"
    foreach ($f in $base, $other, $png) { if (Test-Path $f) { Remove-Item -LiteralPath $f } }
    if (-not (Test-Path $screens)) { New-Item -ItemType Directory -Path $screens | Out-Null }
    Mark "save kind $kind, mode $mode"
    [void](Invoke-Core 'spike-probes.s6.setMarkerMode' @{ mode = 'off' })
    $setup = $helpers + @"
closeAll();
var d = app.documents.add(DocumentColorSpace.RGB, 400, 300);
d.pathItems.rectangle(200, 50, 100, 80);
d.saveAs(new File($(Js $base)));
d.pathItems.ellipse(250, 200, 60, 60);
ipt.stringify({ saved: d.saved, layers: titles(d) });
"@
    $before = (Invoke-Jsx $setup 300) | ConvertFrom-Json
    if ($mode -eq 'stripInPre') { [void](Invoke-Core 'spike-probes.s6.marker' @{ action = 'insert' }) }
    [void](Invoke-Core 'spike-probes.s6.setMarkerMode' @{ mode = $mode })
    $written = $base
    switch ($kind) {
        'save' { $run = 'd.save();' }
        'saveAs' { $run = "d.saveAs(new File($(Js $other)));"; $written = $other }
        'exportPng' { $run = "d.exportFile(new File($(Js $png)), ExportType.PNG24);"; $written = $null }
        'exportForScreens' { $run = "d.exportForScreens(new Folder($(Js $screens)), ExportForScreensType.SE_PNG24);"; $written = $null }
        'writeCopy' { $run = ''; $written = Join-Path $work "$kind-$mode-copy.ai" }
        'menuSave' { $run = '' }
    }
    $failure = $null
    if ($kind -eq 'menuSave') {
        try { [void](Invoke-Core 'spike-probes.s2.runCommand' @{ name = 'save'; way = 'invoke' } 300) } catch { $failure = $_.Exception.Message }
        Start-Sleep -Seconds 2 # a save in the background ends after the command returns
    } elseif ($kind -eq 'writeCopy') {
        if (Test-Path $written) { Remove-Item -LiteralPath $written }
        try { [void](Invoke-Core 'spike-probes.s5.writeCopy' @{ path = $written; how = 'write' } 300) } catch { $failure = $_.Exception.Message }
    } else {
        try { [void](Invoke-Jsx ($helpers + "var d = app.activeDocument; $run 'ok';") 300) } catch { $failure = $_.Exception.Message }
    }
    $after = (Invoke-Jsx ($helpers + 'var d = app.activeDocument; ipt.stringify({ saved: d.saved, marker: hasMarker(d), layers: titles(d), name: d.name });') 120) | ConvertFrom-Json
    [void](Invoke-Core 'spike-probes.s6.setMarkerMode' @{ mode = 'off' })
    $inFile = $null
    if ($written -and (Test-Path $written)) { $inFile = Read-FileMarker $written }
    [void](Invoke-Jsx ($helpers + 'closeAll(); "ok";') 120)
    return [ordered]@{ kind = $kind; mode = $mode; before = $before; after = $after; failure = $failure; file = $inFile
        exported = $(if ($kind -eq 'exportPng') { Test-Path $png } elseif ($kind -eq 'exportForScreens') { @(Get-ChildItem $screens -Recurse -File).Count } else { $null }) }
}

function Test-UndoKind([string]$mode, [bool]$deferred) {
    Mark "undo kind $mode, deferred $deferred"
    [void](Invoke-Jsx ($helpers + 'closeAll(); var d = app.documents.add(DocumentColorSpace.RGB, 400, 300); d.layers[0].name = "base"; "ok";') 120)
    [void](Invoke-Jsx ($helpers + 'var l = app.activeDocument.layers.add(); l.name = "user step"; "ok";') 120)
    [void](Invoke-Core 'spike-probes.s6.edit' @{ mode = $mode; deferred = $deferred; title = "probe $mode" })
    Start-Sleep -Milliseconds 1500
    $read = $helpers + @'
var d = app.activeDocument;
var seen = { start: titles(d) };
seen.undo1 = tryUndo() ? titles(d) : "nothing to undo";
seen.undo2 = tryUndo() ? titles(d) : "nothing to undo";
seen.redo1 = tryRedo() ? titles(d) : "nothing to redo";
seen.redo2 = tryRedo() ? titles(d) : "nothing to redo";
ipt.stringify(seen);
'@
    $seen = (Invoke-Jsx $read 120) | ConvertFrom-Json
    return [ordered]@{ mode = $mode; deferred = $deferred; seen = $seen }
}

function Invoke-Stress([string]$mode) {
    Mark "stress, keep-last in $mode"
    [void](Invoke-Jsx ($helpers + 'closeAll(); var d = app.documents.add(DocumentColorSpace.RGB, 400, 300); d.layers[0].name = "L1"; for (var i = 2; i <= 6; i++) d.layers.add().name = "L" + i; "ok";') 120)
    if ($mode -ne 'none') {
        [void](Invoke-Core 'spike-probes.s6.marker' @{ action = 'insert' })
        [void](Invoke-Core 'spike-probes.s6.setKeepLast' @{ on = $true; mode = $mode; how = $KeepHow })
        [void](Invoke-Core 'spike-probes.s4.setLogging' @{ on = $true })
    }
    $stage = 'operations'
    $lastOp = 0
    $samples = @()
    $failures = 0
    $watch = [Diagnostics.Stopwatch]::StartNew()
    for ($i = 1; $i -le $StressOps; $i++) {
        switch ($i % 3) {
            1 { $op = 'var d = app.activeDocument; d.layers[Math.floor(Math.random() * d.layers.length)].zOrder(ZOrderMethod.SENDTOBACK); "ok";' }
            2 { $op = 'tryUndo() ? "ok" : "none";' }
            0 { $op = 'tryRedo() ? "ok" : "none";' }
        }
        $r = Invoke-JsxWatched ($helpers + $op) 10 "stress-$mode-$i"
        if ($r.state -ne 'ok') { $failures++ }
        $lastOp = $i
        if ($r.state -eq 'crash') { break }
        Start-Sleep -Milliseconds 40
        if ($i % 20 -eq 0) {
            Start-Sleep -Milliseconds 400
            try { $samples += [ordered]@{ op = $i; stats = (Invoke-Core 'spike-probes.s6.stats' @{} 30) } }
            catch { $samples += [ordered]@{ op = $i; failed = $_.Exception.Message }; break }
        }
    }
    $alive = Test-OwnIllustratorAlive
    $settle = @()
    if ($alive) {
        foreach ($wait in 2, 2) {
            Start-Sleep -Seconds $wait
            $settle += Invoke-Core 'spike-probes.s6.stats'
        }
    }
    $depth = $null
    if ($alive) { $stage = 'undo depth' }
    if ($alive) {
        # How far back undo goes now: a runaway history would be far longer
        # than the steps the script made.
        $count = $helpers + 'var n = 0; var d = app.activeDocument; for (var k = 0; k < 800; k++) { if (!tryUndo()) break; n++; } ipt.stringify({ undos: n, layers: titles(d) });'
        $depth = (Invoke-Jsx $count 600) | ConvertFrom-Json
    }
    if ($alive) {
        [void](Invoke-Core 'spike-probes.s6.setKeepLast' @{ on = $false })
        [void](Invoke-Core 'spike-probes.s4.setLogging' @{ on = $false })
    }
    return [ordered]@{ mode = $mode; how = $KeepHow; ops = $StressOps; seconds = $watch.Elapsed.TotalSeconds; failures = $failures
        alive = $alive; lastOp = $lastOp; stage = $stage; aliveAtEnd = (Test-OwnIllustratorAlive)
        samples = $samples; settle = $settle; undoDepth = $depth }
}

$report = [ordered]@{ startedAt = (Get-Date).ToString('o') }
$reportFile = Join-Path $script:Out "$ReportName.json"
# Written after each part, so a crash keeps what was measured before it.
function Save-Report { Write-JsonFile $reportFile $report }
Enter-SpikeRun 'S6'
Write-Host 'S6: starting Illustrator ...'
$report.startSeconds = Start-OwnIllustrator
try {
    if ($MenuUndoOnly) {
        $SkipSaves = $true; $SkipUndo = $true; $SkipStress = $true
        [void](Invoke-Core 'spike-probes.s6.setLogNotices' @{ on = $true })
        Mark 'menu sequence: a scripted step'
        [void](Invoke-Jsx ($helpers + 'closeAll(); app.documents.add(DocumentColorSpace.RGB, 400, 300); app.activeDocument.layers.add().name = "user step"; "ok";') 120)
        Start-Sleep -Milliseconds 600
        foreach ($step in 'undo', 'redo') {
            Mark "menu sequence: $step"
            $report.$step = Invoke-Core 'spike-probes.s2.runCommand' @{ name = $step; way = 'invoke' } 120
            Start-Sleep -Milliseconds 600
            $report."$step-layers" = (Invoke-Jsx ($helpers + 'ipt.stringify(titles(app.activeDocument));') 60) | ConvertFrom-Json
        }
        Mark 'menu sequence: end'
        [void](Invoke-Core 'spike-probes.s6.setLogNotices' @{ on = $false })
        $report.sequence = 'logged in the S6 probe log, between the "menu sequence:" marks'
        Save-Report
    }
    if (-not $SkipSaves) {
        $report.saves = @()
        foreach ($kind in $InsertKinds) {
            Write-Host "S6: $kind, insertInPre ..."
            try { $report.saves += Test-SaveKind $kind 'insertInPre' } catch { $report.saves += [ordered]@{ kind = $kind; mode = 'insertInPre'; failed = $_.Exception.Message } }
        }
        foreach ($kind in $StripKinds) {
            Write-Host "S6: $kind, stripInPre ..."
            try { $report.saves += Test-SaveKind $kind 'stripInPre' } catch { $report.saves += [ordered]@{ kind = $kind; mode = 'stripInPre'; failed = $_.Exception.Message } }
        }
        Save-Report
    }
    if (-not $SkipUndo) {
        $report.undo = @()
        foreach ($mode in 'standard', 'silent', 'append') {
            foreach ($deferred in $false, $true) {
                Write-Host "S6: undo kind $mode, deferred $deferred ..."
                try { $report.undo += Test-UndoKind $mode $deferred }
                catch { $report.undo += [ordered]@{ mode = $mode; deferred = $deferred; failed = $_.Exception.Message } }
            }
        }
        Save-Report
        Write-Host 'S6: the notifier sequence around undo and redo ...'
        [void](Invoke-Core 'spike-probes.s6.setLogNotices' @{ on = $true })
        Mark 'sequence: a scripted step'
        [void](Invoke-Jsx ($helpers + 'closeAll(); app.documents.add(DocumentColorSpace.RGB, 400, 300); "ok";') 120)
        [void](Invoke-Jsx ($helpers + 'app.activeDocument.layers.add().name = "user step"; "ok";') 120)
        Start-Sleep -Milliseconds 600
        Mark 'sequence: undo'
        [void](Invoke-Jsx ($helpers + 'tryUndo(); "ok";') 120)
        Start-Sleep -Milliseconds 600
        Mark 'sequence: redo'
        [void](Invoke-Jsx ($helpers + 'tryRedo(); "ok";') 120)
        Start-Sleep -Milliseconds 600
        Mark 'sequence: a deferred probe edit'
        [void](Invoke-Core 'spike-probes.s6.edit' @{ mode = 'standard'; deferred = $true; title = 'probe edit' })
        Start-Sleep -Milliseconds 1200
        Mark 'sequence: undo'
        [void](Invoke-Jsx ($helpers + 'tryUndo(); "ok";') 120)
        Start-Sleep -Milliseconds 600
        Mark 'sequence: redo'
        [void](Invoke-Jsx ($helpers + 'tryRedo(); "ok";') 120)
        Start-Sleep -Milliseconds 600
        Mark 'sequence: end'
        [void](Invoke-Core 'spike-probes.s6.setLogNotices' @{ on = $false })
        $report.sequence = 'logged in the S6 probe log, between the "sequence:" marks'
        Save-Report
    }
    if (-not $SkipStress) {
        $report.stress = @()
        foreach ($mode in $StressModes) {
            Write-Host "S6: stress, $StressOps operations, keep-last in $mode ..."
            $started = Get-Date
            try {
                $report.stress += Invoke-Stress $mode
            } catch {
                $report.stress += [ordered]@{ mode = $mode; ops = $StressOps; failed = $_.Exception.Message
                    crashed = -not (Test-OwnIllustratorAlive); seconds = ((Get-Date) - $started).TotalSeconds }
            }
            Save-Report
            # After any failure the copy may still be going down: a fresh one
            # for the next mode.
            Start-Sleep -Seconds 3
            $last = $report.stress[-1]
            if ($last.failed -or -not $last.aliveAtEnd -or -not (Test-OwnIllustratorAlive)) {
                Write-Warning 'S6: Illustrator ended or failed during the stress run; starting it again.'
                Stop-OwnIllustratorHard
                [void](Start-OwnIllustrator)
            }
        }
    }
    [void](Invoke-Jsx ($helpers + 'closeAll(); "ok";') 120)
} finally {
    Write-Host 'S6: quitting Illustrator ...'
    Save-Report
    Stop-OwnIllustrator
    Exit-SpikeRun 'S6'
    $report.finishedAt = (Get-Date).ToString('o')
    Save-Report
}
