# KeyGridMapper

キーボード操作とマウス／タッチ操作の両方に対応した、3DダンジョンRPG向けの2D/3Dグリッドマッパーです。

俯瞰（2D）と主観（3Dワイヤーフレーム／ポリゴン）の即時切り替え、2タッチでの特殊壁配置、テレポーテーション相対座標・階差計測、矩形コピー／カット＆90度回転貼り付け、PNG画像出力、日本語メモ入力に対応しています。また、フローティングの床パレット・壁パレット・3D MOVE設定パレットおよび3D画面上の直接クリック／ドラッグ操作もサポートしています。

## 🎯 開発目的

Linux化したポメラ（Pomera DM250）やスマートフォンなど、画面サイズが限られた小型端末でも軽快に3DダンジョンRPGのマッピングを行える環境を目指して開発しました。

キーボード操作だけでもすべての操作が完結する設計をベースにしつつ、マウスやタッチのみでも3D画面の直接操作・フローティングパレット・各種メニューによって主要な移動・編集・設定を行えるように拡張しています。

## 🌐 Web版（ブラウザで今すぐ使う）

インストール不要でブラウザ上から直接動作します。マップデータはブラウザ内（IndexedDB）に自動保存されるほか、画面上部のボタンから `.kgm` ファイルのインポート／エクスポート、および現在階層の PNG 画像出力に対応しています。また、`0` キーで **通常表示 ↔ 全画面表示** を切り替えでき、`h` キーから上部ヘッダーの高さ・上部余白（`-60px`〜`+160px`）を端末のカメラホールやノッチに合わせて微調整できます（調整したヘッダー余白・カラーテーマ・表示言語・`↓`動作設定はブラウザの `localStorage` に自動保存されます）。スマートフォンの縦画面では上下分割レイアウトへ自動で切り替わります。

- **公開URL:** [https://k8roid.github.io/KeyGridMapper/](https://k8roid.github.io/KeyGridMapper/)

## 📦 ファイル構成

```
KeyGridMapper/
├── kgmap.c          # 共通ソースコード (ローカル版: Linux / Windows、Web版: Emscripten)
├── tile_icons.h     # 2D/3D床タイル用ドット絵アイコン定義
├── shell.html       # Web版用HTMLシェル（日本語IMEオーバーレイ・KGM/PNG入出力・終了画面）
├── font.ttf         # デフォルトフォント
├── update.sh        # Web版ビルド＆GitHub Pagesデプロイ用スクリプト
└── docs/            # GitHub Pages 公開用ビルド成果物 (index.html, .js, .wasm, .data)
```

## 🛠️ ビルド方法（ローカル版：Pomera DM250 / Linux / Windows）

### フォントの変更・カスタマイズ

同梱の **`font.ttf`** を差し替えるだけで好みの TrueType フォントを使えます。

- **ローカル版**: 実行ファイルと同じディレクトリ（またはカレントディレクトリ）の **`font.ttf`** を最優先で読み込みます。`font.ttf` を削除した場合は OS 標準の日本語フォント（Noto Sans CJK / メイリオ等）を自動検出して使用します。
- **Web版**: プロジェクトルートの **`font.ttf`** を差し替えてからビルド（`--preload-file font.ttf`）すると、ブラウザ版の表示フォントとして仮想ファイルシステムに同梱されます。

### 1. Pomera DM250 / Debian・Ubuntu 系 Linux

`libsdl2-dev` および `libsdl2-ttf-dev` が導入された環境でコンパイルします（日本語フォント `font.ttf` はリポジトリに同梱されています）。

```bash
git clone --depth 1 -c http.version=HTTP/1.1 https://github.com/k8roid/KeyGridMapper.git
cd KeyGridMapper
gcc -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 kgmap.c -o kgmap $(sdl2-config --cflags --libs) -lSDL2_ttf
```

**起動方法（X11 環境上から実行）:**
```bash
./kgmap
# またはファイル指定で起動
./kgmap dungeon1.kgm
```

> **Pomera DM250 実行時の自動調整:** デバイスツリーまたはホスト名から Pomera 環境を検出すると、動作の軽量化および誤入力防止のため、マウス操作の無効化・マウスカーソルの非表示・`Shift` 押下中の `Esc` 無視（高速な `Shift`+矢印入力時の誤発生対策）が自動で有効になります。一時的にマウス操作を有効化したい場合は `KGMAP_NO_MOUSE=0 ./kgmap` で起動してください。

**X11（Xfce 等）のアプリケーションメニューへ登録する場合:**
メニューから直接起動する場合でも同梱の `font.ttf` や保存データを正しく参照できるよう、`Path` にビルドしたディレクトリを指定した `.desktop` ファイルを作成します（以下は `~/src/KeyGridMapper` に配置した例です）。

```bash
mkdir -p ~/.local/share/applications
cat << 'DESKTOP' > ~/.local/share/applications/keygridmapper.desktop
[Desktop Entry]
Type=Application
Name=KeyGridMapper
Comment=2D/3D Grid Mapper for Dungeon RPGs
Exec=$HOME/src/KeyGridMapper/kgmap
Path=$HOME/src/KeyGridMapper
Icon=applications-games
Terminal=false
Categories=Game;Utility;
DESKTOP
chmod +x ~/.local/share/applications/keygridmapper.desktop
update-desktop-database ~/.local/share/applications 2>/dev/null || true
```

### 2. Windows (MSYS2 UCRT64)

```bash
pacman -S --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-SDL2_ttf
gcc -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 kgmap.c -o kgmap.exe $(sdl2-config --cflags --libs) -lSDL2_ttf -mwindows
```

## 🚀 Web版のビルドとデプロイ (Emscripten)

MSYS2 UCRT64 等の Emscripten 環境で `update.sh` を実行すると、ビルドから `docs/` へのコピー、GitHub へのプッシュまで自動で行われます。

```bash
./update.sh "コミットメッセージ"
```

手動でコンパイルする場合は以下のコマンドを使用します（Web版ではブラウザ内で完結させるため `font.ttf` を仮想ファイルシステムへ同梱します）。

```bash
source /ucrt64/etc/profile.d/emscripten.sh
emcc -O1 kgmap.c -o index.html \
  --shell-file shell.html \
  --preload-file font.ttf \
  -sUSE_SDL=2 \
  -sUSE_SDL_TTF=2 \
  -sALLOW_MEMORY_GROWTH=1 \
  -sFORCE_FILESYSTEM=1 \
  -lidbfs.js \
  -sEXPORTED_FUNCTIONS='["_main","_on_web_import_complete","_on_web_export_request","_on_web_export_png_request","_on_web_idbfs_ready","_on_web_text_submit","_on_web_text_cancel","_on_web_fullscreen_exited"]' \
  -sEXPORTED_RUNTIME_METHODS='["ccall","UTF8ToString","FS","IDBFS"]'
```

## 🖱️ マウス・タッチ操作とフローティングパレット

### 3D画面での直接操作

3Dビュー上の描画枠に合わせて操作ゾーンが割り当てられており、**マウスを離したタイミング**で確定します。

- **クリック／タップ操作**:
  - **上端（奥の壁枠より上）**: 前進
  - **左右端**: 左旋回 / 右旋回
  - **下端（床面の下側）**: `x` キー設定に応じた後ろ動作（後退［向き維持］／振り返って後退／後ろを向く［反転］）
  - **正面の壁枠内**: 前壁の設置／切替
  - **左右の壁枠**: 左壁・右壁の設置／切替
  - **床面（奥の壁枠より下の上側）**: 床タイル・踏破色等の適用
- **ドラッグ／スワイプ移動**: 3D画面を押したまま **28px 以上** 上下左右へドラッグして離すと、それぞれ **前進・後ろ動作・左旋回・右旋回** として処理され、移動直後に中央へ該当方向の矢印アイコンが一瞬表示されます。

### フローティングパレット（「その他メニュー」から表示）

マップ外をクリック／タップすると開く「その他メニュー」から、以下のフローティングウィンドウを表示・ドラッグ移動できます。

- **床パレット**: 踏破色ON・現在地移動（左上で自動踏破 `v` と同期）／各種消去（床のみ・床＆壁・踏破色）／階段・ワープ・トラップ・コンベアなどの床タイル／メモ入力（`M`）を選択できます。
- **壁パレット**: 通常壁（初期状態 `WALL_NONE` に復帰）／扉／隠し扉／鍵付き扉／鉄格子／閂扉／一方通行を選択できます。同一種別の壁に重ねて適用すると循環切替します。
  - パレット項目は **右クリック／ダブルクリック／長押し** で **ピン留め（赤枠ハイライト）** でき、固定中は配置後も同じブラシを維持します。非固定の項目は配置後にデフォルト状態へ自動で戻ります。
- **3D MOVE設定 (`3D MOVE設定` / `3D MOVE CFG`)**: 3D移動に関する3つの設定（`n`: 壁すり抜け ON/OFF、`v`: 自動踏破 ON/OFF、`x`: ↓動作の3種循環［後退(向き維持) / 反転後退 / 反転］）をアイコンボタンで切り替えられます。
- **2Dマップ上の削除操作**: 床や壁に対するダブルクリック／長押し／右クリックは削除アクション（床は壁を保持したまま消去、壁は該当エッジを消去）に統一されています。

### フローティングウィンドウ（2Dマップ / 3Dビュー別窓表示）
その他メニューから **2Dマップ** および **3Dビュー** を別窓（フローティングウィンドウ）として切り離して表示できます。

- **移動**: タイトルバーをドラッグ
- **サイズ変更**: ウィンドウ右下のグリップをドラッグ
- **閉じる / 元に戻す**: 右上の `x` ボタン（元の固定位置に復帰）
- **窓内操作**: 別窓表示中も 2D グリッドのクリック／ホバー、および 3D ビュー内のクリック／ドラッグによる移動・壁／床設置が可能
- 窓の操作中は背後のメニューやグリッドへの入力貫通を抑止

## ⌨️ 操作キー一覧

### 基本移動・視点切替

| キー | 俯瞰モード (2D) | 主観モード (3D) |
| :--- | :--- | :--- |
| `↑` `↓` `←` `→` | カーソル移動（マップ端でループ・移動方向へ向きも更新。`Ctrl`+`矢印` で向きを変えずに位置のみ移動） | 前進 / 後退 / 左旋回 / 右旋回 |
| `/` / `\`（または主観時 `Ctrl`+`←`/`→`） | 左旋回 / 右旋回（3D画面表示中はカーソルを `□`＋小さめの正三角形 `▲` で重ね表示） | 左へ平行移動 / 右へ平行移動（カニ歩き） |
| `x` | `↓`動作設定の3種循環切替（後退［向き維持］ → 振り返って後退 → 後ろを向く［反転］。設定は自動保存） | 同左（3D画面クリック・ドラッグにも反映） |
| `PageUp` / `<` (`,`) | 上の階層へ移動 (`B1F`〜`B20F`) | 同左 |
| `PageDown` / `>` (`.`) | 下の階層へ移動 (`B1F`〜`B20F`) | 同左 |
| `Tab` | 主観モードへ切替（初期表示：3D画面） | 俯瞰モードへ切替（初期表示：操作キーヘルプ） |
| `n` | - | 壁すり抜け判定の ON / OFF 切替 |
| `v` | - | 移動したマスの自動踏破塗り ON / OFF 切替（床パレット左上と同期） |

### 壁・床の配置（2タッチ操作）

| キー | 機能 |
| :--- | :--- |
| `Shift` + `矢印` | 通常壁の設置 / 既存の壁（特殊壁含む）の消去 |
| `d` → `矢印` | **扉**を設置（すでに扉がある壁に実行すると **扉 ↔ 隠し扉** を循環） |
| `b` → `矢印` | **閂扉（Barred Door）**を設置（1回目：向こう側に閂がある状態、2回目：こちら側に閂がある状態に反転。主観モード時、こちら側の閂は通行可、向こう側の閂は相手側マスが踏破済みなら解除済みとして通行可） |
| `l` → `矢印` | **鍵付き扉（Locked Door）**を設置（主観モード時、進む先のマスが踏破済みならそのまま通行可、未踏破なら確認メッセージを表示） |
| `o` → `矢印` | **一方通行**を設置（すでに一方通行がある壁に実行すると向きを反転） |
| `i` → `矢印` | **鉄格子**を設置 |
| `c` → `矢印` | **コンベア**を設置（矢印の向きに進行方向を設定） |

### 床イベント・マーカー設置

| キー | 機能（押すたびに巡回切替 → 解除） |
| :--- | :--- |
| `Space` | 踏破済み背景色の ON / OFF |
| `f` | 上り階段 → 下り階段 → エレベーター |
| `p` | ピット（落とし穴） → シュート |
| `e` | 玄室（エンカウント） → イベント床 |
| `w` | ワープ床の設置（ワープ先座標を選択して `Enter` で確定） |
| `z` | ダークゾーン |
| `r` | 石（ソリッドロック） |
| `a` | 魔法禁止床 |
| `s` | 回転床（スピナー） → スイッチ |
| `m` | メッセージ床 |
| `Backspace` | 現在セルの床記号・踏破色・ワープ先・メモのみを消去（四方の壁は保持） |
| `Delete` | 現在セルの踏破状態・床記号・ワープ先・メモ・四方の壁をすべて消去 |

### 計測・メモ・編集・ファイル管理

| キー | 機能 |
| :--- | :--- |
| `Enter` | 現在セルのメモを編集（日本語入力対応） |
| `t` | **テレポーテーション計測モード**（起点からテレポート先の座標・階差を計測し、未踏破セルへの着地警告を表示。`Enter` で `y`/`n` 確認後に現在位置を転送先へ移動、`Esc`/`t` で起点へ復帰） |
| `Ctrl` + `z` / `Ctrl` + `y` | 元に戻す (Undo) / やり直す (Redo) |
| `Ctrl` + `c` / `Ctrl` + `x` | *(俯瞰モードのみ)* 矩形範囲選択（コピー / カット）→ `矢印` で範囲選択（マップ端ループ対応）、`Enter` で確定後に貼り付け位置選択へ自動遷移（貼付中は `l`/`r` で90度回転・壁方位および範囲内ワープ先の相対再計算対応、`Enter` で貼付実行） |
| `Ctrl` + `v` | *(俯瞰モードのみ)* 保持中のコピー／カットデータを再度貼り付け（貼付位置移動・`l`/`r` で90度回転・`Enter` で確定） |
| `Ctrl` + `p` | 現在階層の2Dマップを PNG 画像（`<ファイル名>_B<階層>F.png`）として出力（Web版はヘッダーの「PNG出力」ボタンでも実行可能） |
| `1` | 表示言語の切替（日本語 / English） |
| `2` | ダンジョン管理メニュー（1ファイル最大20ダンジョン：切替 / 名前変更 / 新規追加 / 削除 / 1〜最後まで順番指定で並替 / 別ファイルへコピー・移動［ローカル版のみ］。次回起動時は前回のファイル＆ダンジョンを優先読込） |
| `3` | 3D画面と操作キーヘルプの表示切替（俯瞰モードでは直前のカーソル移動方向・初期北向きを表示） |
| `4` / `Ctrl` + `Shift` + `s` | 名前を付けて保存 (Save As) |
| `5` / `Ctrl` + `s` | 上書き保存 (Save) |
| `6` / `Ctrl` + `l` | 保存済みマップの読み込み（`↑`/`↓` で選択、`Delete` で確認付き削除、`F2` でファイル名変更、Web版は `Tab` で日本語IME入力バーを起動） |
| `7` | カラーテーマ切替（Dark / Light / Sepia / Green CRT / High Contrast。選択したテーマ・言語は自動保存） |
| `8` | 初期化メニュー（「現在階層のマップ削除 / 現在階層の踏破済み削除 / 全階層のマップ削除 / 全階層の踏破済み削除 / キャンセル」を選択し、確認モーダルで `y` で実行） |
| `9` | マップサイズの変更（サブウィンドウで `16x16` / `20x20` / `24x24` を `↑`/`↓` ループ選択して `Enter` で決定） |
| `0` | フルスクリーン表示切替 |
| `g` | *(ローカル版のみ)* `.kgm` ファイルの保存・読込先フォルダを変更（設定は `kgmap_dir.cfg` に永続化され、起動時に読込不可の場合はデフォルトフォルダへ自動復帰） |
| `h` | *(Web版のみ)* ヘッダー高さ・上部余白の調整（`↑`/`↓` で `-60px`〜`+160px` 調整、`0`/`r` でリセット、`Enter`/`Esc`/`h` で確定） |
| `Esc` | 待機状態のキャンセル / アプリ終了確認 |

## License

- **Source Code (`kgmap.c`, `tile_icons.h`, `shell.html`, `update.sh`)**: Licensed under the [MIT License](LICENSE).
- **Bundled Font (`font.ttf`)**: Custom version based on [SOROEMONO](https://github.com/qrac/soroemono) by Qrac / QRANOKO (combining JetBrains Mono and BIZ UDGothic, with vertical/position adjustments to prevent descender clipping such as `g`, plus small-size hinting adjustments on `U+5143`), licensed under the [SIL Open Font License 1.1](OFL.txt). / SOROEMONO（JetBrains Mono と BIZ UDGothic を組み合わせたフォント）をベースに、`g` などの下部が切れないよう表示位置を調整し、`U+5143`（「元」）に小サイズ向けヒンティング調整を加えたカスタム版（SIL Open Font License 1.1）。
## モジュール構成 (`src/`)

- `src/kgmap.h`: 共有型・定数・グローバル状態・関数宣言
- `src/tile_icons.h`: タイル用ドット絵データ
- `src/kgmap.c`: マップ操作・履歴・イベント処理・`main`
- `src/io_file.c`: 保存・読込・設定・複数ダンジョン操作・Web 連携
- `src/ui_widgets.c`: ボタン管理・パレット・メニュー・MOVE パッド
- `src/render_common.c`: フォント・テキスト・スプライト・2D 補助描画
- `src/render_main.c`: 全体レイアウト・2D グリッド・モーダル描画
- `src/render_3d.c`: 主観 3D ダンジョン描画
- `src/export_png.c`: PNG エンコード・フロア出力

## ビルド方法

- Windows (MSYS2 UCRT64): `make clean && make`（`kgmap.exe` を生成、`build/` は `.gitignore` 対象）
- Linux / Pomera DM250 (armhf): `make`
- WebAssembly (Emscripten): `./update.sh "<commit message>"` で `docs/` へ出力し、変更ファイルをステージして反映

### 壁・床の配置（2タッチ操作）

| キー | 機能 |
| :--- | :--- |
| `Shift` + `矢印` | 通常壁の設置 / 既存の壁（特殊壁含む）の消去 |
| `d` → `矢印` | **扉**を設置（すでに扉がある壁に実行すると **扉 ↔ 隠し扉** を循環） |
| `b` → `矢印` | **閂扉（Barred Door）**を設置（1回目：向こう側に閂がある状態、2回目：こちら側に閂がある状態に反転。主観モード時、こちら側の閂は通行可、向こう側の閂は相手側マスが踏破済みなら解除済みとして通行可） |
| `l` → `矢印` | **鍵付き扉（Locked Door）**を設置（主観モード時、進む先のマスが踏破済みならそのまま通行可、未踏破なら確認メッセージを表示） |
| `o` → `矢印` | **一方通行**を設置（すでに一方通行がある壁に実行すると向きを反転） |
| `i` → `矢印` | **鉄格子**を設置 |
| `c` → `矢印` | **コンベア**を設置（矢印の向きに進行方向を設定） |

### 床イベント・マーカー設置

| キー | 機能（押すたびに巡回切替 → 解除） |
| :--- | :--- |
| `Space` | 踏破済み背景色の ON / OFF |
| `f` | 上り階段 → 下り階段 → エレベーター |
| `p` | ピット（落とし穴） → シュート |
| `e` | 玄室（エンカウント） → イベント床 |
| `w` | ワープ床の設置（ワープ先座標を選択して `Enter` で確定） |
| `z` | ダークゾーン |
| `r` | 石（ソリッドロック） |
| `a` | 魔法禁止床 |
| `s` | 回転床（スピナー） → スイッチ |
| `m` | メッセージ床 |
| `Backspace` | 現在セルの床記号・踏破色・ワープ先・メモのみを消去（四方の壁は保持） |
| `Delete` | 現在セルの踏破状態・床記号・ワープ先・メモ・四方の壁をすべて消去 |

### 計測・メモ・編集・ファイル管理

| キー | 機能 |
| :--- | :--- |
| `Enter` | 現在セルのメモを編集（日本語入力対応） |
| `t` | **テレポーテーション計測モード**（起点からテレポート先の座標・階差を計測し、未踏破セルへの着地警告を表示。`Enter` で `y`/`n` 確認後に現在位置を転送先へ移動、`Esc`/`t` で起点へ復帰） |
| `Ctrl` + `z` / `Ctrl` + `y` | 元に戻す (Undo) / やり直す (Redo) |
| `Ctrl` + `c` / `Ctrl` + `x` | *(俯瞰モードのみ)* 矩形範囲選択（コピー / カット）→ `矢印` で範囲選択（マップ端ループ対応）、`Enter` で確定後に貼り付け位置選択へ自動遷移（貼付中は `l`/`r` で90度回転・壁方位および範囲内ワープ先の相対再計算対応、`Enter` で貼付実行） |
| `Ctrl` + `v` | *(俯瞰モードのみ)* 保持中のコピー／カットデータを再度貼り付け（貼付位置移動・`l`/`r` で90度回転・`Enter` で確定） |
| `Ctrl` + `p` | 現在階層の2Dマップを PNG 画像（`<ファイル名>_B<階層>F.png`）として出力（Web版はヘッダーの「PNG出力」ボタンでも実行可能） |
| `1` | 表示言語の切替（日本語 / English） |
| `2` | ダンジョン管理メニュー（1ファイル最大20ダンジョン：切替 / 名前変更 / 新規追加 / 削除 / 1〜最後まで順番指定で並替 / 別ファイルへコピー・移動［ローカル版のみ］。次回起動時は前回のファイル＆ダンジョンを優先読込） |
| `3` | 3D画面と操作キーヘルプの表示切替（俯瞰モードでは直前のカーソル移動方向・初期北向きを表示） |
| `4` / `Ctrl` + `Shift` + `s` | 名前を付けて保存 (Save As) |
| `5` / `Ctrl` + `s` | 上書き保存 (Save) |
| `6` / `Ctrl` + `l` | 保存済みマップの読み込み（`↑`/`↓` で選択、`Delete` で確認付き削除、`F2` でファイル名変更、Web版は `Tab` で日本語IME入力バーを起動） |
| `7` | カラーテーマ切替（Dark / Light / Sepia / Green CRT / High Contrast。選択したテーマ・言語は自動保存） |
| `8` | 初期化メニュー（「現在階層のマップ削除 / 現在階層の踏破済み削除 / 全階層のマップ削除 / 全階層の踏破済み削除 / キャンセル」を選択し、確認モーダルで `y` で実行） |
| `9` | マップサイズの変更（サブウィンドウで `16x16` / `20x20` / `24x24` を `↑`/`↓` ループ選択して `Enter` で決定） |
| `0` | フルスクリーン表示切替 |
| `g` | *(ローカル版のみ)* `.kgm` ファイルの保存・読込先フォルダを変更（設定は `kgmap_dir.cfg` に永続化され、起動時に読込不可の場合はデフォルトフォルダへ自動復帰） |
| `h` | *(Web版のみ)* ヘッダー高さ・上部余白の調整（`↑`/`↓` で `-60px`〜`+160px` 調整、`0`/`r` でリセット、`Enter`/`Esc`/`h` で確定） |
| `Esc` | 待機状態のキャンセル / アプリ終了確認 |

## License

- **Source Code (`src/`, `Makefile`, `shell.html`, `update.sh`)**: Licensed under the [MIT License](LICENSE).
- **Bundled Font (`font.ttf`)**: Custom version based on [SOROEMONO](https://github.com/qrac/soroemono) by Qrac / QRANOKO (combining JetBrains Mono and BIZ UDGothic, with vertical/position adjustments to prevent descender clipping such as `g`, plus small-size hinting adjustments on `U+5143`), licensed under the [SIL Open Font License 1.1](OFL.txt). / SOROEMONO（JetBrains Mono と BIZ UDGothic を組み合わせたフォント）をベースに、`g` などの下部が切れないよう表示位置を調整し、`U+5143`（「元」）に小サイズ向けヒンティング調整を加えたカスタム版（SIL Open Font License 1.1）。
