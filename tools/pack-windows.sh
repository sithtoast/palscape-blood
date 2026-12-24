#!/bin/sh
# Packs what tools/build-windows.sh left in DIR into OUT/palscape-blood-VERSION-windows-x86_64.zip for a release.
# Usage: tools/pack-windows.sh DIR [OUT, "dist" if left out]
set -eu
cd "$(dirname "$0")/.."
dir=$1; mkdir -p "${2:-dist}"; out=$(cd "${2:-dist}" && pwd)
version=$(sed -n 's/^pub const VERSION: str = "\(.*\)"$/\1/p' core/wire.blood)
grep -q "VERSION: str = \"$version\"" "$dir/src/core/wire.blood" || { echo "$dir isn't a build of $version" >&2; exit 1; }
name=palscape-blood-$version-windows-x86_64
rm -rf "$out/$name" "$out/$name.zip"; mkdir -p "$out/$name/licenses"
cp -r "$dir/app/palscape-blood.exe" "$dir/app/lib" "$out/$name/"
cp "$dir/src/pkg/LICENSE" "$out/$name/licenses/Blood.txt"
cp "$dir/src/pkg/THIRD-PARTY-NOTICES.md" "$out/$name/licenses/Blood-third-party.md"
cp "$dir/tools/blood/UNICODE-LICENSE.txt" "$out/$name/licenses/Unicode.txt"
for l in mlkem mldsa; do cp "$dir/src/pkg/$l-native/LICENSE" "$out/$name/licenses/$l-native.txt"; done
# Notepad on older Windows wants its own line endings.
sed 's/$/\r/' LICENSE > "$out/$name/LICENSE.txt"
sed "s/@VERSION@/$version/; s/\$/\r/" tools/windows-readme.txt > "$out/$name/README.txt"
(cd "$out" && python3 -I -m zipfile -c "$name.zip" "$name")
echo "Built $out/$name.zip"
