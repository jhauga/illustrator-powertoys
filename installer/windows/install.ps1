<#
.SYNOPSIS
    Installs Illustrator PowerToys from this folder, or removes it.

.DESCRIPTION
    Copies Plug-ins\illustrator-powertoys\IllustratorPowerToys.aip into the
    Plug-ins folder of each Illustrator chosen, and CEP\com.illustratorpowertoys
    into your own CEP extensions folder (%APPDATA%\Adobe\CEP\extensions).
    Without -Version it installs into every Illustrator 2026 and 2027 found.
    Windows asks for administrator permission once when a Plug-ins folder
    needs it; the CEP extension is always copied as you.

    -Uninstall removes the plug-in from every Illustrator and the CEP
    extension, then asks whether to remove your settings and logs too.

    It refuses to run while Illustrator is open, and when the setup program
    installed PowerToys: use one or the other.

.EXAMPLE
    .\install.ps1
    .\install.ps1 -Version 2027
    .\install.ps1 -Uninstall
#>
[CmdletBinding()]
param(
    # Illustrator versions by year, such as 2027 or 2026,2027 (one string
    # when it comes through install.cmd). Default: every tested one found.
    [ValidatePattern('^20\d\d(,20\d\d)*$')]
    [string[]]$Version,

    [switch]$Uninstall,

    # With -Uninstall: remove, or keep, the settings and logs without asking.
    [switch]$RemoveSettings,
    [switch]$KeepSettings,

    # Set when this script runs itself as administrator: the years whose
    # Plug-ins folders it writes or empties, and a file for its report.
    [string]$Elevated,
    [string]$Report
)

$ErrorActionPreference = 'Stop'

$Tested = @('2026', '2027')
$PluginFolder = 'illustrator-powertoys'
$PluginFile = 'IllustratorPowerToys.aip'
$CepId = 'com.illustratorpowertoys'
$SetupKey = '{6F2C4E1A-9B3D-4C8E-A5F7-2D1B0E9C8A41}_is1' # the setup program's AppId
$UninstallKeys = 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall',
                 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall'

$pluginSource = Join-Path $PSScriptRoot "Plug-ins\$PluginFolder\$PluginFile"
$cepSource = Join-Path $PSScriptRoot "CEP\$CepId"
$cepTarget = Join-Path $env:APPDATA "Adobe\CEP\extensions\$CepId"

function Stop-Script([string]$message) {
    Write-Host $message -ForegroundColor Red
    exit 1
}

# Every Illustrator 20xx with a Plug-ins folder, by year, oldest first:
# Illustrator's own uninstall entries (ILST_...) name each one and where it
# is, and the usual folders are looked in too.
function Find-Illustrators {
    $found = @{}
    foreach ($key in $UninstallKeys) {
        foreach ($entry in (Get-ChildItem $key -ErrorAction SilentlyContinue)) {
            if ($entry.PSChildName -notlike 'ILST_*') { continue }
            $props = Get-ItemProperty $entry.PSPath -ErrorAction SilentlyContinue
            if (-not $props -or -not $props.InstallLocation -or $props.DisplayName -notmatch '^Adobe Illustrator (20\d\d)$') { continue }
            $dir = $props.InstallLocation.TrimEnd('\')
            if (-not $found.ContainsKey($Matches[1]) -and (Test-Path -LiteralPath (Join-Path $dir 'Plug-ins'))) {
                $found[$Matches[1]] = $dir
            }
        }
    }
    foreach ($dir in (Get-ChildItem (Join-Path $env:ProgramFiles 'Adobe') -Directory -ErrorAction SilentlyContinue)) {
        if ($dir.Name -notmatch '^Adobe Illustrator (20\d\d)$' -or $found.ContainsKey($Matches[1])) { continue }
        if (Test-Path -LiteralPath (Join-Path $dir.FullName 'Plug-ins')) { $found[$Matches[1]] = $dir.FullName }
    }
    $sorted = [ordered]@{}
    foreach ($year in ($found.Keys | Sort-Object)) { $sorted[$year] = $found[$year] }
    return $sorted
}

function Get-PluginDir([string]$illustrator) {
    return Join-Path $illustrator "Plug-ins\$PluginFolder"
}

# Deletes a folder; for a link (as tools\dev-install.ps1 makes), only the
# link, never the folder it points to.
function Remove-Folder([string]$path) {
    $item = Get-Item -LiteralPath $path -Force -ErrorAction SilentlyContinue
    if (-not $item) { return $false }
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { [IO.Directory]::Delete($path, $false) }
    else { Remove-Item -LiteralPath $path -Recurse -Force }
    return $true
}

function Install-Plugin([string]$illustrator) {
    $dir = Get-PluginDir $illustrator
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    Copy-Item -LiteralPath $pluginSource -Destination (Join-Path $dir $PluginFile) -Force
}

function Test-Denied($record) {
    return $record.Exception -is [UnauthorizedAccessException] -or
        $record.Exception.InnerException -is [UnauthorizedAccessException] -or
        $record.CategoryInfo.Category -eq 'PermissionDenied'
}

# Runs this script again as administrator for the Plug-ins folders of these
# years, and shows what it reports. False when that did not work, or the
# person chose No at Windows' prompt.
function Invoke-Elevated([string[]]$years) {
    $reportFile = [IO.Path]::GetTempFileName()
    $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"",
                 '-Elevated', ($years -join ','), '-Report', "`"$reportFile`"")
    if ($Uninstall) { $argList += '-Uninstall' }
    Write-Host 'Windows asks for administrator permission for the Plug-ins folder: choose Yes.'
    try {
        $process = Start-Process -FilePath (Join-Path $PSHOME 'powershell.exe') -ArgumentList ($argList -join ' ') `
            -Verb RunAs -WindowStyle Hidden -Wait -PassThru
    } catch {
        Remove-Item -LiteralPath $reportFile -Force -ErrorAction SilentlyContinue
        Write-Host 'Administrator permission was not given.' -ForegroundColor Red
        return $false
    }
    Get-Content -LiteralPath $reportFile -ErrorAction SilentlyContinue | ForEach-Object { Write-Host $_ }
    Remove-Item -LiteralPath $reportFile -Force -ErrorAction SilentlyContinue
    return $process.ExitCode -eq 0
}

# --- As administrator: only the Plug-ins folders -----------------------------

if ($Elevated) {
    $lines = @()
    $ok = $true
    $all = Find-Illustrators
    foreach ($year in ($Elevated -split ',')) {
        if (-not $all.Contains($year)) {
            $lines += "Adobe Illustrator $year was not found."
            $ok = $false
            continue
        }
        $dir = Get-PluginDir $all[$year]
        try {
            if ($Uninstall) {
                if (Remove-Folder $dir) { $lines += "Removed $dir" }
            } else {
                Install-Plugin $all[$year]
                $lines += "Installed into Adobe Illustrator $year ($dir)"
            }
        } catch {
            $lines += "Could not change ${dir}: $($_.Exception.Message)"
            $ok = $false
        }
    }
    if ($Report) { Set-Content -LiteralPath $Report -Value $lines -Encoding UTF8 }
    if ($ok) { exit 0 } else { exit 1 }
}

# --- As the person -----------------------------------------------------------

if (Get-Process -Name Illustrator -ErrorAction SilentlyContinue) {
    Stop-Script 'Illustrator is running. Quit it, then run this again.'
}
foreach ($key in $UninstallKeys) {
    if (Test-Path -LiteralPath "$key\$SetupKey") {
        Stop-Script ('The setup program installed Illustrator PowerToys. Remove it in Settings > Apps > Installed apps, ' +
            'or keep using it: use the setup program or this folder, not both.')
    }
}

$all = Find-Illustrators
$needAdmin = @()

if ($Uninstall) {
    foreach ($year in $all.Keys) {
        $dir = Get-PluginDir $all[$year]
        try {
            if (Remove-Folder $dir) { Write-Host "Removed $dir" }
        } catch {
            if (Test-Denied $_) { $needAdmin += $year } else { Stop-Script "Could not remove ${dir}: $($_.Exception.Message)" }
        }
    }
    $failed = $needAdmin -and -not (Invoke-Elevated $needAdmin)
    if (Remove-Folder $cepTarget) { Write-Host "Removed $cepTarget" }

    $settings = Join-Path $env:APPDATA 'illustrator-powertoys'
    $logs = Join-Path $env:LOCALAPPDATA 'illustrator-powertoys'
    if ((Test-Path -LiteralPath $settings) -or (Test-Path -LiteralPath $logs)) {
        $remove = [bool]$RemoveSettings
        if (-not $RemoveSettings -and -not $KeepSettings) {
            try { $remove = (Read-Host 'Also remove your PowerToys settings and logs? [y/N]') -match '^[yY]' } catch { $remove = $false }
        }
        if ($remove) {
            [void](Remove-Folder $settings)
            [void](Remove-Folder $logs)
            Write-Host 'Settings and logs removed.'
        } else {
            Write-Host 'Settings and logs kept.'
        }
    }
    if ($failed) { Stop-Script 'Illustrator PowerToys is not fully removed: the plug-in is still in a Plug-ins folder above.' }
    Write-Host 'Illustrator PowerToys is removed.' -ForegroundColor Green
    exit 0
}

if (-not (Test-Path -LiteralPath $pluginSource) -or -not (Test-Path -LiteralPath $cepSource)) {
    Stop-Script "Run this from the extracted illustrator-powertoys folder: $pluginSource was not found."
}

if ($Version) {
    $chosen = @()
    foreach ($year in ($Version | ForEach-Object { $_ -split ',' } | Sort-Object -Unique)) {
        if ([int]$year -lt 2026) { Stop-Script 'Illustrator PowerToys needs Illustrator 2026 or later.' }
        if (-not $all.Contains($year)) { Stop-Script "Adobe Illustrator $year was not found." }
        if ($Tested -notcontains $year) { Write-Warning "Adobe Illustrator $year has not been tested with Illustrator PowerToys." }
        $chosen += $year
    }
} else {
    $chosen = @($Tested | Where-Object { $all.Contains($_) })
    if (-not $chosen) { Stop-Script 'No Adobe Illustrator 2026 or 2027 was found.' }
    foreach ($year in $all.Keys) {
        if ([int]$year -gt 2026 -and $Tested -notcontains $year) {
            Write-Host "Also found Adobe Illustrator $year, which has not been tested with PowerToys: add it with -Version $year."
        }
    }
}

# A downloaded zip marks every file it holds as from the internet; Illustrator
# and CEP need them unmarked.
Get-ChildItem -LiteralPath $PSScriptRoot -Recurse -File | Unblock-File

foreach ($year in $chosen) {
    try {
        Install-Plugin $all[$year]
        Write-Host "Installed into Adobe Illustrator $year ($(Get-PluginDir $all[$year]))"
    } catch {
        if (Test-Denied $_) { $needAdmin += $year } else { Stop-Script "Could not install into Adobe Illustrator ${year}: $($_.Exception.Message)" }
    }
}
if ($needAdmin -and -not (Invoke-Elevated $needAdmin)) {
    Stop-Script ("The plug-in was not copied into Adobe Illustrator $($needAdmin -join ', '), and the extension was not " +
        'installed. Run this again and choose Yes when Windows asks.')
}

[void](Remove-Folder $cepTarget)
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $cepTarget) | Out-Null
Copy-Item -LiteralPath $cepSource -Destination $cepTarget -Recurse
Write-Host "Installed the extension into $cepTarget"
Write-Host 'Done. Start Illustrator: PowerToys Settings is in Edit > Preferences.' -ForegroundColor Green
exit 0
