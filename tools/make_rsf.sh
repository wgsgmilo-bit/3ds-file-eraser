#!/bin/sh
# Build cia.rsf (the makerom exheader description) from the standard homebrew
# template, with the values for 3DS File Eraser. Run before `make cia`.
set -e

TEMPLATE=https://raw.githubusercontent.com/Steveice10/buildtools/master/3ds/template.rsf
OUT=${1:-cia.rsf}

curl -sSL "$TEMPLATE" -o /tmp/eraser-template.rsf

sed \
  -e 's|$(APP_TITLE)|3DS File Eraser|' \
  -e 's|$(APP_PRODUCT_CODE)|CTR-P-FERS|' \
  -e 's|$(APP_CATEGORY)|Application|' \
  -e 's|$(APP_UNIQUE_ID)|0xFF3D6|' \
  -e 's|$(APP_USE_ON_SD)|true|' \
  -e 's|$(APP_ENCRYPTED)|false|' \
  -e 's|$(APP_MEMORY_TYPE)|Application|' \
  -e 's|$(APP_SYSTEM_MODE)|64MB|' \
  -e 's|$(APP_SYSTEM_MODE_EXT)|Legacy|' \
  -e 's|$(APP_CPU_SPEED)|268MHz|' \
  -e 's|$(APP_ENABLE_L2_CACHE)|false|' \
  -e 's|$(APP_VERSION_MAJOR)|1|' \
  /tmp/eraser-template.rsf > "$OUT"

# the app ships no RomFs, so drop that section
python3 - "$OUT" <<'PY'
import sys
path = sys.argv[1]
lines = open(path).read().split('\n')
out, skip = [], False
for line in lines:
    if line.startswith('RomFs:'):
        skip = True
        continue
    if skip and line.strip() == '':
        skip = False
        continue
    if skip:
        continue
    out.append(line)
open(path, 'w').write('\n'.join(out))
PY

echo "wrote $OUT"
