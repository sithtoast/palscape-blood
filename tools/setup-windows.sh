#!/bin/sh
# Makes OUT/palscape-blood-VERSION-windows-x86_64-setup.exe, the installer, from what tools/pack-windows.sh
# left in OUT. DIR is where tools/build-windows.sh built: Inno Setup (11 MB, once) goes in DIR/tools.
# Usage: tools/setup-windows.sh DIR [OUT, "dist" if left out] [more for Inno Setup's compiler]
set -eu
cd "$(dirname "$0")/.."
INNO=6.7.4
INNO_SUM=a549929319f9120716677c685535ca4671e4b937b5fdc87e2585f32d8eb30e8c
dir=$(cd "$1" && pwd); out=$(cd "${2:-dist}" && pwd)
shift; [ $# -eq 0 ] || shift
version=$(sed -n 's/^pub const VERSION: str = "\(.*\)"$/\1/p' core/wire.blood)
name=palscape-blood-$version-windows-x86_64
[ -f "$out/$name/palscape-blood.exe" ] || { echo "$out/$name isn't there: run tools/pack-windows.sh first" >&2; exit 1; }

if [ ! -f "$dir/tools/inno/ISCC.exe" ]; then
    curl -fL --progress-bar -o "$dir/tools/inno.exe" "https://github.com/jrsoftware/issrc/releases/download/is-$(echo $INNO | tr . _)/innosetup-$INNO.exe"
    echo "$INNO_SUM  $dir/tools/inno.exe" | sha256sum -c --quiet
    # Portable: only that folder, nothing in the registry or the Start menu.
    (cd "$dir/tools" && ./inno.exe /PORTABLE=1 /CURRENTUSER /VERYSILENT /SUPPRESSMSGBOXES /NORESTART "/DIR=$(wslpath -w "$dir/tools")\\inno")
    rm "$dir/tools/inno.exe"
fi

# Inno Setup reads it all from the Windows drive.
tmp=$(mktemp -d "$dir/setup.XXXXXX"); trap 'rm -rf "$tmp"' EXIT
cp -r "$out/$name" "$tmp/from"; cp icon/palscape-blood.ico tools/windows-setup.iss "$tmp/"
win=$(wslpath -w "$tmp")
(cd "$tmp" && "$dir/tools/inno/ISCC.exe" /Qp "/DVersion=$version" "/DFrom=$win\\from" "/DIcon=$win\\palscape-blood.ico" "/DTo=$win" "$@" windows-setup.iss)
mv "$tmp/$name-setup.exe" "$out/"
echo "Built $out/$name-setup.exe"
