#!/usr/bin/env bash
set -e

cd /c/kgmap
source /ucrt64/etc/profile.d/emscripten.sh

echo "=== 1. Building WebAssembly ==="
emcc -O1 kgmap_web.c -o index.html \
  --shell-file shell.html \
  --preload-file webfont.ttf \
  -sUSE_SDL=2 \
  -sUSE_SDL_TTF=2 \
  -sALLOW_MEMORY_GROWTH=1 \
  -sFORCE_FILESYSTEM=1 \
  -lidbfs.js \
  -sEXPORTED_FUNCTIONS='["_main","_on_web_import_complete","_on_web_export_request","_on_web_idbfs_ready","_on_web_text_submit","_on_web_text_cancel","_on_web_fullscreen_exited"]' \
  -sEXPORTED_RUNTIME_METHODS='["ccall","UTF8ToString","FS","IDBFS"]'

echo "=== 2. Copying artifacts to docs/ ==="
cp /c/kgmap/index.html /c/kgmap/index.js /c/kgmap/index.wasm /c/kgmap/index.data /c/kgmap/docs/

echo "=== 3. Pushing to GitHub ==="
MSG="${1:-Update KeyGridMapper Web}"
git add kgmap_web.c shell.html update.sh README.md docs/
git commit -m "$MSG"
git push

echo "=== Done! GitHub Pages will update in 1-2 minutes. ==="
