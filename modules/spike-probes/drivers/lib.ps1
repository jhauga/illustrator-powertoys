# Shared by the spike drivers (dot-source it): starts an Illustrator of its
# own, never one that is already open; talks to the core through
# sendScriptMessage; runs scripts with a watchdog; and puts Illustrator's own
# settings folder back as it was, since the drivers toggle panels, change
# view settings and open files (Recent Files).

$ErrorActionPreference = 'Stop'
$script:Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..\..')).Path
$script:ProgId = 'Illustrator.Application.30'
$script:Assert = Get-Content (Join-Path $script:Repo 'tools\integration\lib\assert.jsx') -Raw
$script:Out = Join-Path $script:Repo 'build\spikes'
$script:App = $null
$script:IllustratorPid = 0
$script:Runspace = $null
$script:HostSettings = Join-Path $env:APPDATA 'Adobe\Adobe Illustrator 30 Settings'
$script:SpikeLogs = Join-Path $env:LOCALAPPDATA 'illustrator-powertoys\logs\spikes'
$script:RunStarted = Get-Date

if (-not (Test-Path $script:Out)) { New-Item -ItemType Directory -Path $script:Out | Out-Null }

function Write-JsonLine([string]$file, $record) {
    $line = $record | ConvertTo-Json -Compress -Depth 20
    [IO.File]::AppendAllText($file, $line + "`n", (New-Object Text.UTF8Encoding $false))
}

function Write-JsonFile([string]$file, $value) {
    [IO.File]::WriteAllText($file, ($value | ConvertTo-Json -Depth 20), (New-Object Text.UTF8Encoding $false))
}

# Illustrator processes that are running. A crash report leaves a copy with
# no threads (Windows Error Reporting's snapshot of the crashed process)
# until the report is done; that copy runs nothing and is left out.
function Get-RunningIllustrator {
    return @(Get-CimInstance Win32_Process -Filter "Name = 'Illustrator.exe'" | Where-Object { $_.ThreadCount -gt 0 })
}

# True while Windows Error Reporting handles a crash of that process.
function Test-CrashReported([int]$processId) {
    return [bool](Get-CimInstance Win32_Process -Filter "Name = 'WerFault.exe'" | Where-Object { $_.CommandLine -match "-p $processId(\s|$)" })
}

function Assert-IllustratorClosed {
    $running = Get-RunningIllustrator | ForEach-Object { [pscustomobject]@{ Id = $_.ProcessId } }
    if ($running) {
        throw ("Illustrator is already running (process $($running.Id -join ', ')). The spike drivers start " +
            "their own copy and never attach to an open one. Quit Illustrator, then run this again.")
    }
}

# COM calls are refused while Illustrator is busy; retry those until the deadline.
function Invoke-Retrying([scriptblock]$call, [datetime]$deadline) {
    while ($true) {
        try {
            return & $call
        } catch [Runtime.InteropServices.COMException] {
            $code = $_.Exception.ErrorCode
            if (($code -eq -2147418111 -or $code -eq -2147417846) -and (Get-Date) -lt $deadline) {
                Start-Sleep -Milliseconds 300
                continue
            }
            throw
        }
    }
}

function Get-TodayLog { Join-Path $env:LOCALAPPDATA ("illustrator-powertoys\logs\ipt-{0:yyyy-MM-dd}.log" -f (Get-Date)) }

function Read-LogSince([string]$file, [long]$offset) {
    if (-not (Test-Path $file)) { return '' }
    $stream = [IO.File]::Open($file, 'Open', 'Read', 'ReadWrite')
    try {
        if ($offset -gt $stream.Length) { $offset = 0 }
        [void]$stream.Seek($offset, 'Begin')
        return (New-Object IO.StreamReader($stream, [Text.Encoding]::UTF8)).ReadToEnd()
    } finally {
        $stream.Dispose()
    }
}

# Starts Illustrator (only when none is running) and waits for the core's
# startup line. Returns seconds taken.
function Start-OwnIllustrator([int]$TimeoutSeconds = 300) {
    Assert-IllustratorClosed
    $log = Get-TodayLog
    $offset = if (Test-Path $log) { (Get-Item $log).Length } else { 0 }
    $earlier = @(Get-CimInstance Win32_Process -Filter "Name = 'Illustrator.exe'" | ForEach-Object ProcessId)
    $started = Get-Date
    $deadline = $started.AddSeconds($TimeoutSeconds)
    while (-not $script:App) {
        try { $script:App = New-Object -ComObject $script:ProgId }
        catch {
            if ((Get-Date) -gt $deadline) { throw "Illustrator did not start: $($_.Exception.Message)" }
            Start-Sleep -Seconds 2
        }
    }
    [void](Invoke-Retrying { $script:App.Version } $deadline)
    # Ours is the running one that was not there before.
    $script:IllustratorPid = (Get-RunningIllustrator | Where-Object { $earlier -notcontains $_.ProcessId } | Select-Object -First 1).ProcessId
    if (-not $script:IllustratorPid) { throw 'Illustrator answered, but its process was not found.' }
    $line = $null
    while (-not $line -and (Get-Date) -lt $deadline) {
        $line = (Read-LogSince $log $offset) -split "`r?`n" | Where-Object { $_ -match ' info core startup ' } | Select-Object -First 1
        if (-not $line) { Start-Sleep -Milliseconds 500 }
    }
    if (-not $line) { throw 'The plug-in wrote no startup line.' }
    $count = Invoke-Retrying { $script:App.Documents.Count } $deadline
    if ($count -gt 0) {
        throw "Illustrator opened with $count document(s) (Data Recovery?). The drivers only work without documents of yours open."
    }
    return [int]((Get-Date) - $started).TotalSeconds
}

# Without waiting: a call stuck in it ends once Illustrator has gone.
function Close-Runspace {
    if ($script:Runspace) {
        try { $script:Runspace.CloseAsync() } catch { }
        $script:Runspace = $null
    }
}

# Quits the Illustrator this script started, closing its documents unsaved.
function Stop-OwnIllustrator {
    Close-Runspace
    if (-not $script:App) { return }
    try {
        Invoke-Retrying { [void]$script:App.DoJavaScript('while (app.documents.length) app.documents[0].close(SaveOptions.DONOTSAVECHANGES);') } ((Get-Date).AddSeconds(30))
        Invoke-Retrying { $script:App.Quit() } ((Get-Date).AddSeconds(30))
    } catch {
        Write-Warning "Quit failed: $($_.Exception.Message)"
    }
    [void][Runtime.InteropServices.Marshal]::ReleaseComObject($script:App)
    $script:App = $null
    if (Test-CrashReported $script:IllustratorPid) {
        # It crashed: no use waiting for a quit.
        Stop-OwnIllustratorHard
        return
    }
    $process = Get-Process -Id $script:IllustratorPid -ErrorAction SilentlyContinue
    if ($process -and -not $process.WaitForExit(90000)) {
        Write-Warning 'Illustrator is still running 90 s after Quit; ending the copy this script started.'
        Stop-OwnIllustratorHard
        return
    }
    $script:IllustratorPid = 0
}

# Ends the copy this script started, after a hang. Never any other process.
function Stop-OwnIllustratorHard {
    if ($script:IllustratorPid -and (Test-CrashReported $script:IllustratorPid)) {
        Write-Host "Illustrator crashed; answering its error report with Don't send."
        [void](Close-CrashReport $script:IllustratorPid)
    }
    if ($script:IllustratorPid) {
        Stop-Process -Id $script:IllustratorPid -Force -ErrorAction SilentlyContinue
        $p = Get-Process -Id $script:IllustratorPid -ErrorAction SilentlyContinue
        if ($p) { [void]$p.WaitForExit(30000) }
    }
    $script:IllustratorPid = 0
    Close-Runspace
    if ($script:App) {
        try { [void][Runtime.InteropServices.Marshal]::ReleaseComObject($script:App) } catch { }
        $script:App = $null
    }
    # A killed start leaves the core's sentinel behind; clear it so the next
    # start is not in safe mode.
    $sentinel = Join-Path $env:APPDATA 'illustrator-powertoys\startup.sentinel'
    if (Test-Path $sentinel) { Remove-Item $sentinel }
    # And Data Recovery files of this run's scratch documents, which would
    # stop the next start at a recovery prompt. Only files written since the
    # run began.
    $recovery = Join-Path $script:HostSettings 'en_US\x64\DataRecovery'
    if (Test-Path $recovery) {
        Get-ChildItem $recovery -File -Recurse | Where-Object { $_.LastWriteTime -ge $script:RunStarted } | Remove-Item
    }
}

Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

public static class IptWindows {
    delegate bool EnumProc(IntPtr hwnd, IntPtr lParam);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc proc, IntPtr lParam);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumProc proc, IntPtr lParam);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr hwnd);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr hwnd, StringBuilder text, int max);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr hwnd, StringBuilder text, int max);

    static string Text(IntPtr h) { var b = new StringBuilder(512); GetWindowText(h, b, 512); return b.ToString(); }
    static string Class(IntPtr h) { var b = new StringBuilder(256); GetClassName(h, b, 256); return b.ToString(); }

    // Visible top-level windows of one process, each as "class | title | child texts".
    public static List<string> Describe(uint processId) {
        var found = new List<string>();
        EnumWindows((h, l) => {
            uint pid;
            GetWindowThreadProcessId(h, out pid);
            if (pid != processId || !IsWindowVisible(h)) return true;
            var texts = new List<string>();
            EnumChildWindows(h, (c, l2) => {
                var t = Text(c);
                if (t.Length > 0 && texts.Count < 12) texts.Add(t);
                return true;
            }, IntPtr.Zero);
            found.Add(Class(h) + " | " + Text(h) + " | " + string.Join(" / ", texts));
            return true;
        }, IntPtr.Zero);
        return found;
    }

    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr hwnd, out RECT rect);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr hwnd, IntPtr hdc, uint flags);
    [StructLayout(LayoutKind.Sequential)] struct RECT { public int Left, Top, Right, Bottom; }

    // Draws each visible dialog (#32770) of the process into a PNG, through
    // PrintWindow: the window's own content, never what is on screen around it.
    [DllImport("user32.dll")] static extern bool SetProcessDPIAware();

    public static List<string> CaptureDialogs(uint processId, string pathPrefix) {
        SetProcessDPIAware(); // real pixel sizes, not scaled ones
        var written = new List<string>();
        var dialogs = new List<IntPtr>();
        EnumWindows((h, l) => {
            uint pid;
            GetWindowThreadProcessId(h, out pid);
            if (pid == processId && IsWindowVisible(h) && Class(h) == "#32770") dialogs.Add(h);
            return true;
        }, IntPtr.Zero);
        for (int i = 0; i < dialogs.Count; i++) {
            RECT r;
            if (!GetWindowRect(dialogs[i], out r)) continue;
            int w = r.Right - r.Left, ht = r.Bottom - r.Top;
            if (w <= 0 || ht <= 0 || w > 4000 || ht > 4000) continue;
            using (var bmp = new System.Drawing.Bitmap(w, ht))
            using (var g = System.Drawing.Graphics.FromImage(bmp)) {
                var hdc = g.GetHdc();
                PrintWindow(dialogs[i], hdc, 2);
                g.ReleaseHdc(hdc);
                var path = pathPrefix + "-" + i + ".png";
                bmp.Save(path, System.Drawing.Imaging.ImageFormat.Png);
                written.Add(path);
            }
        }
        return written;
    }

    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr hwnd, uint msg, IntPtr w, IntPtr l);

    // Asks each visible dialog of the process to cancel, as its Cancel button
    // or the Esc key would (WM_COMMAND with IDCANCEL); with force, to close,
    // as its close box would (WM_CLOSE). Returns how many were asked.
    public static int CloseDialogs(uint processId, bool force) {
        int count = 0;
        EnumWindows((h, l) => {
            uint pid;
            GetWindowThreadProcessId(h, out pid);
            if (pid == processId && IsWindowVisible(h) && Class(h) == "#32770") {
                if (force) PostMessage(h, 0x0010 /* WM_CLOSE */, IntPtr.Zero, IntPtr.Zero);
                else PostMessage(h, 0x0111 /* WM_COMMAND */, new IntPtr(2) /* IDCANCEL */, IntPtr.Zero);
                count++;
            }
            return true;
        }, IntPtr.Zero);
        return count;
    }

    // Clicks the button with this exact text in the process's visible windows.
    public static bool ClickButton(uint processId, string text) {
        IntPtr button = IntPtr.Zero;
        EnumWindows((h, l) => {
            uint pid;
            GetWindowThreadProcessId(h, out pid);
            if (pid != processId || !IsWindowVisible(h)) return true;
            EnumChildWindows(h, (c, l2) => {
                if (button == IntPtr.Zero && Class(c) == "Button" && Text(c) == text) button = c;
                return true;
            }, IntPtr.Zero);
            return true;
        }, IntPtr.Zero);
        if (button == IntPtr.Zero) return false;
        PostMessage(button, 0x00F5 /* BM_CLICK */, IntPtr.Zero, IntPtr.Zero);
        return true;
    }
}
'@ -ReferencedAssemblies System.Drawing

# After a crash of our own Illustrator: answers its error report prompt with
# "Don't send". Nothing is sent; the person can still report crashes from
# their own sessions. Returns whether a prompt was answered.
function Close-CrashReport([int]$processId) {
    $reporters = @(Get-CimInstance Win32_Process -Filter "Name = 'WerFault.exe'" | Where-Object { $_.CommandLine -match "-p $processId(\s|$)" })
    $answered = $false
    foreach ($r in $reporters) {
        for ($try = 0; $try -lt 20 -and -not $answered; $try++) {
            $answered = [IptWindows]::ClickButton([uint32]$r.ProcessId, "Don't send")
            if (-not $answered) { Start-Sleep -Milliseconds 500 }
        }
    }
    return $answered
}

# Pictures of our Illustrator's open dialogs, for a hang's record.
function Save-OwnIllustratorDialogs([string]$name) {
    if (-not $script:IllustratorPid) { return @() }
    $dir = Join-Path $script:Out 'dialogs'
    if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
    $safe = $name -replace '[^A-Za-z0-9._-]', '_'
    return @([IptWindows]::CaptureDialogs([uint32]$script:IllustratorPid, (Join-Path $dir $safe)))
}

# What our Illustrator shows: its visible windows, for a hang's record.
function Get-OwnIllustratorWindows {
    if (-not $script:IllustratorPid) { return @() }
    return @([IptWindows]::Describe([uint32]$script:IllustratorPid))
}

# Running, with threads, and not crashing into an error report.
function Test-OwnIllustratorAlive {
    if (-not $script:IllustratorPid) { return $false }
    $p = Get-CimInstance Win32_Process -Filter "ProcessId = $($script:IllustratorPid)"
    return [bool]($p -and $p.ThreadCount -gt 0 -and -not (Test-CrashReported $script:IllustratorPid))
}

# Runs ExtendScript (with assert.jsx's ipt helpers) and returns its last value.
function Invoke-Jsx([string]$body, [int]$TimeoutSeconds = 120) {
    $text = $script:Assert + "`n" + $body
    return Invoke-Retrying { $script:App.DoJavaScript($text) } ((Get-Date).AddSeconds($TimeoutSeconds))
}

# Calls a bridge method; returns the result, or throws with the core's error.
function Invoke-Core([string]$method, $params = @{}, [int]$TimeoutSeconds = 120) {
    $json = $params | ConvertTo-Json -Compress -Depth 20
    $raw = Invoke-Jsx "ipt.stringify(ipt.request('$method', $json))" $TimeoutSeconds
    $reply = $raw | ConvertFrom-Json
    if (-not $reply.ok) { throw "$method failed: $($reply.error.code) $($reply.error.message)" }
    return $reply.result
}

function Wait-Cep([int]$TimeoutSeconds = 120) {
    $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
    while ((Get-Date) -lt $deadline) {
        if ((Invoke-Core 'test.state').bridge.listening) { return $true }
        Start-Sleep -Seconds 1
    }
    return $false
}

# Runs ExtendScript with a watchdog, on a second COM connection to the same
# (our own) Illustrator, so a hung call can be abandoned. When the time is
# up and a dialog is showing, the dialog is pictured (named after
# -DialogName), closed, and the call given a few more seconds: state
# 'dialog'. Returns @{ state = 'ok' | 'error' | 'dialog' | 'hang' | 'crash';
# value; ms; detail; windows; dialogs }.
function Invoke-JsxWatched([string]$body, [int]$Seconds = 5, [string]$DialogName = 'dialog') {
    if (-not $script:Runspace) {
        $script:Runspace = [runspacefactory]::CreateRunspace()
        # One thread for every call: the COM object belongs to the thread
        # that made it.
        $script:Runspace.ApartmentState = 'STA'
        $script:Runspace.ThreadOptions = 'ReuseThread'
        $script:Runspace.Open()
        $init = [powershell]::Create()
        $init.Runspace = $script:Runspace
        [void]$init.AddScript("`$global:IptApp = New-Object -ComObject '$($script:ProgId)'").Invoke()
        $init.Dispose()
    }
    $ps = [powershell]::Create()
    $ps.Runspace = $script:Runspace
    [void]$ps.AddScript('param($s) $global:IptApp.DoJavaScript($s)').AddArgument($script:Assert + "`n" + $body)
    $watch = [Diagnostics.Stopwatch]::StartNew()
    $handle = $ps.BeginInvoke()
    $dialog = $null
    if (-not $handle.AsyncWaitHandle.WaitOne($Seconds * 1000)) {
        if (-not (Test-OwnIllustratorAlive)) { return @{ state = 'crash'; ms = $watch.Elapsed.TotalMilliseconds; detail = "gone within $Seconds s" } }
        $windows = Get-OwnIllustratorWindows
        $pictures = @(Save-OwnIllustratorDialogs $DialogName | ForEach-Object { Split-Path -Leaf $_ })
        if ($pictures.Count -eq 0) {
            # No dialog: maybe only slow. One more wait, then a dialog check again.
            if ($handle.AsyncWaitHandle.WaitOne($Seconds * 1000)) {
                $dialog = @{ slow = $true; detail = "answered after more than $Seconds s" }
            } else {
                $windows = Get-OwnIllustratorWindows
                $pictures = @(Save-OwnIllustratorDialogs $DialogName | ForEach-Object { Split-Path -Leaf $_ })
            }
        }
        if (-not $dialog) {
            # Cancel first; close only if a dialog is still up after that.
            $closed = [IptWindows]::CloseDialogs([uint32]$script:IllustratorPid, $false)
            $how = 'cancelled'
            if ($closed -gt 0 -and -not $handle.AsyncWaitHandle.WaitOne(2500)) {
                if (-not (Test-OwnIllustratorAlive)) { return @{ state = 'crash'; ms = $watch.Elapsed.TotalMilliseconds; detail = "crashed after its dialog was cancelled"; windows = $windows; dialogs = $pictures } }
                $closed = [IptWindows]::CloseDialogs([uint32]$script:IllustratorPid, $true)
                $how = 'closed'
            }
            if ($closed -eq 0 -or -not $handle.AsyncWaitHandle.WaitOne(5000)) {
                $state = if (Test-OwnIllustratorAlive) { 'hang' } else { 'crash' }
                return @{ state = $state; ms = $watch.Elapsed.TotalMilliseconds; detail = "no answer in $Seconds s"; windows = $windows; dialogs = $pictures }
            }
            $dialog = @{ windows = $windows; dialogs = $pictures; detail = "a dialog was open after $Seconds s; $how" }
        }
    }
    $ms = $watch.Elapsed.TotalMilliseconds
    try {
        $value = $ps.EndInvoke($handle)
        if ($ps.HadErrors) {
            $message = ($ps.Streams.Error | Select-Object -First 1 | ForEach-Object { $_.Exception.Message })
            $state = if (Test-OwnIllustratorAlive) { 'error' } else { 'crash' }
            return @{ state = $state; ms = $ms; detail = "$message" }
        }
        if ($dialog -and $dialog.slow) { return @{ state = 'ok'; ms = $ms; value = ($value | Select-Object -First 1); detail = $dialog.detail } }
        if ($dialog) { return @{ state = 'dialog'; ms = $ms; value = ($value | Select-Object -First 1) } + $dialog }
        return @{ state = 'ok'; ms = $ms; value = ($value | Select-Object -First 1) }
    } catch {
        $state = if (Test-OwnIllustratorAlive) { 'error' } else { 'crash' }
        return @{ state = $state; ms = $ms; detail = $_.Exception.Message }
    } finally {
        $ps.Dispose()
    }
}

# --- A driver's run -----------------------------------------------------------

# Before a driver starts Illustrator: refuses if one is open, and copies
# Illustrator's settings folder.
function Enter-SpikeRun([string]$name) {
    Assert-IllustratorClosed
    [void](Backup-HostSettings $name)
}

# After the driver's Illustrator has quit: puts the settings folder back and
# records which files the run had changed.
function Exit-SpikeRun([string]$name) {
    $changed = Restore-HostSettings $name
    Write-JsonFile (Join-Path $script:Out "$name-host-settings.json") @{ restored = @($changed) }
    Write-Host "${name}: put back $(@($changed).Count) changed file(s) in Illustrator's settings folder."
}

# --- Illustrator's own settings ---------------------------------------------

function Backup-HostSettings([string]$name) {
    $target = Join-Path $script:Out "host-settings-$name-before"
    if (Test-Path $target) { Remove-Item -Recurse -Force $target }
    Copy-Item -Recurse $script:HostSettings $target
    return $target
}

# Puts back every file that changed, keeps the changed copies, and moves
# files the run created into the "after" folder. Illustrator must be closed.
function Restore-HostSettings([string]$name) {
    # A copy that was just ended can take a moment to go.
    $deadline = (Get-Date).AddSeconds(60)
    while ((Get-RunningIllustrator) -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 500 }
    Assert-IllustratorClosed
    $before = Join-Path $script:Out "host-settings-$name-before"
    $after = Join-Path $script:Out "host-settings-$name-after"
    if (-not (Test-Path -LiteralPath $before)) { throw "No backup at $before." }
    if (Test-Path -LiteralPath $after) { Remove-Item -LiteralPath $after -Recurse -Force }
    $changed = @()
    $root = (Resolve-Path -LiteralPath $script:HostSettings).Path
    # Literal paths throughout: Data Recovery names such as
    # "Untitled-1 [Recovered].ai" would otherwise be read as wildcards.
    foreach ($file in Get-ChildItem -LiteralPath $root -Recurse -File -Force) {
        $relative = $file.FullName.Substring($root.Length).TrimStart('\')
        $saved = Join-Path $before $relative
        $keep = Join-Path $after $relative
        $had = Test-Path -LiteralPath $saved
        $same = $had -and ((Get-FileHash -LiteralPath $saved).Hash -eq (Get-FileHash -LiteralPath $file.FullName).Hash)
        if ($same) { continue }
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $keep) | Out-Null
        if ($had) {
            Copy-Item -LiteralPath $file.FullName -Destination $keep
            Copy-Item -LiteralPath $saved -Destination $file.FullName -Force
        } else {
            Move-Item -LiteralPath $file.FullName -Destination $keep
        }
        $changed += $relative
    }
    foreach ($file in Get-ChildItem -LiteralPath $before -Recurse -File -Force) {
        $relative = $file.FullName.Substring($before.Length).TrimStart('\')
        $live = Join-Path $root $relative
        if (-not (Test-Path -LiteralPath $live)) {
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $live) | Out-Null
            Copy-Item -LiteralPath $file.FullName -Destination $live
            $changed += "$relative (restored)"
        }
    }
    # Folders the run made, now empty (Data Recovery makes one per document).
    $folders = Get-ChildItem -LiteralPath $root -Recurse -Directory -Force | Sort-Object { $_.FullName.Length } -Descending
    foreach ($dir in $folders) {
        $relative = $dir.FullName.Substring($root.Length).TrimStart('\')
        if (-not (Test-Path -LiteralPath (Join-Path $before $relative)) -and -not (Get-ChildItem -LiteralPath $dir.FullName -Force)) {
            Remove-Item -LiteralPath $dir.FullName
            $changed += "$relative\ (empty folder removed)"
        }
    }
    return $changed
}
