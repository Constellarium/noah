set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="${1:?built NOAH binary}"
OUT="${2:?output directory}"
APPDIR="$OUT/NOAH.AppDir"

rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$OUT"
cp "$BIN" "$APPDIR/usr/bin/NOAH"
chmod +x "$APPDIR/usr/bin/NOAH"

export ARCH="${ARCH:-x86_64}"
export VERSION="${VERSION:-0.3.5}"
export OUTPUT="$OUT/NOAH-${VERSION}-${ARCH}.AppImage"
export APPIMAGE_EXTRACT_AND_RUN=1

linuxdeploy \
    --appdir "$APPDIR" \
    --executable "$APPDIR/usr/bin/NOAH" \
    --desktop-file "$ROOT/packaging/NOAH.desktop" \
    --icon-file "$ROOT/packaging/NOAH.png"

find "$APPDIR" -type f \( -name 'libc.so*' -o -name 'libm.so*' -o -name 'ld-linux*' \) -delete

appimagetool "$APPDIR" "$OUTPUT"
echo "$OUTPUT"
