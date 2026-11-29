# Dot-source: drives a sitting through the desktop, for when a script rather
# than a person does the steps. Screenshots (with an optional coordinate
# grid), mouse and keyboard input that only ever goes to an Illustrator
# brought to the front, popup menus read by their item text, plus the
# drivers' helpers from lib.ps1. Illustrator must be one this run started;
# the settings folder is copied and put back with Enter-SpikeRun and
# Exit-SpikeRun as usual.
. (Join-Path $PSScriptRoot '..\lib.ps1')
$script:DeskOut = Join-Path $script:Out 'desk'
$script:Shots = Join-Path $script:DeskOut 'shots'
if (-not (Test-Path $script:Shots)) { New-Item -ItemType Directory -Force $script:Shots | Out-Null }
$dll = Join-Path $script:DeskOut 'Desk.dll'
$src = Join-Path $PSScriptRoot 'Desk.cs'
if (-not (Test-Path $dll) -or (Get-Item $dll).LastWriteTime -lt (Get-Item $src).LastWriteTime) {
    Add-Type -Path $src -ReferencedAssemblies System.Drawing, System.Windows.Forms -OutputAssembly $dll -OutputType Library
}
Add-Type -AssemblyName System.Windows.Forms
Add-Type -Path $dll
[Desk.D]::Init()

function Get-AiPid { (Get-RunningIllustrator | Select-Object -First 1).ProcessId }
function Get-AiMain { [Desk.D]::Windows((Get-AiPid)) | Where-Object { $_.Cls -eq 'illustrator' } | Select-Object -First 1 }
function Get-AiWindows { [Desk.D]::Windows((Get-AiPid)) | ForEach-Object { $_.ToString() } }
function Connect-Ai {
    $script:IllustratorPid = Get-AiPid
    if (-not $script:IllustratorPid) { throw 'Illustrator is not running.' }
    $script:App = New-Object -ComObject $script:ProgId
}
function Enter-Ai {
    $pidNow = Get-AiPid
    if ([Desk.D]::ForegroundPid() -eq $pidNow) { return }
    $main = Get-AiMain
    if (-not [Desk.D]::Activate($main.Hwnd)) {
        Start-Sleep -Milliseconds 300
        if ([Desk.D]::ForegroundPid() -ne $pidNow) { throw 'Illustrator would not come to the front.' }
    }
}
# Every input goes to Illustrator only: it is brought forward first.
function Click([int]$x, [int]$y) { Enter-Ai; [Desk.D]::Click($x, $y) }
function DoubleClick([int]$x, [int]$y) { Enter-Ai; [Desk.D]::DoubleClick($x, $y) }
function RightClick([int]$x, [int]$y) { Enter-Ai; [Desk.D]::RightClick($x, $y) }
function Drag([int]$x1, [int]$y1, [int]$x2, [int]$y2, [int]$steps = 25, [int]$ms = 20) { Enter-Ai; [Desk.D]::Drag($x1, $y1, $x2, $y2, $steps, $ms) }
function Wheel([int]$x, [int]$y, [int]$notches, [int]$ms = 250) { Enter-Ai; [Desk.D]::Wheel($x, $y, $notches, $ms) }
function Keys([string]$combo, [int]$hold = 80) { Enter-Ai; [Desk.D]::Keys($combo, $hold) }
function TypeText([string]$text, [int]$ms = 40) { Enter-Ai; [Desk.D]::Type($text, $ms) }
function MoveTo([int]$x, [int]$y) { Enter-Ai; [Desk.D]::Glide($x, $y, 8, 10) }
function Shot([string]$name, [int]$x = 0, [int]$y = 0, [int]$w = 1920, [int]$h = 1200, [double]$scale = 0.7, [int]$grid = 100) {
    $path = Join-Path $script:Shots "$name.png"
    [Desk.D]::Shot($path, $x, $y, $w, $h, $scale, $grid)
    return $path
}
function Get-OpenMenus {
    $i = 0
    foreach ($menu in [Desk.D]::Menus()) { "-- menu $i"; $menu | ForEach-Object { $_.ToString() }; $i++ }
}
# Clicks the item of the newest open popup whose text starts with $text.
# The pointer goes into that popup first and then along it, as a hand
# does: a straight line from the menu bar or a parent item crosses other
# menu titles and items, which open their own menus on the way.
function Select-MenuItem([string]$text) {
    $menus = [Desk.D]::Menus()
    if ($menus.Count -eq 0) { throw 'No menu is open.' }
    $menu = $menus[$menus.Count - 1]
    $item = $menu | Where-Object { $_.Text.Replace('&', '') -like "$text*" } | Select-Object -First 1
    if (-not $item) { throw "No item '$text' in: $(($menu | ForEach-Object Text) -join ' | ')" }
    $x = [int](($item.L + $item.R) / 2)
    $y = [int](($item.T + $item.B) / 2)
    Enter-Ai
    $at = [System.Windows.Forms.Cursor]::Position
    $inX = [Math]::Min([Math]::Max($at.X, $item.L + 12), $item.R - 12)
    $top = ($menu | Measure-Object -Property T -Minimum).Minimum
    if ($at.Y -lt $top) {
        # From the menu bar: down off it first, then across.
        [Desk.D]::Glide($at.X, $top + 6, 4, 15)
        [Desk.D]::Glide($inX, $top + 6, 6, 15)
    } else {
        # From a parent item: across into the submenu first, then along it.
        [Desk.D]::Glide($inX, $at.Y, 6, 15)
    }
    [Desk.D]::Glide($inX, $y, 8, 15)
    if ($item.Popup) {
        # A submenu opens under the pointer; a click on its item would close
        # the menus again.
        [Desk.D]::Glide($x, $y, 6, 15)
        for ($i = 0; $i -lt 20 -and [Desk.D]::Menus().Count -le $menus.Count; $i++) { Start-Sleep -Milliseconds 100 }
        if ([Desk.D]::Menus().Count -le $menus.Count) { Click $x $y }
    } else {
        Click $x $y
    }
    Start-Sleep -Milliseconds 350
    return $item
}
function Probe([string]$method, $params = @{}) { Invoke-Core $method $params }
function RunMenu([string]$id) { (Invoke-Core 'test.runMenu' @{ id = $id }).ran }

# One S1 target: three notches up and three down over (x, y), then a click on (cx, cy).
function Hit-Target([int]$x, [int]$y, [int]$cx, [int]$cy) {
    Wheel $x $y 3 300; Start-Sleep -Milliseconds 300
    Wheel $x $y -3 300; Start-Sleep -Milliseconds 300
    Click $cx $cy; Start-Sleep -Milliseconds 600
}
function S1-Next { [void](RunMenu 'spike-probes.s1-next'); (Probe 'spike-probes.status').steps[0] }
function S1-Tail([int]$n = 8) {
    $f = Join-Path $script:SpikeLogs ('S1-{0:yyyy-MM-dd}.jsonl' -f (Get-Date))
    Get-Content $f -Tail $n | ConvertFrom-Json | ForEach-Object {
        $top = if ($_.under) { $_.under[0] } elseif ($_.target) { $_.target[0] } else { $null }
        "{0} {1} step {2} {3}" -f $_.t, $_.event, $_.step, $(if ($top) { "$($top.class) `"$($top.text)`"" } else { '' })
    }
}
function S4-Next { [void](RunMenu 'spike-probes.s4-next'); (Probe 'spike-probes.status').steps[1] }
function S4-Tail([int]$n = 12) {
    $f = Join-Path $script:SpikeLogs ('S4-{0:yyyy-MM-dd}.jsonl' -f (Get-Date))
    Get-Content $f -Tail $n | ForEach-Object { if ($_.Length -gt 400) { $_.Substring(0, 400) + '...' } else { $_ } }
}
function Select-Named([string]$name) { [void](Invoke-Jsx "var d = app.activeDocument; d.selection = null; var a = d.pageItems.getByName('$name'); a.selected = true; 'ok'") }
function Paint([string]$name) {
    Invoke-Jsx @"
(function () {
  function desc(c) {
    if (!c) return 'none';
    var t = c.typename;
    if (t == 'RGBColor') return 'RGB ' + Math.round(c.red) + ',' + Math.round(c.green) + ',' + Math.round(c.blue);
    if (t == 'SpotColor') return 'Spot ' + c.spot.name;
    if (t == 'GradientColor') return 'Gradient ' + c.gradient.name;
    if (t == 'PatternColor') return 'Pattern ' + c.pattern.name;
    return t;
  }
  var d = app.activeDocument, it = d.pageItems.getByName('$name');
  var out = '${name}: ';
  if (it.typename == 'TextFrame') out += 'text fill ' + desc(it.textRange.characterAttributes.fillColor);
  else out += 'fill ' + (it.filled ? desc(it.fillColor) : 'none') + ', stroke ' + (it.stroked ? desc(it.strokeColor) : 'none');
  return out + '; swatches ' + d.swatches.length + ', groups ' + d.swatchGroups.length;
})()
"@
}
# A patient drag, for HTML panels (OLE drag and drop polls the mouse).
function SlowDrag([int]$x1, [int]$y1, [int]$x2, [int]$y2) {
    Enter-Ai
    [Desk.D]::Glide($x1, $y1, 10, 15); Start-Sleep -Milliseconds 300
    [Desk.D]::Down($x1, $y1); Start-Sleep -Milliseconds 400
    [Desk.D]::Glide($x1 + 6, $y1 + 6, 6, 40); Start-Sleep -Milliseconds 400
    [Desk.D]::Glide($x2, $y2, 60, 30); Start-Sleep -Milliseconds 300
    [Desk.D]::Glide($x2 + 4, $y2 + 2, 4, 60); Start-Sleep -Milliseconds 800
    [Desk.D]::Up($x2 + 4, $y2 + 2); Start-Sleep -Milliseconds 800
}
function S5-Next { [void](RunMenu 'spike-probes.s5-next'); (Probe 'spike-probes.status').steps[2] }
function Log-Tail([string]$spike, [int]$n = 6) {
    $f = Join-Path $script:SpikeLogs ('{0}-{1:yyyy-MM-dd}.jsonl' -f $spike, (Get-Date))
    Get-Content $f -Tail $n | ForEach-Object { if ($_.Length -gt 360) { $_.Substring(0, 360) + '...' } else { $_ } }
}
function Title { (Get-AiMain).Title }
