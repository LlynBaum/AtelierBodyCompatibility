#!/usr/bin/env sh
set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_ROOT="$(CDPATH= cd -- "$SCRIPT_DIR/.." && pwd)"

if [ "${1:-}" != "" ]; then
  VERSION="$1"
else
  VERSION="$(grep -oE 'project\(AtelierBodyCompat VERSION [0-9]+\.[0-9]+\.[0-9]+' "$REPO_ROOT/plugin/CMakeLists.txt" | awk '{print $3}')"
  VERSION="${VERSION:-1.0.0}"
fi

DLL_PATH="$REPO_ROOT/plugin/build/AtelierBodyCompat.dll"
SCRIPTS_DIR="$REPO_ROOT/r6/scripts/AtelierBodyCompat"
DIST_DIR="$REPO_ROOT/dist"
OUT_ZIP="$DIST_DIR/AtelierBodyCompat-v${VERSION}.zip"

if [ ! -f "$DLL_PATH" ]; then
  echo "Error: Built DLL not found at $DLL_PATH" >&2
  echo "Build the C++ plugin first (cmake --build plugin/build)." >&2
  exit 1
fi

if [ ! -d "$SCRIPTS_DIR" ]; then
  echo "Error: Redscript directory not found at $SCRIPTS_DIR" >&2
  exit 1
fi

STAGE_DIR="$(mktemp -d)"
trap 'rm -rf "$STAGE_DIR"' EXIT INT TERM

mkdir -p "$STAGE_DIR/red4ext/plugins/AtelierBodyCompat"
mkdir -p "$STAGE_DIR/r6/scripts/AtelierBodyCompat"
mkdir -p "$DIST_DIR"

cp "$DLL_PATH" "$STAGE_DIR/red4ext/plugins/AtelierBodyCompat/AtelierBodyCompat.dll"
cp "$SCRIPTS_DIR"/*.reds "$STAGE_DIR/r6/scripts/AtelierBodyCompat/"

rm -f "$OUT_ZIP"

zip_with_python() {
  "$1" - "$STAGE_DIR" "$OUT_ZIP" <<'PY'
import os, sys, zipfile
stage, out_zip = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED) as zf:
    for root, _, files in os.walk(stage):
        for name in sorted(files):
            full = os.path.join(root, name)
            rel = os.path.relpath(full, stage)
            zf.write(full, rel)
PY
}

if command -v zip >/dev/null 2>&1; then
  (cd "$STAGE_DIR" && zip -r -q "$OUT_ZIP" red4ext r6)
elif command -v python3 >/dev/null 2>&1 && python3 -c "import zipfile" >/dev/null 2>&1; then
  zip_with_python python3
elif command -v python >/dev/null 2>&1 && python -c "import zipfile" >/dev/null 2>&1; then
  zip_with_python python
elif command -v powershell.exe >/dev/null 2>&1; then
  WIN_STAGE="$(cygpath -w "$STAGE_DIR" 2>/dev/null || wslpath -w "$STAGE_DIR")"
  WIN_OUT="$(cygpath -w "$OUT_ZIP" 2>/dev/null || wslpath -w "$OUT_ZIP")"
  powershell.exe -NoProfile -Command "Compress-Archive -Path '$WIN_STAGE\\red4ext', '$WIN_STAGE\\r6' -DestinationPath '$WIN_OUT' -Force"
else
  echo "Error: No zip tool found (install 'zip' or 'python3')." >&2
  exit 1
fi

echo "Created ready-to-install archive: $OUT_ZIP"
