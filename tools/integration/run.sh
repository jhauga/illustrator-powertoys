#!/usr/bin/env bash
# Runs the integration scenarios in a copy of Illustrator this script starts,
# on macOS, through AppleScript's "do javascript". The same scenarios and
# lib/assert.jsx as run.ps1. Never attaches to an Illustrator that is already
# open; it stops instead.
#
#   tools/integration/run.sh [--version 2026|2027] [--scenario <name>]... [--keep-open]
#
# Exit codes: 0 every scenario passed, 1 a scenario failed, 2 it could not run.

set -euo pipefail

version=2026
keep_open=0
startup_timeout=300
scenarios=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --version) version="$2"; shift 2 ;;
        --scenario) scenarios+=("$2"); shift 2 ;;
        --keep-open) keep_open=1; shift ;;
        --startup-timeout) startup_timeout="$2"; shift 2 ;;
        -h|--help) sed -n '2,9p' "$0"; exit 0 ;;
        *) echo "run.sh: unknown option $1" >&2; exit 2 ;;
    esac
done

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
app="/Applications/Adobe Illustrator ${version}/Adobe Illustrator.app"
output="${repo}/build/integration-results.json"
log_file="${HOME}/Library/Logs/illustrator-powertoys/ipt-$(date +%Y-%m-%d).log"

if pgrep -xq "Adobe Illustrator"; then
    echo "run.sh: Illustrator is already running. Integration runs start their own copy; quit it first." >&2
    exit 2
fi
if [[ ! -d "$app" ]]; then
    echo "run.sh: ${app} was not found." >&2
    exit 2
fi

files=()
for f in "$here"/scenarios/*.jsx "$repo"/modules/*/tests/integration/*.jsx; do
    [[ -e "$f" ]] || continue
    name="$(basename "$f" .jsx)"
    if [[ ${#scenarios[@]} -gt 0 ]] && [[ ! " ${scenarios[*]} " == *" ${name} "* ]]; then continue; fi
    files+=("$f")
done
if [[ ${#files[@]} -eq 0 ]]; then
    echo "run.sh: no scenarios matched." >&2
    exit 2
fi

expected="$(tr -d '\r\n' < "$repo/VERSION")"
log_offset=0
[[ -f "$log_file" ]] && log_offset=$(wc -c < "$log_file")

echo "Starting Illustrator ${version} ..."
open -a "$app"
deadline=$(( $(date +%s) + startup_timeout ))
startup_line=""
while [[ -z "$startup_line" && $(date +%s) -lt $deadline ]]; do
    if [[ -f "$log_file" ]]; then
        startup_line="$(tail -c +$((log_offset + 1)) "$log_file" | grep -m1 ' info core startup ' || true)"
    fi
    [[ -n "$startup_line" ]] || sleep 1
done
if [[ -n "$startup_line" ]]; then echo "Plug-in: ${startup_line}"; else echo "run.sh: the plug-in wrote no startup line." >&2; fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
results=()
failed=0
for f in "${files[@]}"; do
    name="$(basename "$f" .jsx)"
    script="$tmp/$name.jsx"
    wait="$(head -n 5 "$f" | sed -n 's|^[[:space:]]*//[[:space:]]*wait:[[:space:]]*\([0-9][0-9]*\).*|\1|p' | head -n 1)"
    [[ -n "$wait" ]] && sleep "$wait"
    { printf 'var IPT_EXPECTED = { version: "%s" };\n' "$expected"; cat "$here/lib/assert.jsx"; echo; cat "$f"; } > "$script"
    if raw="$(osascript -e "tell application \"$app\" to do javascript (read POSIX file \"$script\" as «class utf8»)" 2>&1)"; then
        :
    fi
    # finish() writes name first and the overall ok second.
    if [[ "$raw" == "{\"name\":\"${name}\",\"ok\":true"* ]]; then
        echo "PASS ${name}"
    else
        echo "FAIL ${name}: ${raw}"
        failed=$((failed + 1))
        [[ "$raw" == \{* ]] || raw="{\"name\":\"${name}\",\"ok\":false,\"checks\":[{\"label\":\"scenario ran\",\"ok\":false}]}"
    fi
    results+=("$raw")
done

if [[ $keep_open -eq 0 ]]; then
    osascript -e "tell application \"$app\" to quit" >/dev/null 2>&1 || true
fi

mkdir -p "$(dirname "$output")"
{
    printf '{"startedAt":"%s","illustrator":{"version":"%s"},"failed":%d,"results":[' \
        "$(date -u +%Y-%m-%dT%H:%M:%SZ)" "$version" "$failed"
    (IFS=,; printf '%s' "${results[*]}")
    printf ']}\n'
} > "$output"
echo "$(( ${#files[@]} - failed )) passed, ${failed} failed. Results: ${output}"
[[ $failed -eq 0 ]]
