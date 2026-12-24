#!/usr/bin/env bash
set -e

cd "$(dirname "$0")"
if [ -f /ucrt64/etc/profile.d/emscripten.sh ]; then
  source /ucrt64/etc/profile.d/emscripten.sh
elif [ -f "$HOME/emsdk/emsdk_env.sh" ]; then
  source "$HOME/emsdk/emsdk_env.sh" > /dev/null 2>&1
fi

echo "=== 0. Incrementing Web build number ==="
BUILD_NUM=1
if [ -f .build_num ]; then
  BUILD_NUM=$(( $(cat .build_num) + 1 ))
fi
echo "$BUILD_NUM" > .build_num
echo "Build #$BUILD_NUM"

echo "=== 1. Building WebAssembly directly to docs/ ==="
emcc -O1 -Isrc src/kgmap.c src/io_file.c src/ui_widgets.c src/render_common.c src/render_main.c src/export_png.c src/render_3d.c -o docs/index.html \
  --shell-file shell.html \
  --preload-file font.ttf \
  -sUSE_SDL=2 \
  -sUSE_SDL_TTF=2 \
  -sALLOW_MEMORY_GROWTH=1 \
  -sFORCE_FILESYSTEM=1 \
  -lidbfs.js \
  -sEXPORTED_FUNCTIONS='["_main","_on_web_import_complete","_on_web_export_request","_on_web_export_png_request","_on_web_idbfs_ready","_on_web_text_submit","_on_web_text_cancel","_on_web_fullscreen_entered","_on_web_fullscreen_exited"]' \
  -sEXPORTED_RUNTIME_METHODS='["ccall","UTF8ToString","FS","IDBFS"]'

# docs/index.html のヘッダー "KeyGridMapper" の直後に通しナンバーを埋め込む
python3 - "$BUILD_NUM" << 'PY_HTML'
import sys, re
bnum = sys.argv[1]
with open("docs/index.html", "r", encoding="utf-8") as f:
    html = f.read()
html = re.sub(
    r'(<header><strong>KeyGridMapper)(?: #\d+)?(</strong>)',
    rf'\1 #{bnum}\2',
    html,
    count=1
)
with open("docs/index.html", "w", encoding="utf-8", newline="\n") as f:
    f.write(html)
PY_HTML

echo "=== 2. Pushing to GitHub ==="
MSG="${1:-Update KeyGridMapper Web}"
git add src/ Makefile .gitignore shell.html update.sh README.md docs/
git commit -m "$MSG"
git push

echo "=== Done! GitHub Pages will update in 1-2 minutes. ==="
