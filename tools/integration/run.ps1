<#
.SYNOPSIS
    Runs the integration scenarios in a copy of Illustrator this script starts.

.DESCRIPTION
    Starts Illustrator through COM, waits for the plug-in's startup line in
    today's log and for CEP to have started (Illustrator is still starting
    until then, and a script call can fault inside it), runs each scenario,
    writes the results as JSON, and quits
    Illustrator again. Scenarios are tools\integration\scenarios\*.jsx and
    *.mjs, and modules\*\tests\integration\*.jsx, in name order.

    A .jsx scenario is joined with lib\assert.jsx into one script and run
    through DoJavaScript. One that ends a step with next(ms, carry) runs
    again after Illustrator has idled that long, with IPT_STEP one higher.
    A .mjs scenario runs in Node and checks a CEP window through its debug
    port (lib\ui.mjs); "// window: <name>" has the core open that window
    first. After every scenario, any PowerToys window left open is closed
    (close-windows.mjs): Illustrator has hung inside documents.add() while a
    CEP window was open, with none of the plug-in's code running.

    A scenario whose first lines hold "// launch: <setup>" runs in a start of
    its own, prepared by that setup (ExtendScript reads "//@" as a directive,
    so the marker avoids it):
      crash-sentinel  leaves a startup sentinel behind, as a crashed start does
      restart         nothing: a plain second start, to find what the first left
    and "// wait: <seconds>" lets Illustrator idle that long before the
    scenario runs (for a CEP window to load and talk to the core).

    It never attaches to an Illustrator that is already open, so a session
    with documents in it is never touched: it stops instead. A script call
    that has not answered after 300 seconds fails its scenario; the windows
    that Illustrator showed go to build\integration\hang-<time>.txt, then it
    is ended and the run goes on with the next start. A dialog that stays open for 10 seconds (a
    scenario waiting on it would wait forever) is cancelled and fails the
    scenario that was running, by its title. Scenarios open
    and save documents, which Illustrator records (Recent Files, Data
    Recovery, workspaces), so the run copies Illustrator's settings folder
    first and puts back whatever changed once its Illustrator has quit.

    Exit codes: 0 every scenario passed or was skipped, 1 a scenario failed,
    2 it could not run.

.EXAMPLE
    .\tools\integration\run.ps1
    .\tools\integration\run.ps1 -Version 2027 -Scenario hello
    .\tools\integration\run.ps1 -RestoreOnly
#>
[CmdletBinding()]
param(
    [ValidateSet('2026', '2027')]
    [string]$Version = '2026',

    # Scenario names without .jsx; all of them when omitted.
    [string[]]$Scenario,

    [int]$StartupTimeoutSeconds = 300,

    [string]$Output,

    # Leave Illustrator open after the last start.
    [switch]$KeepOpen,

    # Only put Illustrator's settings folder back from the last run's copy
    # (after a run that could not, such as one stopped by hand).
    [switch]$RestoreOnly
)

$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$repo = Split-Path -Parent (Split-Path -Parent $here)
$progIds = @{ '2026' = 'Illustrator.Application.30'; '2027' = 'Illustrator.Application.31' }
$progId = $progIds[$Version]
if (-not $Output) { $Output = Join-Path $repo 'build\integration-results.json' }
$settingsDir = Join-Path $env:APPDATA 'illustrator-powertoys'
$hostSettings = Join-Path $env:APPDATA ("Adobe\Adobe Illustrator {0} Settings" -f ([int]$Version - 1996))
$hostBackup = Join-Path $repo 'build\integration\host-settings-before'

function Write-Utf8([string]$path, [string]$text) {
    $dir = Split-Path -Parent $path
    if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
    [IO.File]::WriteAllText($path, $text, (New-Object Text.UTF8Encoding $false))
}

# COM calls are refused while Illustrator is busy (RPC_E_CALL_REJECTED,
# RPC_E_SERVERCALL_RETRYLATER); retry those until the deadline.
function Invoke-Retrying([scriptblock]$call, [datetime]$deadline) {
    while ($true) {
        try {
            return & $call
        } catch [Runtime.InteropServices.COMException] {
            $code = $_.Exception.ErrorCode
            if (($code -eq -2147418111 -or $code -eq -2147417846) -and (Get-Date) -lt $deadline) {
                Start-Sleep -Milliseconds 500
                continue
            }
            throw
        }
    }
}

function Read-LogSince([string]$file, [long]$offset) {
    if (-not (Test-Path $file)) { return '' }
    $stream = [IO.File]::Open($file, 'Open', 'Read', 'ReadWrite')
    try {
        if ($offset -gt $stream.Length) { $offset = 0 }
        [void]$stream.Seek($offset, 'Begin')
        $reader = New-Object IO.StreamReader($stream, [Text.Encoding]::UTF8)
        return $reader.ReadToEnd()
    } finally {
        $stream.Dispose()
    }
}

# Cancels any dialog of Illustrator's that stays up for 10 seconds, and
# notes its title in a file, one line per dialog: "<time>|<title>".
$dialogWatch = {
    param([int]$processId, [string]$log)
    Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class IptDialogWatch {
    delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc proc, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
    public static string[] Find(uint processId) {
        var found = new List<string>();
        EnumWindows((h, l) => {
            uint pid;
            GetWindowThreadProcessId(h, out pid);
            if (pid != processId || !IsWindowVisible(h)) return true;
            var cls = new StringBuilder(64);
            GetClassName(h, cls, 64);
            if (cls.ToString() != "#32770") return true;
            var title = new StringBuilder(256);
            GetWindowText(h, title, 256);
            found.Add(h.ToInt64() + "|" + title);
            return true;
        }, IntPtr.Zero);
        return found.ToArray();
    }
    public static void Close(long handle, bool force) {
        if (force) PostMessage(new IntPtr(handle), 0x0010, IntPtr.Zero, IntPtr.Zero);       // WM_CLOSE
        else PostMessage(new IntPtr(handle), 0x0111, new IntPtr(2), IntPtr.Zero);          // WM_COMMAND IDCANCEL
    }
}
"@
    $first = @{}
    while ($true) {
        foreach ($entry in [IptDialogWatch]::Find([uint32]$processId)) {
            $handle, $title = $entry -split '\|', 2
            if (-not $first.ContainsKey($handle)) { $first[$handle] = Get-Date; continue }
            $age = ((Get-Date) - $first[$handle]).TotalSeconds
            if ($age -ge 10) {
                [IptDialogWatch]::Close([long]$handle, $age -ge 14)
                if ($age -lt 11) { Add-Content -LiteralPath $log -Value ("{0:o}|{1}" -f (Get-Date), $title) -Encoding UTF8 }
            }
        }
        Start-Sleep -Milliseconds 500
    }
}

# What a hung Illustrator shows: its visible top-level windows (class,
# title, bounds, whether enabled), in build\integration\hang-<time>.txt.
# Reads only; nothing is sent to its windows. No picture: the screen there
# can show whatever is in front of Illustrator.
function Save-HangRecord([int]$processId) {
    if (-not ('IptHangRecord' -as [type])) {
        Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class IptHangRecord {
    delegate bool EnumProc(IntPtr h, IntPtr l);
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc proc, IntPtr l);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
    public static string[] List(uint processId) {
        var found = new List<string>();
        EnumWindows((h, l) => {
            uint pid;
            GetWindowThreadProcessId(h, out pid);
            if (pid != processId || !IsWindowVisible(h)) return true;
            var cls = new StringBuilder(128);
            GetClassName(h, cls, 128);
            var title = new StringBuilder(256);
            GetWindowText(h, title, 256);
            RECT r;
            GetWindowRect(h, out r);
            found.Add(string.Format("{0}|{1}|{2}|{3},{4} {5}x{6}|{7}", h.ToInt64(), cls, title, r.Left, r.Top,
                r.Right - r.Left, r.Bottom - r.Top, IsWindowEnabled(h) ? "enabled" : "disabled"));
            return true;
        }, IntPtr.Zero);
        return found.ToArray();
    }
}
"@
    }
    $stem = Join-Path $repo ("build\integration\hang-{0:yyyyMMdd-HHmmss}" -f (Get-Date))
    try {
        $lines = [IptHangRecord]::List([uint32]$processId)
        Write-Utf8 "$stem.txt" (($lines -join "`n") + "`n")
        Write-Host "     what Illustrator showed: $stem.txt"
    } catch {
        Write-Warning "Could not record the hang: $($_.Exception.Message)"
    }
}

# Titles of the dialogs the watch closed since a time.
function Get-ClosedDialogs([string]$log, [datetime]$since) {
    if (-not (Test-Path -LiteralPath $log)) { return @() }
    return @(Get-Content -LiteralPath $log -Encoding UTF8 | ForEach-Object {
        $when, $title = $_ -split '\|', 2
        if ([datetime]$when -ge $since) { $title }
    })
}

# Script calls run on a thread of their own, so one that never returns
# (Illustrator stuck inside it) cannot stall the run: the caller gives up.
$scriptCall = @'
param($script, $retrySeconds)
$deadline = (Get-Date).AddSeconds($retrySeconds)
while ($true) {
    try { return $global:IptApp.DoJavaScript($script) }
    catch [Runtime.InteropServices.COMException] {
        $code = $_.Exception.ErrorCode
        if (($code -eq -2147418111 -or $code -eq -2147417846) -and (Get-Date) -lt $deadline) {
            Start-Sleep -Milliseconds 500
            continue
        }
        throw
    }
}
'@

function Open-ScriptThread {
    $rs = [runspacefactory]::CreateRunspace()
    # One thread for every call: the COM object belongs to the thread that made it.
    $rs.ApartmentState = 'STA'
    $rs.ThreadOptions = 'ReuseThread'
    $rs.Open()
    $init = [powershell]::Create()
    $init.Runspace = $rs
    [void]$init.AddScript("`$global:IptApp = New-Object -ComObject '$progId'").Invoke()
    $init.Dispose()
    return $rs
}

function Invoke-Script([string]$text, [int]$timeoutSeconds = 300) {
    $ps = [powershell]::Create()
    $ps.Runspace = $script:scriptThread
    [void]$ps.AddScript($scriptCall).AddArgument($text).AddArgument(120)
    $handle = $ps.BeginInvoke()
    if (-not $handle.AsyncWaitHandle.WaitOne($timeoutSeconds * 1000)) {
        $script:hung = $true
        throw "Illustrator did not answer the script call within $timeoutSeconds s"
    }
    try {
        $out = $ps.EndInvoke($handle)
        if ($ps.HadErrors) { throw $ps.Streams.Error[0].Exception }
        return ($out | Select-Object -First 1)
    } finally {
        $ps.Dispose()
    }
}

# A "// <name>: <value>" header from a scenario's first lines.
# Illustrator's own settings folder, copied before the run and put back
# after it: changed files are restored, new ones removed, missing ones
# copied back. Literal paths, since Data Recovery names hold brackets.
function Backup-HostSettings {
    if (-not (Test-Path -LiteralPath $hostSettings)) { return }
    if (Test-Path -LiteralPath $hostBackup) { Remove-Item -LiteralPath $hostBackup -Recurse -Force }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $hostBackup) | Out-Null
    Copy-Item -LiteralPath $hostSettings -Destination $hostBackup -Recurse
}

function Restore-HostSettings {
    if (-not (Test-Path -LiteralPath $hostBackup)) { return 0 }
    $deadline = (Get-Date).AddSeconds(60)
    while ((Get-Process -Name Illustrator -ErrorAction SilentlyContinue) -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 500 }
    if (Get-Process -Name Illustrator -ErrorAction SilentlyContinue) {
        Write-Warning "Illustrator is still running; its settings folder was not put back (the copy is in $hostBackup)."
        return 0
    }
    $root = (Resolve-Path -LiteralPath $hostSettings).Path
    $changed = 0
    foreach ($file in Get-ChildItem -LiteralPath $root -Recurse -File -Force) {
        $saved = Join-Path $hostBackup $file.FullName.Substring($root.Length).TrimStart('\')
        if (Test-Path -LiteralPath $saved) {
            if ((Get-FileHash -LiteralPath $saved).Hash -eq (Get-FileHash -LiteralPath $file.FullName).Hash) { continue }
            Copy-Item -LiteralPath $saved -Destination $file.FullName -Force
        } else {
            Remove-Item -LiteralPath $file.FullName -Force
        }
        $changed++
    }
    foreach ($file in Get-ChildItem -LiteralPath $hostBackup -Recurse -File -Force) {
        $live = Join-Path $root $file.FullName.Substring($hostBackup.Length).TrimStart('\')
        if (-not (Test-Path -LiteralPath $live)) {
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $live) | Out-Null
            Copy-Item -LiteralPath $file.FullName -Destination $live
            $changed++
        }
    }
    foreach ($dir in (Get-ChildItem -LiteralPath $root -Recurse -Directory -Force | Sort-Object { $_.FullName.Length } -Descending)) {
        $was = Join-Path $hostBackup $dir.FullName.Substring($root.Length).TrimStart('\')
        if (-not (Test-Path -LiteralPath $was) -and -not (Get-ChildItem -LiteralPath $dir.FullName -Force)) {
            Remove-Item -LiteralPath $dir.FullName
        }
    }
    return $changed
}

function Get-Header([string]$path, [string]$name) {
    foreach ($line in (Get-Content $path -TotalCount 6)) {
        if ($line -match "^\s*//\s*${name}:\s*(\S+)") { return $Matches[1] }
    }
    return ''
}

function Get-LaunchSetup([string]$path) { return Get-Header $path 'launch' }

function Get-Wait([string]$path) {
    $wait = Get-Header $path 'wait'
    if ($wait -match '^\d+$') { return [int]$wait }
    return 0
}

function New-Failure([string]$name, [string]$detail) {
    return [pscustomobject]@{ name = $name; ok = $false
        checks = @([pscustomobject]@{ label = 'scenario ran'; ok = $false; detail = $detail }) }
}

# A .jsx scenario, step by step.
function Invoke-JsxScenario($file, $app) {
    $body = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8
    $step = 0
    $carry = 'null'
    $checks = @()
    $result = $null
    while ($true) {
        $script = $prelude + "var IPT_STEP = $step; var IPT_CARRY = $carry;`n" + $assert + "`n" + $body
        $raw = $null
        try {
            $raw = Invoke-Script $script
            $result = $raw | ConvertFrom-Json
        } catch {
            $failure = New-Failure $file.BaseName "step ${step}: $($_.Exception.Message) $raw"
            $failure.checks = @($checks) + @($failure.checks)
            return $failure
        }
        $checks += @($result.checks)
        if ($result.skipped -or -not $result.next -or $step -ge 400) { break }
        $carry = 'null'
        if ($null -ne $result.next.carry) { $carry = $result.next.carry | ConvertTo-Json -Depth 10 -Compress }
        Start-Sleep -Milliseconds ([int]$result.next.afterMs)
        if (-not $result.next.again) { $step++ }
    }
    if (-not $result.skipped) {
        $result.checks = $checks
        $result.ok = ($checks.Count -gt 0) -and -not ($checks | Where-Object { -not $_.ok })
        $result.PSObject.Properties.Remove('next')
    }
    return $result
}

# A .mjs scenario: Node, against a CEP window's debug port.
function Invoke-NodeScenario($file, $app) {
    $window = Get-Header $file.FullName 'window'
    if ($window) {
        $open = $assert + "`nipt.stringify(ipt.request('core.openWindow', { window: '$window' }))"
        try { [void](Invoke-Script $open 120) }
        catch { return New-Failure $file.BaseName "the $window window did not open: $($_.Exception.Message)" }
    }
    $env:IPT_EXPECTED_VERSION = $expected
    $lines = @(& node $file.FullName)
    $last = $lines | Where-Object { $_ -match '^\s*\{' } | Select-Object -Last 1
    if (-not $last) { return New-Failure $file.BaseName "node printed no result (exit $LASTEXITCODE): $($lines -join ' ')" }
    try { return $last | ConvertFrom-Json }
    catch { return New-Failure $file.BaseName "node printed something that is not JSON: $last" }
}

function Invoke-Setup([string]$setup) {
    switch ($setup) {
        '' { }
        'crash-sentinel' {
            Write-Utf8 (Join-Path $settingsDir 'startup.sentinel') "left by tools\integration\run.ps1`n"
        }
        'restart' { }
        default { throw "Unknown launch setup '$setup'." }
    }
}

# Starts Illustrator, runs the scenarios, quits. Returns the launch record.
function Invoke-Launch([object[]]$files, [string]$setup, [bool]$quit) {
    Invoke-Setup $setup
    $logFile = Join-Path $env:LOCALAPPDATA ("illustrator-powertoys\logs\ipt-{0:yyyy-MM-dd}.log" -f (Get-Date))
    $logOffset = 0
    if (Test-Path $logFile) { $logOffset = (Get-Item $logFile).Length }

    $started = Get-Date
    $deadline = $started.AddSeconds($StartupTimeoutSeconds)
    $label = if ($setup) { " ($setup)" } else { '' }
    Write-Host "Starting Illustrator $Version through $progId$label ..."
    $app = $null
    while (-not $app) {
        try {
            $app = New-Object -ComObject $progId
        } catch {
            if ((Get-Date) -gt $deadline) { throw "Illustrator did not start: $($_.Exception.Message)" }
            Start-Sleep -Seconds 2
        }
    }
    $appVersion = Invoke-Retrying { $app.Version } $deadline
    $processInfo = Get-CimInstance Win32_Process -Filter "Name = 'Illustrator.exe'" | Select-Object -First 1
    $process = $null
    if ($processInfo) { $process = Get-Process -Id $processInfo.ProcessId -ErrorAction SilentlyContinue }
    Write-Host "Illustrator $appVersion is up after $([int]((Get-Date) - $started).TotalSeconds) s."

    $startupLine = $null
    while (-not $startupLine -and (Get-Date) -lt $deadline) {
        $startupLine = (Read-LogSince $logFile $logOffset) -split "`r?`n" |
            Where-Object { $_ -match ' info core startup ' } | Select-Object -First 1
        if (-not $startupLine) { Start-Sleep -Milliseconds 500 }
    }
    if ($startupLine) { Write-Host "Plug-in: $startupLine" } else { Write-Warning 'The plug-in wrote no startup line.' }

    # Illustrator goes on starting after the plug-in has (fonts, other
    # plug-ins, CEP), and a script call in that time can fault inside it. CEP
    # comes late, so the first scenario waits for the bridge's line.
    if ($startupLine) {
        $settleBy = (Get-Date).AddSeconds(60)
        $bridgeLine = $null
        while (-not $bridgeLine -and (Get-Date) -lt $settleBy) {
            $bridgeLine = (Read-LogSince $logFile $logOffset) -split "`r?`n" |
                Where-Object { $_ -match ' info core bridge listening ' } | Select-Object -First 1
            if (-not $bridgeLine) { Start-Sleep -Milliseconds 500 }
        }
        if (-not $bridgeLine) { Write-Warning 'CEP did not start within 60 s; the scenarios run anyway.' }
        Start-Sleep -Seconds 2
    }

    $dialogLog = Join-Path $repo 'build\integration\dialogs.log'
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dialogLog) | Out-Null
    $watch = $null
    if ($process) { $watch = Start-Job -ScriptBlock $dialogWatch -ArgumentList $process.Id, $dialogLog }

    $script:hung = $false
    $script:scriptThread = Open-ScriptThread
    $results = @()
    foreach ($file in $files) {
        if ($script:hung) {
            $results += [pscustomobject]@{ name = $file.BaseName; ok = $false; launch = $setup
                checks = @([pscustomobject]@{ label = 'scenario ran'; ok = $false; detail = 'not run: Illustrator hung in an earlier scenario' }) }
            Write-Host "FAIL $($file.BaseName): not run, Illustrator hung earlier"
            continue
        }
        $wait = Get-Wait $file.FullName
        if ($wait -gt 0) { Start-Sleep -Seconds $wait }
        $began = Get-Date
        if ($file.Extension -eq '.mjs') { $result = Invoke-NodeScenario $file $app }
        else { $result = Invoke-JsxScenario $file $app }
        # The next scenario starts with none of our windows open (see
        # close-windows.mjs).
        if (-not $script:hung) { [void](& node (Join-Path $repo 'tools\integration\close-windows.mjs') 2>&1) }
        foreach ($title in (Get-ClosedDialogs $dialogLog $began)) {
            $result.ok = $false
            $result.checks = @($result.checks) + @([pscustomobject]@{ label = 'no dialog stays open'; ok = $false
                detail = "the dialog `"$title`" was open for 10 s and was cancelled" })
        }
        $result | Add-Member -NotePropertyName launch -NotePropertyValue $setup -Force
        $results += $result
        $mark = if ($result.skipped) { 'SKIP' } elseif ($result.ok) { 'PASS' } else { 'FAIL' }
        Write-Host "$mark $($file.BaseName)$(if ($result.skipped) { ": $($result.reason)" })"
        foreach ($check in $result.checks) {
            if (-not $check.ok) { Write-Host "     failed: $($check.label) $($check.detail)" }
        }
    }

    if ($script:hung) {
        # Nothing more can be asked of it: end it, as a crash would.
        Write-Warning "Illustrator hung; ending process $($process.Id)."
        if ($process) { Save-HangRecord $process.Id }
        if ($watch) { Stop-Job $watch; Remove-Job $watch -Force; $watch = $null }
        try { $script:scriptThread.CloseAsync() } catch { }
        if ($process) { Stop-Process -Id $process.Id -Force -ErrorAction SilentlyContinue; [void]$process.WaitForExit(30000) }
        $quit = $false
    } elseif ($quit) {
        # A scenario that failed half way can leave a changed document open,
        # and Quit would then wait on a save prompt.
        $closeAll = 'while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES); "closed"'
        try { [void](Invoke-Script $closeAll 60) } catch { }
        try { $script:scriptThread.Close() } catch { }
    }
    if ($watch) { Stop-Job $watch; Remove-Job $watch -Force }
    if ($quit) {
        try { Invoke-Retrying { $app.Quit() } ((Get-Date).AddSeconds(30)) } catch { Write-Warning "Quit failed: $($_.Exception.Message)" }
        [void][Runtime.InteropServices.Marshal]::ReleaseComObject($app)
        if ($process -and -not $process.WaitForExit(90000)) { Write-Warning 'Illustrator is still running 90 s after Quit.' }
    }

    return [pscustomobject]@{
        setup       = $setup
        startedAt   = $started.ToString('o')
        illustrator = [ordered]@{ version = "$appVersion"; progId = $progId; exe = $(if ($processInfo) { $processInfo.ExecutablePath } else { $null }) }
        pluginStartupLine = $startupLine
        results     = $results
    }
}

# --- Preconditions ----------------------------------------------------------

if ($RestoreOnly) {
    if (Get-Process -Name Illustrator -ErrorAction SilentlyContinue) {
        Write-Error 'Quit Illustrator first: its settings folder is in use.'
        exit 2
    }
    Write-Output "Put back $(Restore-HostSettings) changed file(s) in Illustrator's settings folder."
    exit 0
}

$running = Get-Process -Name Illustrator -ErrorAction SilentlyContinue
if ($running) {
    Write-Error ("Illustrator is already running (process $($running.Id -join ', ')). Integration runs " +
        "start their own copy and never attach to an open one. Quit Illustrator, then run this again.")
    exit 2
}
if (-not (Test-Path "Registry::HKEY_CLASSES_ROOT\$progId")) {
    Write-Error "$progId is not registered; is Illustrator $Version installed?"
    exit 2
}

# In ordinal name order, so "safe-mode-banner.mjs" comes before "safe-mode.jsx".
$found = @(Get-ChildItem (Join-Path $here 'scenarios') -File | Where-Object { $_.Extension -eq '.jsx' -or $_.Extension -eq '.mjs' })
$names = [string[]]@($found | ForEach-Object { $_.Name })
[Array]::Sort($names, [StringComparer]::Ordinal)
$scenarioFiles = @($names | ForEach-Object { $name = $_; $found | Where-Object { $_.Name -eq $name } })
$scenarioFiles += @(Get-ChildItem (Join-Path $repo 'modules') -Directory |
    ForEach-Object { Join-Path $_.FullName 'tests\integration' } |
    Where-Object { Test-Path $_ } |
    ForEach-Object { Get-ChildItem $_ -Filter *.jsx })
if ($Scenario) { $scenarioFiles = @($scenarioFiles | Where-Object { $Scenario -contains $_.BaseName }) }
if (-not $scenarioFiles) {
    Write-Error 'No scenarios matched.'
    exit 2
}

$expected = (Get-Content (Join-Path $repo 'VERSION') -Raw).Trim()
$prelude = "var IPT_EXPECTED = { version: `"$expected`" };`n"
$assert = Get-Content -LiteralPath (Join-Path $here 'lib\assert.jsx') -Raw -Encoding UTF8

# One start per launch setup; plain scenarios first.
$groups = [ordered]@{}
foreach ($file in $scenarioFiles) {
    $setup = Get-LaunchSetup $file.FullName
    if (-not $groups.Contains($setup)) { $groups[$setup] = @() }
    $groups[$setup] += $file
}
$order = @($groups.Keys | Sort-Object { if ($_ -eq '') { 0 } else { 1 } }, { $_ })

$launches = @()
Backup-HostSettings
try {
    for ($i = 0; $i -lt $order.Count; $i++) {
        $isLast = $i -eq ($order.Count - 1)
        $launches += Invoke-Launch $groups[$order[$i]] $order[$i] (-not ($isLast -and $KeepOpen))
    }
} catch {
    Write-Error $_.Exception.Message
    if (-not $KeepOpen) { [void](Restore-HostSettings) }
    exit 2
}
if ($KeepOpen) {
    Write-Warning "Illustrator is still open, so its settings folder was not put back; the copy is in $hostBackup."
} else {
    Write-Host "Put back $(Restore-HostSettings) changed file(s) in Illustrator's settings folder."
}

$all = @($launches | ForEach-Object { $_.results })
$failed = @($all | Where-Object { -not $_.ok -and -not $_.skipped }).Count
$skipped = @($all | Where-Object { $_.skipped }).Count
$report = [ordered]@{
    version  = $Version
    passed   = $all.Count - $failed - $skipped
    skipped  = $skipped
    failed   = $failed
    launches = $launches
}
Write-Utf8 $Output ($report | ConvertTo-Json -Depth 14)
Write-Output "$($all.Count - $failed - $skipped) passed, $skipped skipped, $failed failed. Results: $Output"
if ($failed -gt 0) { exit 1 }
exit 0
