#!/usr/bin/env bash
set -e

cd /c/kgmap
source /ucrt64/etc/profile.d/emscripten.sh

echo "=== 1. Building WebAssembly directly to docs/ ==="
emcc -O1 -Isrc src/kgmap.c src/io_file.c src/ui_widgets.c src/render_common.c src/render_main.c src/export_png.c src/render_3d.c -o /c/kgmap/docs/index.html \
  --shell-file shell.html \
  --preload-file font.ttf \
  -sUSE_SDL=2 \
  -sUSE_SDL_TTF=2 \
  -sALLOW_MEMORY_GROWTH=1 \
  -sFORCE_FILESYSTEM=1 \
  -lidbfs.js \
  -sEXPORTED_FUNCTIONS='["_main","_on_web_import_complete","_on_web_export_request","_on_web_export_png_request","_on_web_idbfs_ready","_on_web_text_submit","_on_web_text_cancel","_on_web_fullscreen_entered","_on_web_fullscreen_exited"]' \
  -sEXPORTED_RUNTIME_METHODS='["ccall","UTF8ToString","FS","IDBFS"]'

echo "=== 2. Pushing to GitHub ==="
MSG="${1:-Update KeyGridMapper Web}"
git add src/ Makefile .gitignore shell.html update.sh README.md docs/
git commit -m "$MSG"
git push

echo "=== Done! GitHub Pages will update in 1-2 minutes. ==="
