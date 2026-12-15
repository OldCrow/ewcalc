#!/usr/bin/env bash
# scripts/check-version.sh
# Fails if an artifact's version disagrees with the root CMakeLists.txt
# project(ewcalc VERSION ...), the single source of the app version.
#
# Always checks the WinUI Package.appxmanifest (MSBuild-owned, so it cannot
# read the CMake version and is the one copy still kept by hand). Each path
# argument adds a check, chosen by suffix:
#   .app       the bundle's Info.plist CFBundleShortVersionString and
#              CFBundleVersion — the v1.3.0 DMG shipped with neither key,
#              which nothing caught.
#   .dmg       the same, on the .app inside the image.
#   .AppImage  the usr/bin/ewcalc binary must carry exactly one X.Y.Z string
#              (UTF-16, from QStringLiteral(EWCALC_VERSION)), and it must be
#              the root version — the v1.3.0 AppImage reported 1.1.0 from a
#              hard-coded literal.
#
# Runs on macOS and Linux. Needs python3 everywhere; off macOS, 7z for a
# .dmg (p7zip-full) and unsquashfs for an .AppImage (squashfs-tools; on
# macOS, Homebrew squashfs). An .AppImage is unpacked, never executed.
#
# Usage:
#   ./scripts/check-version.sh [ewcalc.app | ewcalc.dmg | ewcalc.AppImage]...

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
fail=0
tmp="$(mktemp -d)"
mounted=""

# shellcheck disable=SC2317  # invoked by the EXIT trap
cleanup() {
    if [[ -n "$mounted" ]]; then hdiutil detach -quiet "$mounted" || true; fi
    rm -rf "$tmp"
}
trap cleanup EXIT

version="$(sed -nE 's/^project\(ewcalc VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' \
    "$REPO_ROOT/CMakeLists.txt")"
[[ -n "$version" ]] || { echo "error: no project(ewcalc VERSION ...) in CMakeLists.txt" >&2; exit 1; }
echo "root version: $version"

check() {  # check <what> <actual> <expected>
    if [[ "$2" == "$3" ]]; then
        echo "  ok    $1 = $2"
    else
        echo "  FAIL  $1 = '${2}' (expected '$3')" >&2
        fail=1
    fi
}

need() {  # need <tool> <what for>
    command -v "$1" >/dev/null || { echo "error: $1 not found (needed for $2)" >&2; exit 1; }
}

scratch() {  # scratch <name>: print a new empty directory under $tmp
    mkdir "$tmp/$1"
    echo "$tmp/$1"
}

# Prints the key's value, or nothing if it is absent. PlistBuddy is
# macOS-only; plistlib reads XML and binary plists anywhere.
plist_get() {  # plist_get <Info.plist> <key>
    if [[ -x /usr/libexec/PlistBuddy ]]; then
        /usr/libexec/PlistBuddy -c "Print :$2" "$1" 2>/dev/null || true
    else
        need python3 "reading Info.plist"
        python3 -I -c 'import plistlib, sys
with open(sys.argv[1], "rb") as f:
    print(plistlib.load(f).get(sys.argv[2], ""))' "$1" "$2"
    fi
}

check_app() {  # check_app <ewcalc.app> <label>
    local plist="$1/Contents/Info.plist"
    [[ -f "$plist" ]] || { echo "  FAIL  $2: no $plist" >&2; fail=1; return; }
    for key in CFBundleShortVersionString CFBundleVersion; do
        check "$2 $key" "$(plist_get "$plist" "$key")" "$version"
    done
}

check_dmg() {  # check_dmg <ewcalc.dmg>
    local root
    root="$(scratch dmg)"
    if command -v hdiutil >/dev/null; then
        hdiutil attach -quiet -readonly -nobrowse -mountpoint "$root" "$1"
        mounted="$root"
    else
        need 7z "unpacking a .dmg"
        7z x -y -o"$root" "$1" >/dev/null
    fi
    local apps=("$root"/*.app)
    if [[ ${#apps[@]} -ne 1 || ! -d "${apps[0]}" ]]; then
        echo "  FAIL  $(basename "$1"): expected exactly one .app at the image root" >&2
        fail=1
    else
        check_app "${apps[0]}" "$(basename "$1"):$(basename "${apps[0]}")"
    fi
    if [[ -n "$mounted" ]]; then hdiutil detach -quiet "$mounted"; mounted=""; fi
}

check_appimage() {  # check_appimage <ewcalc.AppImage>
    need python3 "reading an .AppImage"
    need unsquashfs "unpacking an .AppImage"
    local root offset found
    root="$(scratch appimage)"
    # A type-2 AppImage is an ELF runtime with the squashfs appended right
    # after the section header table: e_shoff + e_shentsize * e_shnum.
    offset="$(python3 -I -c 'import struct, sys
with open(sys.argv[1], "rb") as f:
    h = f.read(64)
if h[:4] != b"\x7fELF" or h[4] != 2:
    sys.exit("not a 64-bit ELF")
shoff, = struct.unpack_from("<Q", h, 0x28)
shentsize, shnum = struct.unpack_from("<HH", h, 0x3A)
print(shoff + shentsize * shnum)' "$1")"
    unsquashfs -q -n -d "$root/fs" -o "$offset" "$1" usr/bin/ewcalc >/dev/null
    found="$(python3 -I -c 'import re, sys
with open(sys.argv[1], "rb") as f:
    b = f.read()
d = rb"(?:[0-9]\x00)+"
pat = rb"(?<![0-9]\x00)" + d + rb"\.\x00" + d + rb"\.\x00" + d + rb"(?![0-9.]\x00)"
print(" ".join(sorted({m.decode("utf-16-le") for m in re.findall(pat, b)})))' \
        "$root/fs/usr/bin/ewcalc")"
    check "$(basename "$1"):usr/bin/ewcalc version strings" "$found" "$version"
}

manifest="$REPO_ROOT/frontend/windows/ewcalc-winui/ewcalc-winui/Package.appxmanifest"
check "Package.appxmanifest Identity Version" \
    "$(sed -nE 's/^[[:space:]]*Version="([0-9.]+)".*/\1/p' "$manifest" | head -1)" \
    "$version.0"

for path in "$@"; do
    [[ -e "$path" ]] || { echo "error: $path: no such file" >&2; exit 1; }
    case "$path" in
        *.app|*.app/) check_app "${path%/}" "$(basename "${path%/}")" ;;
        *.dmg)        check_dmg "$path" ;;
        *.AppImage)   check_appimage "$path" ;;
        *) echo "error: $path: expected a .app, .dmg or .AppImage" >&2; exit 1 ;;
    esac
done

exit "$fail"
