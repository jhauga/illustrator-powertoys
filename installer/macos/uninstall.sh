#!/bin/bash
# Removes Illustrator PowerToys from this Mac: the plug-in from every
# Illustrator, the CEP extension (for every user and for you), the
# installer's copy and its receipt. Asks before removing your settings and
# logs. Run it from the zip or from
# /Library/Application Support/illustrator-powertoys/.

set -u

if pgrep -xq "Adobe Illustrator"; then
  echo "Illustrator is running. Quit it, then run this again." >&2
  exit 1
fi

# Folders that need an administrator are removed through sudo, which asks
# for the password once.
remove() {
  [ -e "$1" ] || return 0
  echo "Removing $1"
  if [ -w "$(dirname "$1")" ]; then rm -rf "$1"; else sudo rm -rf "$1"; fi
}

for app in /Applications/Adobe\ Illustrator\ 20*; do
  [ -d "$app" ] && remove "$app/Plug-ins/illustrator-powertoys"
done
remove "/Library/Application Support/Adobe/CEP/extensions/com.illustratorpowertoys"
remove "$HOME/Library/Application Support/Adobe/CEP/extensions/com.illustratorpowertoys"
remove "/Library/Application Support/illustrator-powertoys"

if pkgutil --pkgs | grep -qx com.illustratorpowertoys.pkg; then
  sudo pkgutil --forget com.illustratorpowertoys.pkg >/dev/null
fi

read -r -p "Also remove your PowerToys settings and logs? [y/N] " answer
case "$answer" in
  [yY]*)
    rm -rf "$HOME/Library/Application Support/illustrator-powertoys" "$HOME/Library/Logs/illustrator-powertoys"
    echo "Settings and logs removed."
    ;;
  *)
    echo "Settings and logs kept."
    ;;
esac
echo "Illustrator PowerToys is removed."
