#!/bin/sh
# Builds palscape-blood.exe from WSL with Blood's Windows compiler, into DIR/app.
# Everything it downloads (about 370 MB, once) stays in DIR/tools; delete DIR to undo it all.
# It needs Python 3.14 here, and Visual Studio's C++ Build Tools with a Windows SDK on Windows.
# Usage: tools/build-windows.sh [DIR, on a Windows drive]
set -eu
cd "$(dirname "$0")/.."
BLOOD=0.0.21
BLOOD_SUM=14a9f40f751ad9c623b910f37febeb1b6077b25432b237b0650890751e27f664
LLVM=23.1.7
LLVM_SUM=525654af41500b4ead89a02f1657d23fc1351ffb3950a936155fd19bf77c5322
dir=${1:-$(wslpath "$(cd /mnt/c && cmd.exe /c 'echo %USERPROFILE%' | tr -d '\r')")/src/palscape-blood}
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
mkdir -p "$dir/tools"

get() { curl -fL --progress-bar -o "$1" "$2"; echo "$3  $1" | sha256sum -c --quiet; }
if [ ! -x "$dir/tools/blood/bin/blood.exe" ]; then
    get "$tmp/blood.zip" "https://github.com/anomalyco/blood/releases/download/v$BLOOD/blood-$BLOOD-windows-x86_64.zip" $BLOOD_SUM
    mkdir -p "$dir/tools/blood"; unzip -qo "$tmp/blood.zip" -d "$dir/tools/blood"
fi
if [ ! -x "$dir/tools/llvm/bin/clang.exe" ]; then
    get "$tmp/llvm.tar.zst" "https://github.com/llvm/llvm-project/releases/download/llvmorg-$LLVM/clang%2Bllvm-$LLVM-x86_64-pc-windows-msvc.tar.zst" $LLVM_SUM
    # Only Clang, its headers and the linker: 265 MB of several GB.
    python3 -I - "$tmp/llvm.tar.zst" "$dir/tools/llvm" <<'PY'
import os, re, shutil, sys, tarfile
from compression import zstd
keep = re.compile(r"(bin/(clang|lld-link|llvm-rc|llvm-mt|llvm-lib|llvm-ar)\.exe|lib/clang/.*)")
wide = {zstd.DecompressionParameter.window_log_max: 31}
with zstd.open(sys.argv[1], options=wide) as z, tarfile.open(fileobj=z, mode="r|") as tar:
    for m in tar:
        name = m.name.split("/", 1)[-1]
        if m.isfile() and keep.fullmatch(name) and ".." not in name.split("/"):
            to = os.path.join(sys.argv[2], name)
            os.makedirs(os.path.dirname(to), exist_ok=True)
            with open(to, "wb") as f: shutil.copyfileobj(tar.extractfile(m), f)
PY
fi

# The source, with the packages that match this compiler.
mkdir "$tmp/src"
cp -r core pq terminal window workspace.blood vendor.sh "$tmp/src/"
mkdir "$tmp/src/tools"; cp tools/ui-icon.patch tools/ui-display-gpu.patch tools/ui-right-click.patch tools/ui-select.patch "tools/ui-select-keys-$BLOOD.patch" tools/add-icon.ps1 icon/palscape-blood.ico "$tmp/src/tools/"
BLOOD_VERSION=$BLOOD "$tmp/src/vendor.sh"
# 0.0.21 refuses this flag even in a build that isn't for Linux.
sed -i '/linux: Link { ld_flags/d' "$tmp/src/window/package.blood"
# The sign-on window names the compiler, which a program can't ask for.
sed -i "s/^pub const BLOOD: str = .*/pub const BLOOD: str = \"$BLOOD\"/" "$tmp/src/window/app.blood"
grep -q "BLOOD: str = \"$BLOOD\"" "$tmp/src/window/app.blood"
rm -rf "$dir/src"; cp -r "$tmp/src" "$dir/src"

export BLOOD_CC="$dir/tools/llvm/bin/clang.exe" WSLENV="${WSLENV:-}:BLOOD_CC/p"
(cd "$dir/src" && ../tools/blood/bin/blood.exe test core terminal window && ../tools/blood/bin/blood.exe build palscape.window.main -o palscape-blood.exe)

(cd "$dir/src" && powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/add-icon.ps1 \
    "$(wslpath -w palscape-blood.exe)" "$(wslpath -w tools/palscape-blood.ico)")

# Blood can only make console programs, and Windows opens a console beside those. The header's
# subsystem field says which kind a program is: 3 is console, 2 is windowed.
python3 -I - "$dir/src/palscape-blood.exe" <<'PY'
import struct, sys
with open(sys.argv[1], "r+b") as f:
    f.seek(60); at = struct.unpack("<I", f.read(4))[0] + 24 + 68
    f.seek(at); assert f.read(2) == b"\3\0", "not a console program"
    f.seek(at); f.write(b"\2\0")
PY
mkdir -p "$dir/app/lib"
cp -r lib/fonts lib/emoji.bin "$dir/app/lib/"
mv "$dir/src/palscape-blood.exe" "$dir/app/"
echo "Built $dir/app/palscape-blood.exe"
