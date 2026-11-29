<#
.SYNOPSIS
    Spike S4: is removing a swatch that is in use safe for the art?

.DESCRIPTION
    In an Illustrator this script starts (never one already open), for each
    candidate swatch of a document, on a fresh copy each time: exports a PNG,
    removes the swatch through spike-probes.s4.removeSwatch (keeping, then
    also deleting, a global or spot color's definition), exports again and
    compares the pictures pixel by pixel; then saves, reopens and compares
    once more. Candidates are the swatches a new document does not have.

    Without -Document it builds its own: art painted with a global process
    color, a spot color, a gradient and a pattern, each also a swatch. With
    -Document (the sitting's saved document) it checks the swatches the
    sitting added. The document given is copied first and never changed.
    Results: build\spikes\S4-removal.json.

.EXAMPLE
    .\modules\spike-probes\drivers\S4-removal.ps1
    .\modules\spike-probes\drivers\S4-removal.ps1 -Document "$env:USERPROFILE\Documents\Illustrator PowerToys\Spikes\S4-sitting.ai"
#>
[CmdletBinding()]
param(
    [string]$Document
)

. (Join-Path $PSScriptRoot 'lib.ps1')
Add-Type -AssemblyName System.Drawing

$work = Join-Path $script:Out 's4'
if (-not (Test-Path $work)) { New-Item -ItemType Directory -Path $work | Out-Null }
function Js([string]$text) { return ($text | ConvertTo-Json -Compress) }

$helpers = @'
function closeAll() { while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); }
function png(d, path) {
    var o = new ExportOptionsPNG24();
    o.antiAliasing = false;
    o.artBoardClipping = true;
    o.transparency = false;
    d.exportFile(new File(path), ExportType.PNG24, o);
}
function swatchNames(d) { var n = []; for (var i = 0; i < d.swatches.length; i++) n.push(d.swatches[i].name); return n; }
'@

# Differing pixels between two PNGs of the same size, and the largest
# difference in any channel.
function Compare-Png([string]$a, [string]$b) {
    if (-not (Test-Path $a) -or -not (Test-Path $b)) { return @{ comparable = $false } }
    $x = [Drawing.Bitmap]::FromFile($a)
    $y = [Drawing.Bitmap]::FromFile($b)
    try {
        if ($x.Width -ne $y.Width -or $x.Height -ne $y.Height) { return @{ comparable = $false; sizes = "$($x.Width)x$($x.Height) vs $($y.Width)x$($y.Height)" } }
        $rect = New-Object Drawing.Rectangle 0, 0, $x.Width, $x.Height
        $dx = $x.LockBits($rect, 'ReadOnly', [Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $dy = $y.LockBits($rect, 'ReadOnly', [Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $n = $dx.Stride * $x.Height
        $bx = New-Object byte[] $n
        $by = New-Object byte[] $n
        [Runtime.InteropServices.Marshal]::Copy($dx.Scan0, $bx, 0, $n)
        [Runtime.InteropServices.Marshal]::Copy($dy.Scan0, $by, 0, $n)
        $x.UnlockBits($dx)
        $y.UnlockBits($dy)
        $diff = 0
        $max = 0
        for ($i = 0; $i -lt $n; $i += 4) {
            $d = [math]::Max([math]::Max([math]::Abs($bx[$i] - $by[$i]), [math]::Abs($bx[$i + 1] - $by[$i + 1])), [math]::Abs($bx[$i + 2] - $by[$i + 2]))
            if ($d -gt 2) { $diff++ }
            if ($d -gt $max) { $max = $d }
        }
        return @{ comparable = $true; pixels = $x.Width * $x.Height; differing = $diff; maxDelta = $max }
    } finally {
        $x.Dispose()
        $y.Dispose()
    }
}

function New-ScriptedDocument([string]$path) {
    $make = $helpers + @"
closeAll();
var d = app.documents.add(DocumentColorSpace.CMYK, 600, 400);
function cmyk(c, m, y, k) { var x = new CMYKColor(); x.cyan = c; x.magenta = m; x.yellow = y; x.black = k; return x; }
var g = d.spots.add(); g.name = "Test Global"; g.colorType = ColorModel.PROCESS; g.color = cmyk(80, 20, 0, 0);
var s = d.spots.add(); s.name = "Test Spot"; s.colorType = ColorModel.SPOT; s.color = cmyk(0, 90, 70, 0);
var gr = d.gradients.add(); gr.name = "Test Gradient"; gr.type = GradientType.LINEAR;
gr.gradientStops[0].color = cmyk(0, 0, 100, 0); gr.gradientStops[1].color = cmyk(100, 0, 0, 0);
var gc = new SpotColor(); gc.spot = g; gc.tint = 100;
var sc = new SpotColor(); sc.spot = s; sc.tint = 60;
var grc = new GradientColor(); grc.gradient = gr;
var r1 = d.pathItems.rectangle(380, 20, 120, 120); r1.fillColor = gc; r1.stroked = false;
var r2 = d.pathItems.rectangle(380, 160, 120, 120); r2.fillColor = sc; r2.stroked = false;
var r3 = d.pathItems.rectangle(380, 300, 120, 120); r3.fillColor = grc; r3.stroked = false;
// A pattern from a small tile, made by the probe (the DOM's patterns.add()
// makes an empty one).
// The tile is a group: an unpainted bounding square at the back, a dot in front.
var tile = d.groupItems.add();
var dot = tile.pathItems.ellipse(196, 24, 12, 12); dot.fillColor = cmyk(0, 0, 0, 80); dot.stroked = false;
var bounds = tile.pathItems.rectangle(200, 20, 20, 20); bounds.filled = false; bounds.stroked = false;
bounds.zOrder(ZOrderMethod.SENDTOBACK);
d.selection = [tile];
var made = { pattern: false, probe: ipt.request("spike-probes.s4.makePattern", { name: "Test Pattern" }) };
try {
    if (!made.probe.ok || !made.probe.result.made) throw new Error("the probe made no pattern");
    var p = d.patterns.getByName("Test Pattern");
    var pc = new PatternColor(); pc.pattern = p;
    var r4 = d.pathItems.rectangle(380, 440, 120, 120); r4.fillColor = pc; r4.stroked = false;
    made.pattern = true;
} catch (e) { made.patternError = String(e); }
d.selection = null;
d.saveAs(new File($(Js $path)));
made.swatches = swatchNames(d);
made.patterns = d.patterns.length;
ipt.stringify(made);
"@
    return (Invoke-Jsx $make 300) | ConvertFrom-Json
}

$report = [ordered]@{ startedAt = (Get-Date).ToString('o'); source = $(if ($Document) { 'sitting' } else { 'scripted' }); checks = @() }
Enter-SpikeRun 'S4'
Write-Host 'S4: starting Illustrator ...'
$report.startSeconds = Start-OwnIllustrator
try {
    $original = Join-Path $work 'source.ai'
    if ($Document) {
        Copy-Item -LiteralPath $Document $original -Force
    } else {
        $report.scripted = New-ScriptedDocument $original
    }
    # The swatches a new document starts with are not candidates.
    $defaults = ((Invoke-Jsx ($helpers + 'closeAll(); var n = app.documents.add(DocumentColorSpace.CMYK); var s = swatchNames(n); n.close(SaveOptions.DONOTSAVECHANGES); ipt.stringify(s);') 120) | ConvertFrom-Json)
    $all = ((Invoke-Jsx ($helpers + "closeAll(); var d = app.open(new File($(Js $original))); var s = swatchNames(d); closeAll(); ipt.stringify(s);") 300) | ConvertFrom-Json)
    $candidates = @($all | Where-Object { $defaults -notcontains $_ })
    $report.candidates = $candidates
    Write-Host "S4: $($candidates.Count) candidate swatches."

    $i = 0
    foreach ($name in $candidates) {
        foreach ($deleteCustom in $false, $true) {
            $i++
            $copy = Join-Path $work "check-$i.ai"
            $before = Join-Path $work "check-$i-before.png"
            $after = Join-Path $work "check-$i-after.png"
            $reopened = Join-Path $work "check-$i-reopened.png"
            Copy-Item -LiteralPath $original $copy -Force
            $setup = $helpers + @"
closeAll();
var d = app.open(new File($(Js $copy)));
png(d, $(Js $before));
ipt.stringify({ patterns: d.patterns.length, spots: d.spots.length, gradients: d.gradients.length });
"@
            $counts = (Invoke-Jsx $setup 300) | ConvertFrom-Json
            $info = $null
            try {
                $listed = Invoke-Core 'spike-probes.s4.listSwatches'
                $info = @($listed.swatches | Where-Object { $_.name -eq $name }) | Select-Object -First 1
                $removed = Invoke-Core 'spike-probes.s4.removeSwatch' @{ name = $name; deleteCustomColor = $deleteCustom }
            } catch {
                $removed = @{ failed = $_.Exception.Message }
            }
            $check = $helpers + @"
var d = app.activeDocument;
png(d, $(Js $after));
var c = { patterns: d.patterns.length, spots: d.spots.length, gradients: d.gradients.length, stillListed: false };
var n = swatchNames(d);
for (var k = 0; k < n.length; k++) if (n[k] === $(Js $name)) c.stillListed = true;
d.save();
d.close(SaveOptions.DONOTSAVECHANGES);
var e = app.open(new File($(Js $copy)));
png(e, $(Js $reopened));
c.reopened = { patterns: e.patterns.length, spots: e.spots.length, gradients: e.gradients.length };
closeAll();
ipt.stringify(c);
"@
            $afterCounts = (Invoke-Jsx $check 300) | ConvertFrom-Json
            $report.checks += [ordered]@{
                swatch = $name; kind = $info.kind; global = $info.global; spot = $info.spot
                deleteCustomColor = $deleteCustom; removed = $removed
                countsBefore = $counts; countsAfter = $afterCounts
                pictureAfterRemoval = (Compare-Png $before $after)
                pictureAfterReopen = (Compare-Png $before $reopened)
            }
            Write-Host "S4: $name (delete definition: $deleteCustom) checked."
        }
    }
} finally {
    Write-Host 'S4: quitting Illustrator ...'
    Stop-OwnIllustrator
    Exit-SpikeRun 'S4'
    $report.finishedAt = (Get-Date).ToString('o')
    Write-JsonFile (Join-Path $script:Out "S4-removal-$($report.source).json") $report
}
