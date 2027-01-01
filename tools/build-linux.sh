#!/bin/sh
# Builds both Linux programs in an AlmaLinux 9 container, so they run on any distribution with glibc
# 2.34 or newer, and packs them into DIR/palscape-blood-VERSION-linux-x86_64.tar.gz for a release.
# What it downloads (about 140 MB, once) stays in DIR/tools; delete DIR to undo it all.
# It needs Docker, and `pkg` and `lib` as the README's Build section makes them.
# Usage: tools/build-linux.sh [DIR, "dist" if left out]
set -eu
cd "$(dirname "$0")/.."
BLOOD=0.0.30
BLOOD_SUM=634709a5df3dcea0b6922ad6d48c426cfe92987f1457c4a13e678ab4915cf1ab
WGPU=29.0.1.1
WGPU_SUM=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
IMAGE=almalinux:9@sha256:02df05719ef287ebd0df0a1eedb9172a00bd70703aed7b25660e426b8e0d6047
mkdir -p "${1:-dist}/tools"; dir=$(cd "${1:-dist}" && pwd)
version=$(sed -n 's/^pub const VERSION: str = "\(.*\)"$/\1/p' core/wire.blood)
name=palscape-blood-$version-linux-x86_64

get() {
    [ -f "$dir/tools/$1" ] || curl -fL --progress-bar -o "$dir/tools/$1" "$2"
    echo "$3  $dir/tools/$1" | sha256sum -c --quiet
}
get blood-$BLOOD.tar.gz "https://github.com/anomalyco/blood/releases/download/v$BLOOD/blood-$BLOOD-linux-x86_64.tar.gz" $BLOOD_SUM
get wgpu.zip "https://github.com/gfx-rs/wgpu-native/releases/download/v$WGPU/wgpu-linux-x86_64-release.zip" $WGPU_SUM
for l in MIT APACHE; do
    [ -f "$dir/tools/wgpu-$l.txt" ] || curl -fsSL -o "$dir/tools/wgpu-$l.txt" "https://raw.githubusercontent.com/gfx-rs/wgpu-native/v$WGPU/LICENSE.$l"
done

tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/src" "$tmp/out"
cp -r core pq terminal window pkg lib tools workspace.blood "$tmp/src/"
docker run --rm -v "$tmp/src:/src:ro" -v "$tmp/out:/out" -v "$dir/tools:/tools:ro" -e OWNER="$(id -u):$(id -g)" -e BLOOD=$BLOOD "$IMAGE" sh -euc '
    dnf -yq --setopt=install_weak_deps=False --enablerepo=crb install clang lld unzip \
        wayland-devel libxkbcommon-devel libxcb-devel harfbuzz-devel fontconfig-devel freetype-devel >/dev/null
    unzip -qo /tools/wgpu.zip "include/*" lib/libwgpu_native.so -d /usr/local
    mkdir /blood; tar -xzf /tools/blood-$BLOOD.tar.gz -C /blood
    cp -r /src /build; cd /build
    export BLOOD_CC=/build/tools/cc BLOOD_TOOLCHAIN_AUTO=0 LD_LIBRARY_PATH=/usr/local/lib PATH="/blood:$PATH"
    blood test core terminal window
    blood build palscape.main -o /out/palscape
    blood build palscape.window.main -o /out/palscape-blood
    cp /usr/local/lib/libwgpu_native.so /out/
    cp /blood/UNICODE-LICENSE.txt /out/Unicode.txt
    chown -R "$OWNER" /out'

rm -rf "$dir/$name"; mkdir -p "$dir/$name/licenses"
cp "$tmp/out/palscape" "$tmp/out/palscape-blood" "$dir/$name/"
cp -r lib "$dir/$name/"; cp "$tmp/out/libwgpu_native.so" "$dir/$name/lib/"
cp tools/linux-install.sh "$dir/$name/install.sh"
# The app menu's icon is the largest one in the .ico, which is a PNG already.
python3 -I - icon/palscape-blood.ico "$dir/$name/lib/palscape-blood.png" <<'PY'
import struct, sys
ico = open(sys.argv[1], "rb").read()
size, at = max(struct.unpack_from("<II", ico, 6 + 16 * i + 8) for i in range(struct.unpack_from("<H", ico, 4)[0]))
png = ico[at:at + size]
assert png.startswith(b"\x89PNG") and struct.unpack_from(">II", png, 16) == (256, 256), "not a 256-pixel PNG"
open(sys.argv[2], "wb").write(png)
PY
cp LICENSE "$dir/$name/LICENSE.txt"
cp pkg/LICENSE "$dir/$name/licenses/Blood.txt"
cp pkg/THIRD-PARTY-NOTICES.md "$dir/$name/licenses/Blood-third-party.md"
cp "$tmp/out/Unicode.txt" "$dir/$name/licenses/"
for l in mlkem mldsa; do cp "pkg/$l-native/LICENSE" "$dir/$name/licenses/$l-native.txt"; done
sed -n '/Copyright/,/^ \*\//{s/^ \*\/\{0,1\} \{0,1\}//;p}' pkg/ui/linux/third_party/xdg-toplevel-icon-v1-protocol.c > "$dir/$name/licenses/xdg-toplevel-icon.txt"
for l in MIT APACHE; do cp "$dir/tools/wgpu-$l.txt" "$dir/$name/licenses/wgpu-native-$l.txt"; done
sed "s/@VERSION@/$version/" tools/linux-readme.txt > "$dir/$name/README.txt"
chmod -R u=rwX,go=rX "$dir/$name"
tar -C "$dir" --owner=0 --group=0 --numeric-owner --sort=name -czf "$dir/$name.tar.gz" "$name"
echo "Built $dir/$name.tar.gz"
