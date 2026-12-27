#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
dotnet --version
python3 generate.py
sdk="$(mktemp -d)"
trap 'rm -rf "$sdk"' EXIT
git init -q "$sdk"
git -C "$sdk" fetch -q --depth 1 https://github.com/SvenGDK/SharpProspero.git "$(cat SDK_REVISION)"
git -C "$sdk" checkout -q --detach FETCH_HEAD
python3 prepare_sdk.py "$sdk"
export SHARPPROSPERO_ROOT="$sdk"
pwsh -NoProfile -File "$sdk/build/build-app.ps1" -ProjectPath "$PWD/Peppy.csproj" -Output Package
test -s out/module/eboot.bin
cmp ../peppy-icon0-1.png out/module/sce_sys/icon0.png
python3 - <<'PY'
import json,pathlib
p=pathlib.Path('out/module')
a=json.loads((p/'sce_sys/param.json').read_text(encoding='utf-8-sig'))
assert a['titleId']=='PPSA98753' and a['contentId']=='IV0000-PPSA98753_00-PEPPYSTOREPS5001'
assert not any(f.suffix.lower() in ('.at9','.wav','.m4a','.mp3','.ogg') for f in p.rglob('*'))
PY
(cd out; sha256sum *.pkg > SHA256SUMS; cat SHA256SUMS)
