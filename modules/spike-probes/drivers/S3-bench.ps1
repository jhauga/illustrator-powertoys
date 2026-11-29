<#
.SYNOPSIS
    Spike S3: the bridge bench, over CSXS events and over script messages.

.DESCRIPTION
    In an Illustrator this script starts (never one already open), opens the
    settings window and runs S3-bench.mjs in it through the window's remote
    debugging port: sequential round trips at 1 KB, 64 KB, 1 MB and 3.6 MB
    (the largest that fits the core's 4 MB request limit once escaped), one
    over the limit, 100 at once, the same with a second extension open, the
    script transport, a reload during a burst, and a close during a burst.
    After the close it checks the core over COM, reopens the window and runs
    a short bench again. Results: build\spikes\S3-bench.json and
    S3-summary.json (the core's bridge counters, including requests that
    arrived off the main thread).

.EXAMPLE
    .\modules\spike-probes\drivers\S3-bench.ps1
    .\modules\spike-probes\drivers\S3-bench.ps1 -Quick
#>
[CmdletBinding()]
param(
    # Small counts, to check the driver.
    [switch]$Quick
)

. (Join-Path $PSScriptRoot 'lib.ps1')

function Wait-DebugPort([int]$port, [int]$seconds) {
    $deadline = (Get-Date).AddSeconds($seconds)
    while ((Get-Date) -lt $deadline) {
        try {
            $targets = Invoke-RestMethod -Uri "http://127.0.0.1:$port/json" -TimeoutSec 2
            if (@($targets | Where-Object { $_.type -eq 'page' }).Count -gt 0) { return $true }
        } catch { }
        Start-Sleep -Milliseconds 500
    }
    return $false
}

$summary = [ordered]@{ startedAt = (Get-Date).ToString('o'); quick = [bool]$Quick }
$benchArgs = @()
if ($Quick) { $benchArgs += '--quick' }
Enter-SpikeRun 'S3'
$logOffset = if (Test-Path (Get-TodayLog)) { (Get-Item (Get-TodayLog)).Length } else { 0 }
Write-Host 'S3: starting Illustrator ...'
$summary.startSeconds = Start-OwnIllustrator
try {
    if (-not (Wait-Cep 180)) { throw 'CEP did not start.' }
    $summary.before = (Invoke-Core 'test.state').bridge
    [void](Invoke-Core 'core.openWindow' @{ window = 'settings' })
    if (-not (Wait-DebugPort 8701 60)) { throw 'The settings window did not open a debugging port.' }

    & node (Join-Path $PSScriptRoot 'S3-bench.mjs') --phase main @benchArgs | Out-Host
    $summary.mainExit = $LASTEXITCODE

    # After the close in the middle of a burst: is the core still answering?
    Start-Sleep -Seconds 3
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $hello = Invoke-Core 'core.hello'
    $summary.afterClose = [ordered]@{ helloMs = $watch.Elapsed.TotalMilliseconds; hello = $hello; bridge = (Invoke-Core 'test.state').bridge }
    [void](Invoke-Core 'core.openWindow' @{ window = 'settings' })
    if (Wait-DebugPort 8701 60) {
        & node (Join-Path $PSScriptRoot 'S3-bench.mjs') --phase after-close | Out-Host
    } else {
        $summary.afterClose.reopened = $false
    }
    $summary.after = (Invoke-Core 'test.state').bridge
    $summary.log = @((Read-LogSince (Get-TodayLog) $logOffset) -split "`r?`n" | Where-Object { $_ -match ' (error|warn) ' } | Select-Object -Last 40)
} finally {
    Write-Host 'S3: quitting Illustrator ...'
    Stop-OwnIllustrator
    Exit-SpikeRun 'S3'
    $summary.finishedAt = (Get-Date).ToString('o')
    Write-JsonFile (Join-Path $script:Out 'S3-summary.json') $summary
}
