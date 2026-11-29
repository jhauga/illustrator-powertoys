<#
.SYNOPSIS
    Installs a local build: the plug-in and the CEP windows.

.DESCRIPTION
    Copies build\<Preset>\<Configuration>\IllustratorPowerToys.aip into
    <Illustrator>\Plug-ins\illustrator-powertoys\. Then, unless -SkipUi,
    writes ui\CSXS\manifest.xml, links the ui folder into the per-user CEP
    extensions folder as com.illustratorpowertoys, and sets CSXS 12
    PlayerDebugMode so CEP loads the unsigned development copy. -Uninstall
    removes the plug-in and the link (debug mode stays on). Refuses to run
    while any Illustrator is open, since a loaded plug-in file is locked and a
    half-replaced one can crash the next start.

    The Plug-ins folder is under Program Files. Either run this from an
    elevated prompt, or create the illustrator-powertoys folder once with
    write access for your account (the error message shows how).

.EXAMPLE
    .\tools\dev-install.ps1
    .\tools\dev-install.ps1 -Version 2027 -Configuration Debug
    .\tools\dev-install.ps1 -Uninstall
#>
[CmdletBinding()]
param(
    [ValidateSet('2026', '2027')]
    [string]$Version = '2026',

    [ValidateSet('Release', 'Debug')]
    [string]$Configuration = 'Release',

    [string]$Preset = 'win-x64',

    [switch]$SkipUi,

    # Also the spike probes' CEP windows, for a build made with IPT_SPIKES.
    [switch]$Spikes,

    [switch]$Uninstall
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot

function Find-Illustrator([string]$year) {
    $keys = 'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall',
            'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall'
    foreach ($key in $keys) {
        foreach ($entry in (Get-ChildItem $key -ErrorAction SilentlyContinue)) {
            if ($entry.PSChildName -notlike 'ILST_*') { continue }
            $props = Get-ItemProperty $entry.PSPath
            if ($props.DisplayName -eq "Adobe Illustrator $year" -and $props.InstallLocation) {
                return $props.InstallLocation.TrimEnd('\')
            }
        }
    }
    $fallback = Join-Path $env:ProgramFiles "Adobe\Adobe Illustrator $year"
    if (Test-Path $fallback) { return $fallback }
    return $null
}

$running = Get-Process -Name Illustrator -ErrorAction SilentlyContinue
if ($running) {
    Write-Error "Illustrator is running (process $($running.Id -join ', ')). Quit it, then run this again."
    exit 2
}

$install = Find-Illustrator $Version
if (-not $install) {
    Write-Error "Adobe Illustrator $Version was not found."
    exit 2
}

$targetDir = Join-Path $install 'Plug-ins\illustrator-powertoys'
$target = Join-Path $targetDir 'IllustratorPowerToys.aip'
$cepLink = Join-Path $env:APPDATA 'Adobe\CEP\extensions\com.illustratorpowertoys'

function Test-Link([string]$path) {
    $item = Get-Item -LiteralPath $path -Force -ErrorAction SilentlyContinue
    return $item -and ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)
}

# Deletes the link itself, never the folder it points to.
function Remove-Link([string]$path) {
    [IO.Directory]::Delete($path, $false)
}

if ($Uninstall) {
    foreach ($file in @($target, (Join-Path $targetDir 'IllustratorPowerToys.pdb'))) {
        if (Test-Path $file) { Remove-Item $file -Force; Write-Output "Removed $file" }
    }
    if (Test-Link $cepLink) { Remove-Link $cepLink; Write-Output "Removed the CEP link $cepLink" }
    exit 0
}

$source = Join-Path $repo "build\$Preset\$Configuration\IllustratorPowerToys.aip"
if (-not (Test-Path $source)) {
    Write-Error "No build at $source. Build first: cmake --build --preset $Preset-$($Configuration.ToLower())"
    exit 2
}

if (-not (Test-Path $targetDir)) {
    try {
        New-Item -ItemType Directory -Path $targetDir -ErrorAction Stop | Out-Null
    } catch {
        Write-Error ("Cannot create $targetDir without administrator rights. Either run this from an " +
            "elevated prompt, or create the folder once with write access for your account, from an " +
            "elevated PowerShell:`n" +
            "  New-Item -ItemType Directory -Force `"$targetDir`"`n" +
            "  icacls `"$targetDir`" /grant `"`${env:USERNAME}:(OI)(CI)M`"")
        exit 2
    }
}

try {
    Copy-Item $source $target -Force -ErrorAction Stop
    $pdb = [IO.Path]::ChangeExtension($source, '.pdb')
    if (Test-Path $pdb) { Copy-Item $pdb $targetDir -Force -ErrorAction Stop }
} catch {
    Write-Error "Cannot write to $targetDir ($($_.Exception.Message)). Run from an elevated prompt, or grant your account write access to that folder."
    exit 2
}

$info = Get-Item $target
Write-Output "Installed $($info.FullName) ($([math]::Round($info.Length / 1KB)) KB, built $($info.LastWriteTime))"

if ($SkipUi) { exit 0 }

$node = Get-Command node -ErrorAction SilentlyContinue
if (-not $node) {
    Write-Error 'Node is needed to write the CEP manifest (node tools/gen-manifest.mjs).'
    exit 2
}
$manifestArgs = @('--out', 'ui')
if ($Spikes) { $manifestArgs += '--spikes' }
& $node.Source (Join-Path $repo 'tools\gen-manifest.mjs') @manifestArgs
if ($LASTEXITCODE -ne 0) { exit 2 }

$ui = Join-Path $repo 'ui'
if (Test-Path -LiteralPath $cepLink) {
    if (-not (Test-Link $cepLink)) {
        Write-Error "$cepLink is an installed copy, not a development link. Uninstall that copy first."
        exit 2
    }
    Remove-Link $cepLink
}
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $cepLink) | Out-Null
New-Item -ItemType Junction -Path $cepLink -Target $ui | Out-Null
Write-Output "Linked $cepLink -> $ui"

# CEP loads unsigned extensions only in debug mode (CSXS 12 is Illustrator 2026's CEP).
$csxs = 'HKCU:\Software\Adobe\CSXS.12'
# Created only when missing: New-Item -Force would replace the key and its values.
if (-not (Test-Path $csxs)) { New-Item -Path $csxs | Out-Null }
Set-ItemProperty -Path $csxs -Name PlayerDebugMode -Value '1' -Type String
Write-Output "Set $csxs PlayerDebugMode = 1"
