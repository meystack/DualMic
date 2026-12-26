#!/bin/bash
# GPL-3.0-only. Removes only the DualMic package, never the user's other HAL drivers.
set -euo pipefail
cd /
receipt=io.github.meystack.dualmic.installer
app=/Applications/DualMic.app
driver=/Library/Audio/Plug-Ins/HAL/DualMic.driver
check_bundle() {
    local path="$1" expected="$2"
    if [[ -L "$path" ]]; then echo "Refusing symlink $path" >&2; exit 1; fi
    if [[ ! -e "$path" ]]; then return; fi
    if [[ ! -d "$path" || "$(cd "$path" && pwd -P)" != "$path" ]]; then
        echo "Unexpected path $path" >&2; exit 1
    fi
    local found
    found=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$path/Contents/Info.plist")
    if [[ "$found" != "$expected" ]]; then echo "Wrong identifier for $path" >&2; exit 1; fi
}
if [[ "$(/usr/bin/uname -s)" != Darwin ]]; then exit 1; fi
/usr/sbin/pkgutil --pkg-info "$receipt" >/dev/null
check_bundle "$app" io.github.meystack.dualmic
check_bundle "$driver" io.github.meystack.dualmic.audio
echo "Will remove $app and $driver. User settings and other drivers are preserved."
if [[ "$#" != 1 || "$1" != --remove ]]; then
    echo "Preview only. Disable Start at login, quit DualMic, then run as root with --remove."
    exit 0
fi
if [[ $EUID != 0 ]]; then echo "Administrator privileges required." >&2; exit 1; fi
if /usr/bin/pgrep -x DualMic >/dev/null; then echo "Quit DualMic first." >&2; exit 1; fi
/bin/rm -rf /Library/Audio/Plug-Ins/HAL/DualMic.driver /Applications/DualMic.app
/usr/sbin/pkgutil --forget "$receipt"
echo "Removed DualMic. Core Audio may retain the old device until restarted."
