<#
.SYNOPSIS
    Spike S5: writes copies of open documents and checks nothing else moved.

.DESCRIPTION
    In an Illustrator this script starts (never one already open), builds
    fixture documents under build\spikes\fixtures (small, small without PDF
    compatibility, about 50 MB with an embedded noise image, and one with
    linked images). For each fixture and each way of writing (WriteDocument;
    WriteDocumentWithOptions with the save-a-copy flag, and with the batch
    export flag too) it opens the fixture, changes it, writes a copy through
    spike-probes.s5.writeCopy, and checks the document's path, name, saved
    state, links, and undo and redo;
    then opens the copy and compares layer and object counts. It also writes
    while another document is active, and after quitting looks for the
    copies in Illustrator's Recent Files list (kept in its preferences file).
    Results: build\spikes\S5-write.json. With -RecentOnly, only the Recent
    Files check, for every way of writing (the batch way adds the batch
    export flag): build\spikes\S5-recent.json.

.EXAMPLE
    .\modules\spike-probes\drivers\S5-write.ps1
.EXAMPLE
    .\modules\spike-probes\drivers\S5-write.ps1 -RecentOnly
#>
[CmdletBinding()]
param(
    [switch]$SkipBig,
    [switch]$RecentOnly
)

. (Join-Path $PSScriptRoot 'lib.ps1')

$fixtures = Join-Path $script:Out 'fixtures'
$copies = Join-Path $script:Out 'copies'
foreach ($dir in $fixtures, $copies) { if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null } }
if (-not $RecentOnly) { & node (Join-Path $PSScriptRoot 'S5-images.mjs') --out $fixtures | Out-Host }

function Js([string]$text) { return ($text | ConvertTo-Json -Compress) }

$helpers = @'
function links(d) {
    var out = [];
    for (var i = 0; i < d.placedItems.length; i++) {
        try { out.push(d.placedItems[i].file.fsName); } catch (e) { out.push("(missing)"); }
    }
    return out;
}
function state(d) {
    return { fullName: d.fullName.fsName, name: d.name, saved: d.saved, items: d.pageItems.length,
             layers: d.layers.length, links: links(d), docs: app.documents.length,
             active: app.activeDocument.name };
}
function closeAll() { while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); }
'@

function New-Fixtures {
    $small = Join-Path $fixtures 'small.ai'
    $noPdf = Join-Path $fixtures 'small-nopdf.ai'
    $big = Join-Path $fixtures 'big.ai'
    $linked = Join-Path $fixtures 'linked.ai'
    $make = $helpers + @"
function small(path, pdf) {
    var d = app.documents.add(DocumentColorSpace.RGB, 800, 600);
    for (var l = 0; l < 3; l++) {
        var layer = l ? d.layers.add() : d.layers[0];
        layer.name = "Layer " + (l + 1);
        for (var i = 0; i < 10; i++) layer.pathItems.rectangle(560 - i * 50, 40 + l * 250, 30, 30);
    }
    var t = d.textFrames.add();
    t.contents = "Sample text";
    var o = new IllustratorSaveOptions();
    o.pdfCompatible = pdf;
    d.saveAs(new File(path), o);
    d.close(SaveOptions.DONOTSAVECHANGES);
}
closeAll();
small($(Js $small), true);
small($(Js $noPdf), false);
var d = app.documents.add(DocumentColorSpace.RGB, 800, 600);
var names = ["link-a.png", "link-b.png", "link-c.png"];
for (var i = 0; i < 3; i++) {
    var p = d.placedItems.add();
    p.file = new File($(Js $fixtures) + "/" + names[i]);
    p.left = 20 + i * 260;
    p.top = 500;
}
d.saveAs(new File($(Js $linked)));
d.close(SaveOptions.DONOTSAVECHANGES);
"ok";
"@
    [void](Invoke-Jsx $make 600)
    if (-not $SkipBig -and -not (Test-Path $big)) {
        $makeBig = $helpers + @"
closeAll();
var d = app.documents.add(DocumentColorSpace.RGB, 1200, 1200);
var p = d.placedItems.add();
p.file = new File($(Js (Join-Path $fixtures 'noise-4096.png')));
p.embed();
d.saveAs(new File($(Js $big)));
d.close(SaveOptions.DONOTSAVECHANGES);
"ok";
"@
        Write-Host 'S5: building the 50 MB fixture ...'
        [void](Invoke-Jsx $makeBig 900)
    }
}

function Test-Copy([string]$fixture, [string]$how) {
    $name = [IO.Path]::GetFileNameWithoutExtension($fixture)
    $copy = Join-Path $copies "$name-$how.ai"
    if (Test-Path $copy) { Remove-Item -LiteralPath $copy }
    $open = $helpers + @"
closeAll();
var d = app.open(new File($(Js $fixture)));
var original = d.pageItems.length;
d.pathItems.rectangle(100, 100, 50, 50);
ipt.stringify({ original: original, before: state(d) });
"@
    $opened = (Invoke-Jsx $open 600) | ConvertFrom-Json
    $write = Invoke-Core 'spike-probes.s5.writeCopy' @{ path = $copy; how = $how } 600
    $check = $helpers + @"
var d = app.activeDocument;
var after = state(d);
app.undo();
var undone = d.pageItems.length;
var savedAfterUndo = d.saved;
app.redo();
var redone = d.pageItems.length;
ipt.stringify({ after: after, undone: undone, redone: redone, savedAfterUndo: savedAfterUndo });
"@
    $checked = (Invoke-Jsx $check 120) | ConvertFrom-Json
    $copyState = $null
    if (Test-Path $copy) {
        $readCopy = $helpers + @"
var c = app.open(new File($(Js $copy)));
var s = state(c);
c.close(SaveOptions.DONOTSAVECHANGES);
ipt.stringify(s);
"@
        $copyState = (Invoke-Jsx $readCopy 600) | ConvertFrom-Json
    }
    [void](Invoke-Jsx ($helpers + 'closeAll(); "ok";') 120)
    $b = $opened.before
    $a = $checked.after
    return [ordered]@{
        fixture = $name; how = $how; write = $write
        fixtureBytes = (Get-Item $fixture).Length
        copyBytes = $(if (Test-Path $copy) { (Get-Item $copy).Length } else { $null })
        # A file saved without PDF compatibility carries this notice instead.
        fixturePdfContent = -not (Select-String -LiteralPath $fixture -SimpleMatch 'without PDF C' -Quiet)
        copyPdfContent = $(if (Test-Path $copy) { -not (Select-String -LiteralPath $copy -SimpleMatch 'without PDF C' -Quiet) } else { $null })
        checks = [ordered]@{
            pathUnchanged = ($a.fullName -eq $b.fullName)
            nameUnchanged = ($a.name -eq $b.name)
            stillUnsaved = ($a.saved -eq $b.saved -and -not $a.saved)
            linksUnchanged = ((@($a.links) -join '|') -eq (@($b.links) -join '|'))
            undoStillUndoesTheChange = ($checked.undone -eq $opened.original)
            redoStillRedoes = ($checked.redone -eq $b.items)
            copyHasTheChange = ($copyState -and $copyState.items -eq $b.items -and $copyState.layers -eq $b.layers)
            fastEnough = ($write.ms -lt 5000)
        }
        before = $b; after = $a; copy = $copyState
        undone = $checked.undone; redone = $checked.redone
    }
}

$report = [ordered]@{ startedAt = (Get-Date).ToString('o'); runs = @() }
Enter-SpikeRun 'S5'
Write-Host 'S5: starting Illustrator ...'
$report.startSeconds = Start-OwnIllustrator
try {
    if ($RecentOnly) {
        if (-not (Test-Path (Join-Path $fixtures 'small.ai'))) { throw 'Run S5-write.ps1 once without -RecentOnly to make the fixtures.' }
    } else {
        New-Fixtures
        $list = @('small.ai', 'small-nopdf.ai', 'linked.ai')
        if (-not $SkipBig) { $list += 'big.ai' }
        foreach ($fixture in $list) {
            foreach ($how in 'write', 'saveCopy', 'batch') {
                Write-Host "S5: $fixture, $how ..."
                try { $report.runs += Test-Copy (Join-Path $fixtures $fixture) $how }
                catch { $report.runs += [ordered]@{ fixture = $fixture; how = $how; error = $_.Exception.Message } }
            }
        }

        # Which document is written when two are open: the call has no
        # document parameter, so the active one is expected.
        $two = $helpers + @"
closeAll();
var a = app.open(new File($(Js (Join-Path $fixtures 'small.ai'))));
var b = app.open(new File($(Js (Join-Path $fixtures 'linked.ai'))));
a.activate();
ipt.stringify({ active: app.activeDocument.name, smallItems: a.pageItems.length, linkedItems: b.pageItems.length });
"@
        $twoState = (Invoke-Jsx $two 300) | ConvertFrom-Json
        $twoCopy = Join-Path $copies 'two-open.ai'
        if (Test-Path $twoCopy) { Remove-Item -LiteralPath $twoCopy }
        $twoWrite = Invoke-Core 'spike-probes.s5.writeCopy' @{ path = $twoCopy; how = 'write' } 300
        $twoRead = $helpers + @"
var c = app.open(new File($(Js $twoCopy)));
var s = state(c);
c.close(SaveOptions.DONOTSAVECHANGES);
closeAll();
ipt.stringify(s);
"@
        $report.twoOpen = [ordered]@{ before = $twoState; write = $twoWrite; copy = ((Invoke-Jsx $twoRead 300) | ConvertFrom-Json) }
    }

    # For Recent Files: copies that are written and never opened.
    [void](Invoke-Jsx ($helpers + "closeAll(); var d = app.open(new File($(Js (Join-Path $fixtures 'small.ai')))); d.pathItems.rectangle(10, 10, 5, 5); 'ok';") 300)
    foreach ($how in 'write', 'saveCopy', 'batch') {
        $probe = Join-Path $copies "recent-probe-$how.ai"
        if (Test-Path $probe) { Remove-Item -LiteralPath $probe }
        [void](Invoke-Core 'spike-probes.s5.writeCopy' @{ path = $probe; how = $how } 300)
    }
    [void](Invoke-Jsx ($helpers + 'closeAll(); "ok";') 120)
} finally {
    Write-Host 'S5: quitting Illustrator ...'
    Stop-OwnIllustrator
    # Recent Files, from the preferences file Illustrator wrote on quit,
    # before the settings folder is put back.
    $prefs = Join-Path $script:HostSettings 'en_US\x64\Adobe Illustrator Prefs'
    if (Test-Path $prefs) {
        # The file stores each Recent Files entry's name as hex digits.
        $raw = [IO.File]::ReadAllText($prefs, [Text.Encoding]::GetEncoding(28591))
        $text = New-Object Text.StringBuilder
        foreach ($m in [regex]::Matches($raw, '/name\s*\[\s*\d+\s+([0-9a-fA-F\s]+)\]')) {
            $hex = $m.Groups[1].Value -replace '\s', ''
            if ($hex.Length -lt 2) { continue }
            $bytes = for ($k = 0; $k -lt $hex.Length; $k += 2) { [Convert]::ToByte($hex.Substring($k, 2), 16) }
            [void]$text.AppendLine([Text.Encoding]::UTF8.GetString([byte[]]$bytes))
        }
        $text = $text.ToString()
        # Fixtures were opened, so they should be listed: that shows the check
        # works. The recent-probe copies were only written.
        $report.recentFiles = [ordered]@{
            fixturesListed = @(Get-ChildItem $fixtures -Filter *.ai | Where-Object { $text.Contains($_.Name) } | ForEach-Object Name)
            writtenOnlyListed = @(Get-ChildItem $copies -Filter 'recent-probe-*.ai' | Where-Object { $text.Contains($_.Name) } | ForEach-Object Name)
        }
    }
    Exit-SpikeRun 'S5'
    $report.finishedAt = (Get-Date).ToString('o')
    Write-JsonFile (Join-Path $script:Out $(if ($RecentOnly) { 'S5-recent.json' } else { 'S5-write.json' })) $report
}
