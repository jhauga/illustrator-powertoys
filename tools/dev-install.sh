#!/usr/bin/env bash
# Installs a local build on macOS: the plug-in into Illustrator's Plug-ins
# folder, and, unless --skip-ui, the ui folder linked into the per-user CEP
# extensions folder with CSXS 12 PlayerDebugMode on. --uninstall removes the
# plug-in and the link. Refuses to run while Illustrator is open. The
# Plug-ins folder usually needs sudo; the CEP link is made for the user who
# runs this (SUDO_USER when run with sudo).
#
#   tools/dev-install.sh [--version 2026|2027] [--configuration Release|Debug] [--skip-ui] [--uninstall]

set -euo pipefail

version=2026
configuration=Release
preset=mac-universal
uninstall=0
skip_ui=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --version) version="$2"; shift 2 ;;
        --configuration) configuration="$2"; shift 2 ;;
        --preset) preset="$2"; shift 2 ;;
        --uninstall) uninstall=1; shift ;;
        --skip-ui) skip_ui=1; shift ;;
        -h|--help) sed -n '2,7p' "$0"; exit 0 ;;
        *) echo "dev-install: unknown option $1" >&2; exit 2 ;;
    esac
done

repo="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
app_dir="/Applications/Adobe Illustrator ${version}"
target_dir="${app_dir}/Plug-ins/illustrator-powertoys"
target="${target_dir}/IllustratorPowerToys.aip"
user="${SUDO_USER:-$(id -un)}"
user_home="$(eval echo "~${user}")"
cep_link="${user_home}/Library/Application Support/Adobe/CEP/extensions/com.illustratorpowertoys"

if pgrep -xq "Adobe Illustrator"; then
    echo "dev-install: Illustrator is running. Quit it, then run this again." >&2
    exit 2
fi

if [[ ! -d "$app_dir" ]]; then
    echo "dev-install: ${app_dir} was not found." >&2
    exit 2
fi

if [[ $uninstall -eq 1 ]]; then
    if [[ -e "$target" ]]; then
        rm -rf "$target"
        echo "Removed ${target}"
    fi
    if [[ -L "$cep_link" ]]; then
        rm "$cep_link"
        echo "Removed the CEP link ${cep_link}"
    fi
    exit 0
fi

source_bundle="${repo}/build/${preset}/${configuration}/IllustratorPowerToys.aip"
if [[ ! -d "$source_bundle" ]]; then
    echo "dev-install: no build at ${source_bundle}." >&2
    echo "Build first: cmake --build --preset ${preset}-$(echo "$configuration" | tr '[:upper:]' '[:lower:]')" >&2
    exit 2
fi

mkdir -p "$target_dir"
rm -rf "$target"
ditto "$source_bundle" "$target"
# Illustrator does not load a quarantined, unnotarized plug-in.
xattr -dr com.apple.quarantine "$target" 2>/dev/null || true

echo "Installed ${target}"

[[ $skip_ui -eq 1 ]] && exit 0

node "${repo}/tools/gen-manifest.mjs" --out ui
if [[ -e "$cep_link" && ! -L "$cep_link" ]]; then
    echo "dev-install: ${cep_link} is an installed copy, not a development link. Uninstall it first." >&2
    exit 2
fi
sudo -u "$user" mkdir -p "$(dirname "$cep_link")"
sudo -u "$user" ln -sfn "${repo}/ui" "$cep_link"
echo "Linked ${cep_link} -> ${repo}/ui"
# CEP loads unsigned extensions only in debug mode (CSXS 12 is Illustrator 2026's CEP).
sudo -u "$user" defaults write com.adobe.CSXS.12 PlayerDebugMode 1
echo "Set com.adobe.CSXS.12 PlayerDebugMode = 1"
