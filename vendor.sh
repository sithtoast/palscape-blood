#!/bin/sh
# Copies the Blood packages this workspace uses into pkg/, from the release that matches the
# compiler. They can't come from `source: .Blood`: on Linux `ui` only builds as a member of the
# workspace that uses it (https://github.com/anomalyco/blood/issues/229).
# It also gets two C libraries for end-to-end encryption, which pq/ builds.
# Usage: ./vendor.sh [an existing Blood checkout at that release]
# BLOOD_VERSION picks another release, to try it.
set -eu
cd "$(dirname "$0")"
src=${1:-}
version=${BLOOD_VERSION:-0.0.22}
if [ -z "$src" ]; then
    src=$(mktemp -d); src_tmp=$src; trap 'rm -rf "$src"' EXIT
    git -c advice.detachedHead=false clone -q --depth 1 -b "v$version" https://github.com/anomalyco/blood "$src"
fi
rm -rf pkg; mkdir pkg
cp "$src/LICENSE" "$src/THIRD-PARTY-NOTICES.md" pkg/
for p in abi ansi fuzzy http image schedule terminal tls tui ui verify; do cp -r "$src/pkg/$p" "pkg/$p"; done
# Parts of `ui` for other platforms and apps, and Blood's own tests.
for p in android desktop examples inbox ios terminal web; do rm -rf "pkg/ui/$p"; done
rm -rf pkg/abi/export_tests pkg/image/fixtures pkg/image/cabi
# HTTP/3, and another way to TLS than the one its client uses.
rm -rf pkg/http/h3 pkg/http/tls
find pkg -name '*_tests.blood' -delete
find pkg -name package.blood -exec sed -i '/Batch { name: "tests"/d' {} +
# What Blood's `ui`, `image` and `terminal` don't do, or not for us. Each fits on top of the ones before it.
patches="
    ui-gpu           draws on the GPU under WSL, where ui only finds the CPU
    ui-icon          windows have an icon
    ui-display-gpu   on Windows, draws on the card the display is on: the lowest-power one wastes memory
    ui-right-click   Linux and Windows tell of the right mouse button
    ui-select        the mouse picks a field's words, and the app is told
    ui-select-keys   and of the ones picked with the keyboard
    ui-app-id        Linux desktops know every window as palscape-blood, so taskbars group them
    ui-wayland-icon  the icon on Wayland, where it goes to the desktop another way
    ui-title-bar     a title bar on Wayland desktops that leave it to the program, as GNOME does
    ui-lost          tells whether the desktop has gone, for the buddy list that hides in the tray
    ui-text-box      input methods and screen readers know our own box for writing
    image-gif-frame  a GIF's frames can be had one by one
    terminal-ctrl-j  a terminal's Ctrl-J isn't Enter: it starts a new line
"
echo "$patches" | while read -r name _; do [ -z "$name" ] || git apply "tools/$name.patch"; done

# ML-KEM and ML-DSA: each release's exact commit, and only the library itself.
native() {
    git -c advice.detachedHead=false clone -q --depth 1 -b "$2" "https://github.com/pq-code-package/$1" "$native_src/$1"
    [ "$(git -C "$native_src/$1" rev-parse HEAD)" = "$3" ] || { echo "$1 $2 isn't the commit it was" >&2; exit 1; }
    mkdir "pkg/$1"; cp -r "$native_src/$1/$4" "$native_src/$1/LICENSE" "pkg/$1/"
}
native_src=$(mktemp -d); trap 'rm -rf "$native_src" ${src_tmp:-}' EXIT
native mlkem-native v2.1.0 4d69d6b0358e678e3a694ea1bb8404a41770f68e mlkem
native mldsa-native v2.1.0 c9999d77599a9f0f0281ad745ad59a83f177b22c mldsa
