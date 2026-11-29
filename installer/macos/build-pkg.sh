#!/bin/bash
# Builds the macOS installer package from a staged build, on a Mac with
# Xcode's command line tools. tools/package.mjs runs it:
#
#   installer/macos/build-pkg.sh <dist/stage/macos/illustrator-powertoys> <version> <out.pkg>
#
# The package puts the plug-in, uninstall.sh and the license in
# /Library/Application Support/illustrator-powertoys, and the CEP extension in
# /Library/Application Support/Adobe/CEP/extensions; its postinstall script
# copies the plug-in into each supported Illustrator. With
# IPT_INSTALLER_IDENTITY set ("Developer ID Installer: <Name> (<TEAMID>)") the
# package is signed; notarizing it is a separate step.

set -euo pipefail

if [ $# -ne 3 ]; then
  echo "usage: $0 <staged folder> <version> <out.pkg>" >&2
  exit 2
fi
here="$(cd "$(dirname "$0")" && pwd)"
stage="$1"
version="$2"
out="$3"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
root="$work/root"
payload="$root/Library/Application Support/illustrator-powertoys"
cep="$root/Library/Application Support/Adobe/CEP/extensions"
mkdir -p "$payload" "$cep" "$work/packages" "$work/resources"

ditto "$stage/Plug-ins/illustrator-powertoys/IllustratorPowerToys.aip" "$payload/IllustratorPowerToys.aip"
cp "$here/uninstall.sh" "$payload/uninstall.sh"
chmod 755 "$payload/uninstall.sh"
cp "$stage/LICENSE.txt" "$payload/LICENSE.txt"
ditto "$stage/CEP/com.illustratorpowertoys" "$cep/com.illustratorpowertoys"

# The plug-in is a bundle; left relocatable, the installer would follow an
# older copy elsewhere on the disk instead of writing where it belongs.
pkgbuild --analyze --root "$root" "$work/components.plist"
i=0
while plutil -extract "$i" xml1 -o /dev/null "$work/components.plist" 2>/dev/null; do
  plutil -replace "$i.BundleIsRelocatable" -bool NO "$work/components.plist"
  i=$((i + 1))
done

chmod 755 "$here/scripts/preinstall" "$here/scripts/postinstall"
pkgbuild --root "$root" --component-plist "$work/components.plist" --scripts "$here/scripts" \
  --identifier com.illustratorpowertoys.pkg --version "${version%%-*}" --install-location / \
  "$work/packages/component.pkg"

cp "$stage/LICENSE.txt" "$work/resources/LICENSE.txt"
sed "s/{{version}}/$version/g" "$here/distribution.xml" > "$work/distribution.xml"
sign=()
if [ -n "${IPT_INSTALLER_IDENTITY:-}" ]; then sign=(--sign "$IPT_INSTALLER_IDENTITY"); fi
productbuild --distribution "$work/distribution.xml" --package-path "$work/packages" \
  --resources "$work/resources" ${sign[@]+"${sign[@]}"} "$out"
echo "Wrote $out"
