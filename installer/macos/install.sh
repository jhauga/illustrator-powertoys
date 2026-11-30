#!/bin/bash
# Installs Illustrator PowerToys from this unzipped folder: the plug-in into
# each Illustrator 2026 and 2027 found (or the ones named with --version),
# and the CEP extension into your own CEP extensions folder. It clears the
# quarantine flag first, since Illustrator does not load a quarantined,
# unnotarized plug-in, and asks for an administrator's password when a
# Plug-ins folder needs one. uninstall.sh removes it again.
#
#   bash install.sh [--version 2026] [--version 2027]

set -u

tested="2026 2027"
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
plugin="$here/Plug-ins/illustrator-powertoys/IllustratorPowerToys.aip"
extension="$here/CEP/com.illustratorpowertoys"
cep="$HOME/Library/Application Support/Adobe/CEP/extensions"

years=""
while [ $# -gt 0 ]; do
  case "$1" in
    --version)
      case "${2:-}" in
        20[0-9][0-9]) years="$years $2" ;;
        *) echo "install.sh: --version takes a year, such as 2027" >&2; exit 2 ;;
      esac
      shift 2
      ;;
    -h|--help) sed -n '2,9p' "$0"; exit 0 ;;
    *) echo "install.sh: unknown option $1" >&2; exit 2 ;;
  esac
done

if [ "$(id -u)" -eq 0 ]; then
  echo "Run this without sudo: it asks for the password when it needs it, and the extension goes into your own folder." >&2
  exit 1
fi
if [ ! -d "$plugin" ] || [ ! -d "$extension" ]; then
  echo "Run this from the unzipped illustrator-powertoys folder: $plugin was not found." >&2
  exit 1
fi
if pgrep -xq "Adobe Illustrator"; then
  echo "Illustrator is running. Quit it, then run this again." >&2
  exit 1
fi
if pkgutil --pkgs 2>/dev/null | grep -qx com.illustratorpowertoys.pkg; then
  echo "The installer package installed Illustrator PowerToys. Use the package or this zip, not both: run uninstall.sh first to switch." >&2
  exit 1
fi

is_tested() {
  case " $tested " in *" $1 "*) return 0 ;; esac
  return 1
}

if [ -z "$years" ]; then
  for year in $tested; do
    [ -d "/Applications/Adobe Illustrator $year/Plug-ins" ] && years="$years $year"
  done
  for app in /Applications/Adobe\ Illustrator\ 20*; do
    year="${app##* }"
    if [ -d "$app/Plug-ins" ] && [ "$year" -gt 2026 ] 2>/dev/null && ! is_tested "$year"; then
      echo "Also found Adobe Illustrator $year, which has not been tested with PowerToys: add it with --version $year."
    fi
  done
  if [ -z "$years" ]; then
    echo "No Adobe Illustrator 2026 or 2027 was found in /Applications." >&2
    exit 1
  fi
fi

xattr -dr com.apple.quarantine "$here" 2>/dev/null || true

failed=0
for year in $years; do
  app="/Applications/Adobe Illustrator $year"
  if [ "$year" -lt 2026 ]; then
    echo "Illustrator PowerToys needs Illustrator 2026 or later; $year is left out." >&2
    failed=1
    continue
  fi
  if [ ! -d "$app/Plug-ins" ]; then
    echo "$app was not found." >&2
    failed=1
    continue
  fi
  is_tested "$year" || echo "Adobe Illustrator $year has not been tested with Illustrator PowerToys."
  dir="$app/Plug-ins/illustrator-powertoys"
  # Through sudo, which asks for the password once, when the folder needs it.
  sudo=""
  if [ ! -w "$app/Plug-ins" ] || { [ -e "$dir" ] && [ ! -w "$dir" ]; }; then sudo="sudo"; fi
  if $sudo rm -rf "$dir" && $sudo mkdir -p "$dir" && $sudo ditto "$plugin" "$dir/IllustratorPowerToys.aip"; then
    echo "Installed into Adobe Illustrator $year ($dir)"
  else
    echo "Could not install into $dir." >&2
    failed=1
  fi
done
if [ "$failed" -ne 0 ]; then
  echo "The plug-in was not installed everywhere asked; the extension is left as it was." >&2
  exit 1
fi

target="$cep/com.illustratorpowertoys"
mkdir -p "$cep"
rm -rf "$target" # a development link is removed, never the folder it points to
ditto "$extension" "$target"
echo "Installed the extension into $target"
echo "Done. Start Illustrator: PowerToys Settings is in Illustrator > Settings."
