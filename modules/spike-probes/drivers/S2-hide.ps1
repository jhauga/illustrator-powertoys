<#
.SYNOPSIS
    Spike S2, the palette fallback: keep a modeless CEP window loaded and
    hidden between uses, and time how fast it comes back.
.DESCRIPTION
    In an Illustrator this script starts (never one already open), opens the
    probe's modeless palette window and waits for its page. Then, -Rounds
    times: hides the window with ShowWindow(SW_HIDE), waits, shows it again
    with ShowWindow(SW_SHOWNORMAL), and times, through the window's debugging
    port, the first animation frame the page paints after the show. Also
    records the page's visibility events and that its state (a counter set
    before the first hide) survives, and checks the core still answers.
    PlugPlug exports no call to hide an extension window, so the core would
    do the same with the window's handle (an NSWindow on macOS).
    Results: build\spikes\S2-hide.json. On 11-29-26 no CEP debugging port
    answered in the runs this script started, so it stopped before the first
    round; the Command Palette times the show from inside the page instead.
.EXAMPLE
    .\modules\spike-probes\drivers\S2-hide.ps1
#>
[CmdletBinding()]
param(
    [int]$Rounds = 20
)

. (Join-Path $PSScriptRoot 'lib.ps1')

Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Text;
namespace IptHide {
public static class Win {
    public delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    // A top-level window of the process with this class, whose title is not skipTitle.
    public static long Find(uint processId, string cls, string skipTitle) {
        long found = 0;
        EnumWindows(delegate (IntPtr h, IntPtr l) {
            uint pid;
            GetWindowThreadProcessId(h, out pid);
            if (pid != processId) return true;
            StringBuilder c = new StringBuilder(256), t = new StringBuilder(256);
            GetClassName(h, c, 256);
            GetWindowText(h, t, 256);
            if (c.ToString() == cls && t.ToString() != skipTitle) { found = h.ToInt64(); return false; }
            return true;
        }, IntPtr.Zero);
        return found;
    }
}
}
'@

$cdp = Join-Path $script:Repo 'tools\integration\cdp.mjs'
$port = 8702
function Invoke-Page([string]$expression) {
    $out = & node $cdp --port $port --eval $expression 2>&1
    if ($LASTEXITCODE -ne 0) { throw "cdp: $out" }
    return ($out | Out-String).Trim() | ConvertFrom-Json
}
function Find-Palette { [IptHide.Win]::Find([uint32]$script:IllustratorPid, 'PLUGPLUG_UI_NATIVE_WINDOW_CLASS_NAME', 'PowerToys Settings') }

$report = [ordered]@{ startedAt = (Get-Date).ToString('o'); rounds = @() }
Enter-SpikeRun 'S2hide'
Write-Host 'S2: starting Illustrator ...'
$report.startSeconds = Start-OwnIllustrator
try {
    if (-not (Wait-Cep)) { throw 'CEP did not start.' }
    [void](Invoke-Core 'core.openWindow' @{ window = 'spike-palette-modeless' })
    $deadline = (Get-Date).AddSeconds(30)
    $palette = $null
    while (-not $palette -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 300; $palette = Find-Palette }
    if (-not $palette) { throw 'The palette window did not open.' }
    $report.window = '0x{0:x}' -f $palette
    $handle = [IntPtr]$palette
    # The debugging port answers a moment after the window shows.
    $deadline = (Get-Date).AddSeconds(30)
    $reached = $false
    while (-not $reached -and (Get-Date) -lt $deadline) {
        try { $reached = [bool](Invoke-Page 'true') } catch { Start-Sleep -Milliseconds 500 }
    }
    if (-not $reached) { throw "The palette's debugging port ($port) did not answer." }
    [void](Invoke-Page 'window.__ipt = { counter: 41, visibility: [] }; document.addEventListener("visibilitychange", () => window.__ipt.visibility.push([document.visibilityState, Math.round(performance.now())])); window.__ipt.counter += 1; true')
    for ($i = 1; $i -le $Rounds; $i++) {
        [void][IptHide.Win]::ShowWindow($handle, 0)
        Start-Sleep -Milliseconds 600
        $hiddenVisible = [IptHide.Win]::IsWindowVisible($handle)
        $hiddenState = Invoke-Page 'document.visibilityState'
        $watch = [Diagnostics.Stopwatch]::StartNew()
        [void][IptHide.Win]::ShowWindow($handle, 1)
        $shownAt = $watch.Elapsed.TotalMilliseconds
        $frame = Invoke-Page 'new Promise((resolve) => requestAnimationFrame(() => resolve({ state: document.visibilityState, counter: window.__ipt.counter })))'
        $report.rounds += [ordered]@{ round = $i; hiddenVisible = $hiddenVisible; hiddenState = $hiddenState
            showMs = [Math]::Round($shownAt, 2); firstFrameMs = [Math]::Round($watch.Elapsed.TotalMilliseconds, 1)
            stateAfter = $frame.state; counterKept = ($frame.counter -eq 42) }
        Start-Sleep -Milliseconds 300
    }
    # The same page call with the window simply open, for the debugging port's own share of the time.
    $base = @()
    for ($i = 1; $i -le 10; $i++) {
        $watch = [Diagnostics.Stopwatch]::StartNew()
        [void](Invoke-Page 'new Promise((resolve) => requestAnimationFrame(() => resolve(true)))')
        $base += [Math]::Round($watch.Elapsed.TotalMilliseconds, 1)
    }
    $report.openWindowFrameMs = $base
    $report.visibilityEvents = Invoke-Page 'window.__ipt.visibility'
    $report.coreAnswers = [bool](Invoke-Core 'test.state')
    $frames = @($report.rounds | ForEach-Object { $_.firstFrameMs } | Sort-Object)
    $report.summary = [ordered]@{
        rounds = $frames.Count
        firstFrameMedianMs = $frames[[int][Math]::Floor($frames.Count / 2)]
        firstFrameMaxMs = $frames[-1]
        openWindowMedianMs = (@($base | Sort-Object))[5]
        hiddenEveryRound = -not ($report.rounds | Where-Object { $_.hiddenVisible })
        stateKeptEveryRound = -not ($report.rounds | Where-Object { -not $_.counterKept })
    }
} finally {
    Write-Host 'S2: quitting Illustrator ...'
    Stop-OwnIllustrator
    Exit-SpikeRun 'S2hide'
    $report.finishedAt = (Get-Date).ToString('o')
    Write-JsonFile (Join-Path $script:Out 'S2-hide.json') $report
}
