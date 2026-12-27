#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
python3 generate.py
python3 ../native/scripts/generate-ui-assets.py --icon ../peppy-icon0-1.png --output ui_assets.h
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
checkout() {
  git init -q "$work/$1"
  git -C "$work/$1" fetch -q --depth 1 "https://github.com/$2.git" "$3"
  git -C "$work/$1" checkout -q --detach FETCH_HEAD
  test "$(git -C "$work/$1" rev-parse HEAD)" = "$3"
}
checkout engine drakmor/ps5-native-app-boilerplate 470695e0c557f99ff2df0e36e4df713c5e636526
checkout digest B-Con/crypto-algorithms cfbde48414baacf51fc7c74f275190881f037d32
engine=$work/engine
cp "$work"/digest/sha256.{h,c} "$engine/src/"
cp main.cpp network.h draw.h ui_assets.h catalog.h "$engine/src/"
python3 video.py "$engine"
rm -rf "$engine/sce_sys" "$engine/assets"
mkdir "$engine/sce_sys" "$engine/assets"
cp sce_sys/{param.json,icon0.png} "$engine/sce_sys/"
cp ../native/assets/FONT_LICENSE.txt "$engine/assets/"
cp "$engine"/{NOTICE.md,LICENSE} "$engine/assets/"
cp CREDITS.txt "$engine/assets/"
g++ -std=c++20 -O2 -Wall -Wextra -Werror -DPEPPY_HOST main.cpp -o "$work/ui"
"$work/ui"
make -C "$engine" app
app="$engine/dist/PPSA98753"
test -s "$app/eboot.bin"
test -s "$app/sce_module/libc.prx"
cmp "$app/sce_sys/icon0.png" ../peppy-icon0-1.png
mkdir -p out
cp -a "$app" out/
checkout pack SvenGDK/SharpProspero "$(cat SDK_REVISION)"
dotnet run --project "$work/pack/tools/SharpProspero.Packager/SharpProspero.Packager.csproj" -c Release -- --in "$app" --out "$PWD/out"
(cd out; sha256sum *.pkg > SHA256SUMS; cat SHA256SUMS)
