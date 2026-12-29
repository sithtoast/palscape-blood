#!/bin/sh
# Copies the Blood packages this workspace uses into pkg/, from the release that matches the
# compiler. They can't come from `source: .Blood`: on Linux `ui` only builds as a member of the
# workspace that uses it (https://github.com/anomalyco/blood/issues/229).
# It also gets two C libraries for end-to-end encryption, which pq/ builds.
# Usage: ./vendor.sh [an existing Blood checkout at that release]
# BLOOD_VERSION picks another release: tools/build-windows.sh needs 0.0.21.
set -eu
cd "$(dirname "$0")"
src=${1:-}
version=${BLOOD_VERSION:-0.0.20}
if [ -z "$src" ]; then
    src=$(mktemp -d); src_tmp=$src; trap 'rm -rf "$src"' EXIT
    git -c advice.detachedHead=false clone -q --depth 1 -b "v$version" https://github.com/anomalyco/blood "$src"
fi
rm -rf pkg; mkdir pkg
cp "$src/LICENSE" "$src/THIRD-PARTY-NOTICES.md" pkg/
for p in abi ansi fuzzy http schedule terminal tls tui ui verify; do cp -r "$src/pkg/$p" "pkg/$p"; done
# Parts of `ui` for other platforms and apps, and Blood's own tests.
for p in android desktop examples inbox ios terminal web; do rm -rf "pkg/ui/$p"; done
rm -rf pkg/abi/export_tests
# HTTP/3, and another way to TLS than the one its client uses.
rm -rf pkg/http/h3 pkg/http/tls
find pkg -name '*_tests.blood' -delete
find pkg -name package.blood -exec sed -i '/Batch { name: "tests"/d' {} +
# Draws on the GPU under WSL, where Blood's `ui` only finds the CPU. It fits 0.0.20 only.
if [ "$version" = 0.0.20 ]; then git apply tools/ui-gpu.patch; fi
# On Linux each window had its own Vulkan, and NVIDIA's driver can crash the others when one closes.
# It fits on top of ui-gpu.patch.
if [ "$version" = 0.0.20 ]; then git apply tools/ui-one-instance.patch; fi
# `ui` has no way to set a window's icon.
git apply tools/ui-icon.patch
# On Windows `ui` draws on the lowest-power card, which wastes memory when the display is on another.
git apply tools/ui-display-gpu.patch
# `ui` knows about the right mouse button, but Linux and Windows never tell it.
git apply tools/ui-right-click.patch
# `ui` picks a field's words with Shift and the arrows only, and doesn't tell the app. This adds the mouse,
# and tells. The arrow keys work differently in each release.
git apply tools/ui-select.patch
git apply "tools/ui-select-keys-$version.patch"
# Desktops know every window as palscape-blood. On Wayland each had its title for a name, so taskbars
# didn't group them. Linux only, and it fits on top of ui-icon.patch.
if [ "$version" = 0.0.20 ]; then git apply tools/ui-app-id.patch; fi
# On Wayland the icon goes to the desktop another way. Linux only, and it fits on top of ui-app-id.patch.
if [ "$version" = 0.0.20 ]; then git apply tools/ui-wayland-icon.patch; fi
# GNOME leaves title bars on Wayland to each program, and `ui` drew none. Linux only, and it fits on top of
# ui-wayland-icon.patch.
if [ "$version" = 0.0.20 ]; then git apply tools/ui-title-bar.patch; fi
# The buddy list hides in the tray when it's closed, but not when the desktop has gone. Linux only.
if [ "$version" = 0.0.20 ]; then git apply tools/ui-lost.patch; fi

# ML-KEM and ML-DSA: each release's exact commit, and only the library itself.
native() {
    git -c advice.detachedHead=false clone -q --depth 1 -b "$2" "https://github.com/pq-code-package/$1" "$native_src/$1"
    [ "$(git -C "$native_src/$1" rev-parse HEAD)" = "$3" ] || { echo "$1 $2 isn't the commit it was" >&2; exit 1; }
    mkdir "pkg/$1"; cp -r "$native_src/$1/$4" "$native_src/$1/LICENSE" "pkg/$1/"
}
native_src=$(mktemp -d); trap 'rm -rf "$native_src" ${src_tmp:-}' EXIT
native mlkem-native v2.1.0 4d69d6b0358e678e3a694ea1bb8404a41770f68e mlkem
native mldsa-native v2.1.0 c9999d77599a9f0f0281ad745ad59a83f177b22c mldsa
