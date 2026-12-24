#!/usr/bin/env bash
# Compile both variants outside the source tree. No flashcart connected.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp -r src/boot/hook/. "$tmp/"
(cd "$tmp"; bash build.sh)
cmp "$tmp/monitor_hi.bin" src/boot/hook/monitor_hi.bin
python3 tests/check_digital14.py "$tmp"
bash tests/run_digital14.sh
for ext in c h;do
  diff -q --strip-trailing-cr "$tmp/hook_blob.$ext" "src/boot/hook_blob.$ext"
done
python3 - "$tmp" "${1-}" <<'PY'
from pathlib import Path
import sys
root=Path(sys.argv[1])
dso=Path(sys.argv[2]).read_bytes() if sys.argv[2] else None
for name in ['hook.bin','hook64.bin','monitor.bin','monitor64.bin','monitor64b.bin']:
    image=(root/name).read_bytes()
    assert 0<len(image)<=128*1024
    if dso is not None:assert image in dso,name
print('Regenerated both hook images and monitors. C and H matched.')
PY
