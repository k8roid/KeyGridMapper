#include "kgmap.h"
extern bool tile_rot_suppressed;

/* 画面内クリック可能UIボタン / リスト行のヒットテスト管理 */


UiBtn ui_btns[MAX_UI_BTNS];
int ui_btn_count = 0;

bool clip_select_waiting_first = false;
bool clip_dragging = false;
Uint32 last_load_click_tick = 0;
int last_load_click_idx = -1;

void ui_btns_clear(void) {
    ui_btn_count = 0;
}

void ui_btn_add(SDL_Rect r, int action, int arg) {
    if (ui_btn_count < MAX_UI_BTNS) {
        ui_btns[ui_btn_count].rect = r;
        ui_btns[ui_btn_count].action = action;
        ui_btns[ui_btn_count].arg = arg;
        ui_btn_count++;
    }
}

void draw_ui_button(SDL_Renderer *ren, SDL_Rect r, const char *label,
                           SDL_Color bg, SDL_Color border, SDL_Color txt,
                           int action, int arg) {
    SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(ren, &r);
    SDL_SetRenderDrawColor(ren, border.r, border.g, border.b, 255);
    SDL_RenderDrawRect(ren, &r);
    draw_text_centered(ren, font_sm, label, r.x, r.y, r.w, r.h, txt);
    ui_btn_add(r, action, arg);
}

/* マップ外シングルクリック用「その他メニュー」 */
static int other_menu_px = 0, other_menu_py = 0;
int other_menu_hover = -1;
int other_menu_sub_hover = -1;

int get_other_sub_count(int main_idx) {
    switch (main_idx) {
        case OMENU_VIEW:    return 5;
        case OMENU_FLOOR: return 3;
        case OMENU_EDIT:  return 3;
        case OMENU_FILE:  return 8;
        default:          return 0;
    }
}

const char **get_other_menu_labels(void) {
    static const char *labels_ja[OMENU_COUNT] = {
        "元に戻す",
        "やり直す",
        "床・壁ﾊﾟﾚｯﾄ",
        "2Dﾏｯﾌﾟ別ｳｨﾝﾄﾞｳ",
        "3Dﾋﾞｭｰ別ｳｨﾝﾄﾞｳ",
        "情報ﾊﾟﾈﾙ別ｳｨﾝﾄﾞｳ",
        "ﾍｯﾄﾞｱｯﾌﾟｳｨﾝﾄﾞｳ",
        "設定ｳｨﾝﾄﾞｳ",
        "表示・視点",
        "階層・移動",
        "編集",
        "ﾌｧｲﾙ・ﾃﾞｰﾀ",
        "ﾏｳｽ操作方法一覧"
    };
    static const char *labels_en[OMENU_COUNT] = {
        "Undo",
        "Redo",
        "Floor/Wall Palettes",
        "2D Map Window",
        "3D View Window",
        "Info Panel Window",
        "Head-Up Window",
        "3D Move Config",
        "View",
        "Floor & Move",
        "Edit",
        "File & Data",
        "Mouse Controls"
    };
    return (ui_lang == LANG_JA) ? labels_ja : labels_en;
}

const char **get_other_submenu_labels(int main_idx) {
    static const char *sv_ja[5] = {
        "俯瞰 / 主観モード切替",
        "3Dビュー / ヘルプ表示切替",
        "全画面 / 通常表示切替",
        "カラーテーマ切替",
        "言語切替 (JA / EN)"
    };
    static const char *sv_en[5] = {
        "Overview / 1st-Person",
        "3D View / Help",
        "Fullscreen / Normal",
        "Switch Theme",
        "Language (JA / EN)"
    };
    static const char *sfl_ja[3] = { "上の階層へ", "下の階層へ", "テレポート座標計測" };
    static const char *sfl_en[3] = { "Floor Up", "Floor Down", "Teleport Calc" };
    static const char *sed_ja[3] = { "矩形コピー範囲選択", "矩形カット範囲選択", "貼り付け" };
    static const char *sed_en[3] = { "Copy Area", "Cut Area", "Paste" };
    static const char *sfi_ja[8] = {
        "上書き保存",
        "別名で保存",
        "ファイル読込",
        "PNG出力",
        "ダンジョン管理",
        "マップサイズ変更",
        "初期化メニュー",
#ifdef __EMSCRIPTEN__
        "ヘッダー上余白調整"
#else
        "保存フォルダ変更"
#endif
    };
    static const char *sfi_en[8] = {
        "Save",
        "Save As",
        "Load File",
        "Export PNG",
        "Dungeon Menu",
        "Map Size",
        "Reset Menu",
#ifdef __EMSCRIPTEN__
        "Header Top Padding"
#else
        "Change Save Folder"
#endif
    };
    if (main_idx == OMENU_VIEW)  return (ui_lang == LANG_JA) ? sv_ja  : sv_en;
    if (main_idx == OMENU_FLOOR) return (ui_lang == LANG_JA) ? sfl_ja : sfl_en;
    if (main_idx == OMENU_EDIT)  return (ui_lang == LANG_JA) ? sed_ja : sed_en;
    return (ui_lang == LANG_JA) ? sfi_ja : sfi_en;
}

SDL_Rect get_other_menu_rect(void) {
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    const char **labels = get_other_menu_labels();
    int max_w = 0, arrow_w = 0;
    if (font_sm) {
        TTF_SizeUTF8(font_sm, "▶", &arrow_w, NULL);
        for (int i = 0; i < OMENU_COUNT; i++) {
            int tw = 0;
            TTF_SizeUTF8(font_sm, labels[i], &tw, NULL);
            if (tw > max_w) max_w = tw;
        }
    }
    int mw = max_w + arrow_w + 36;
    if (mw < 168) mw = 168;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (mw > ww - 16) mw = ww - 16;
    int mh = item_h * OMENU_COUNT + 8;
    int mx = other_menu_px - mw / 2;
    int my = other_menu_py - (4 + item_h / 2);
    if (mx + mw > ww - 8) mx = ww - mw - 8;
    if (my + mh > wh - 8) my = wh - mh - 8;
    if (mx < 8) mx = 8;
    if (my < 8) my = 8;
    return (SDL_Rect){ mx, my, mw, mh };
}

SDL_Rect get_other_submenu_rect(int main_idx) {
    SDL_Rect mr = get_other_menu_rect();
    int cnt = get_other_sub_count(main_idx);
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    const char **slabels = get_other_submenu_labels(main_idx);
    int max_w = 0;
    if (font_sm) {
        for (int i = 0; i < cnt; i++) {
            int tw = 0;
            TTF_SizeUTF8(font_sm, slabels[i], &tw, NULL);
            if (tw > max_w) max_w = tw;
        }
    }
    int sw = max_w + 24;
    if (sw < 168) sw = 168;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (sw > ww - 16) sw = ww - 16;
    int sh = item_h * cnt + 8;
    int sx = mr.x + mr.w;
    int sy = mr.y + 4 + main_idx * item_h;
    if (sx + sw > ww - 8) sx = mr.x - sw;
    if (sy + sh > wh - 8) sy = wh - sh - 8;
    if (sx < 8) sx = 8;
    if (sy < 8) sy = 8;
    return (SDL_Rect){ sx, sy, sw, sh };
}

void open_other_menu(int px, int py) {
    other_menu_open = true;
    other_menu_px = px;
    other_menu_py = py;
    other_menu_hover = -1;
    other_menu_sub_hover = -1;
    needs_redraw = true;
}

void close_other_menu(void) {
    if (other_menu_open) {
        other_menu_open = false;
        other_menu_hover = -1;
        other_menu_sub_hover = -1;
        needs_redraw = true;
    }
}

void update_other_menu_hover(int mx, int my) {
    if (!other_menu_open) return;
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect mr = get_other_menu_rect();
    int old_h = other_menu_hover;
    int old_s = other_menu_sub_hover;

    int sub_cnt = get_other_sub_count(other_menu_hover);
    if (sub_cnt > 0) {
        SDL_Rect sr = get_other_submenu_rect(other_menu_hover);
        if (mx >= sr.x && mx < sr.x + sr.w && my >= sr.y && my < sr.y + sr.h) {
            int si = (my - (sr.y + 4)) / item_h;
            if (si >= 0 && si < sub_cnt) {
                other_menu_sub_hover = si;
                if (old_s != other_menu_sub_hover) needs_redraw = true;
                return;
            }
        }
        int bx0 = (mr.x < sr.x ? mr.x : sr.x);
        int bx1 = (mr.x + mr.w > sr.x + sr.w ? mr.x + mr.w : sr.x + sr.w);
        int by0 = sr.y - 6;
        int by1 = sr.y + sr.h + 6;
        if (mx >= bx0 && mx < bx1 && my >= by0 && my < by1 &&
            !(mx >= mr.x && mx < mr.x + mr.w && my >= mr.y && my < mr.y + mr.h)) {
            other_menu_sub_hover = -1;
            if (old_s != other_menu_sub_hover) needs_redraw = true;
            return;
        }
    }

    other_menu_sub_hover = -1;
    if (mx >= mr.x && mx < mr.x + mr.w && my >= mr.y && my < mr.y + mr.h) {
        int mi = (my - (mr.y + 4)) / item_h;
        other_menu_hover = (mi >= 0 && mi < OMENU_COUNT) ? mi : -1;
    } else {
        other_menu_hover = -1;
    }
    if (old_h != other_menu_hover || old_s != other_menu_sub_hover) needs_redraw = true;
}

/* =========================================================================
 * フローティング床パレット・壁パレット
 * ========================================================================= */
bool floor_palette_open = false;
int floor_pal_x = 40, floor_pal_y = 60;
int floor_pal_hover = -1;
bool floor_pal_dragging = false;
int floor_pal_drag_ox = 0, floor_pal_drag_oy = 0;
float floor_pal_scale = 1.0f;
float wall_pal_scale = 1.0f;
int floor_pal_w = 232, floor_pal_h = 200;
int wall_pal_w = 180, wall_pal_h = 156;

static void calc_best_pal_layout(int count, int area_w, int area_h, int *out_cols, int *out_rows, int *out_cell) {
    if (area_w < 20) area_w = 20;
    if (area_h < 20) area_h = 20;
    int best_cols = 1, best_rows = count, best_cell = 20;
    bool found_fit = false;
    for (int c = 1; c <= count; c++) {
        int r = (count + c - 1) / c;
        int cw = area_w / c;
        int ch = area_h / r;
        int cell = (cw < ch) ? cw : ch;
        if (cell >= 20) {
            if (!found_fit || cell > best_cell) {
                found_fit = true;
                best_cell = cell;
                best_cols = c;
                best_rows = r;
            }
        }
    }
    /* どの列数でも cell>=20 で枠に収まらない場合、指定された高さ area_h に収まる最小の列数へ逃がす */
    if (!found_fit) {
        int max_rows = area_h / 20;
        if (max_rows < 1) max_rows = 1;
        best_cols = (count + max_rows - 1) / max_rows;
        if (best_cols < 1) best_cols = 1;
        if (best_cols > count) best_cols = count;
        best_rows = (count + best_cols - 1) / best_cols;
        best_cell = 20;
    }
    if (best_cell < 20) best_cell = 20;
    if (best_cell > 72) best_cell = 72;
    if (out_cols) *out_cols = best_cols;
    if (out_rows) *out_rows = best_rows;
    if (out_cell) *out_cell = best_cell;
}
bool floor_pal_resizing = false;
bool wall_pal_resizing = false;
int pal_resize_start_x = 0, pal_resize_start_y = 0;
float pal_resize_start_scale = 1.0f;
SDL_Rect floor_pal_resize_rect = { 0, 0, 0, 0 };
SDL_Rect floor_pal_resize_l_rect = { 0, 0, 0, 0 };
bool floor_pal_resizing_left = false;
SDL_Rect wall_pal_resize_rect = { 0, 0, 0, 0 };
SDL_Rect wall_pal_resize_l_rect = { 0, 0, 0, 0 };
bool wall_pal_resizing_left = false;
SDL_Rect floor_pal_cfg_rect = { 0, 0, 0, 0 };
SDL_Rect wall_pal_cfg_rect = { 0, 0, 0, 0 };
SDL_Rect floor_pal_ok_rect = { 0, 0, 0, 0 };
SDL_Rect wall_pal_ok_rect = { 0, 0, 0, 0 };
uint32_t floor_pal_mask_backup = 0;
uint32_t wall_pal_mask_backup = 0;
bool floor_pal_edit_mode = false;
bool wall_pal_edit_mode = false;
uint32_t floor_pal_hidden_mask = 0;
uint32_t wall_pal_hidden_mask = 0;
static bool pal_cfg_loaded = false;

void save_pal_visibility_cfg(void) {
    /* 設定ファイル保存は廃止 */
}

void load_pal_visibility_cfg(void) {
    /* 設定ファイル読み込みは廃止（メモリ上の非表示設定はそのまま維持） */
    pal_cfg_loaded = true;
}

static bool is_floor_pal_sub_item(int i) {
    FloorPalItem it = FLOOR_PAL_ITEMS[i];
    if (it.kind == FBRUSH_CLEAR_ALL) return true;
    if (it.kind == FBRUSH_TILE && (it.tile == TILE_STAIR_DN || it.tile == TILE_CHUTE ||
        it.tile == TILE_CONV_E || it.tile == TILE_CONV_S || it.tile == TILE_CONV_W)) return true;
    return false;
}

static void draw_quad_tri_outline(SDL_Renderer *ren, SDL_Rect ir, int dir, SDL_Color col, int thick) {
    /* dir: 0=N(上), 1=E(右), 2=S(下), 3=W(左) */
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, col.a);
    int x1 = ir.x, y1 = ir.y;
    int x2 = ir.x + ir.w - 1, y2 = ir.y + ir.h - 1;
    int cx = ir.x + ir.w / 2;
    int cy = ir.y + ir.h / 2;
    for (int t = 0; t < thick; t++) {
        if (dir == 0) {
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, x2 - t, y1 + t);
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, cx, cy - t);
            SDL_RenderDrawLine(ren, x2 - t, y1 + t, cx, cy - t);
        } else if (dir == 1) {
            SDL_RenderDrawLine(ren, x2 - t, y1 + t, x2 - t, y2 - t);
            SDL_RenderDrawLine(ren, x2 - t, y1 + t, cx + t, cy);
            SDL_RenderDrawLine(ren, x2 - t, y2 - t, cx + t, cy);
        } else if (dir == 2) {
            SDL_RenderDrawLine(ren, x1 + t, y2 - t, x2 - t, y2 - t);
            SDL_RenderDrawLine(ren, x1 + t, y2 - t, cx, cy + t);
            SDL_RenderDrawLine(ren, x2 - t, y2 - t, cx, cy + t);
        } else {
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, x1 + t, y2 - t);
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, cx - t, cy);
            SDL_RenderDrawLine(ren, x1 + t, y2 - t, cx - t, cy);
        }
    }
}

static void draw_eraser_icon(SDL_Renderer *ren, int cx, int cy, int size, SDL_Color fill_col, SDL_Color edge_col) {
    (void)edge_col;
    int rw = size + 6;
    if (rw < 22) rw = 22;
    int rh = (rw * 5) / 9;
    if (rh < 12) rh = 12;
    int x0 = cx - rw / 2;
    int y0 = cy - rh / 2;

    /* 左側の白いゴム本体（露出部分） */
    int tip_w = rw / 4;
    if (tip_w < 5) tip_w = 5;
    SDL_Rect tip = { x0, y0, tip_w + 1, rh };
    SDL_SetRenderDrawColor(ren, fill_col.r, fill_col.g, fill_col.b, fill_col.a);
    SDL_RenderFillRect(ren, &tip);
    /* ゴムの落ち影（右・下を少し暗く） */
    SDL_SetRenderDrawColor(ren, 210, 214, 222, 255);
    SDL_RenderDrawLine(ren, x0, y0 + rh - 1, x0 + tip_w, y0 + rh - 1);

    /* 右側の紙スリーブ（青・白・黒の3色帯） */
    int sx = x0 + tip_w;
    int sw = rw - tip_w;
    int h1 = rh / 3;
    int h2 = rh / 3;
    int h3 = rh - h1 - h2;

    SDL_Rect r_blue  = { sx, y0, sw, h1 };
    SDL_Rect r_white = { sx, y0 + h1, sw, h2 };
    SDL_Rect r_black = { sx, y0 + h1 + h2, sw, h3 };

    SDL_SetRenderDrawColor(ren, 22, 46, 138, 255);
    SDL_RenderFillRect(ren, &r_blue);
    SDL_SetRenderDrawColor(ren, 248, 248, 250, 255);
    SDL_RenderFillRect(ren, &r_white);
    SDL_SetRenderDrawColor(ren, 22, 24, 28, 255);
    SDL_RenderFillRect(ren, &r_black);

    /* スリーブ左端の上下角に小さな切り欠き表現 */
    SDL_SetRenderDrawColor(ren, fill_col.r, fill_col.g, fill_col.b, fill_col.a);
    SDL_RenderDrawPoint(ren, sx, y0);
    SDL_RenderDrawPoint(ren, sx, y0 + rh - 1);

    /* スリーブ全体の薄い輪郭（黒背景に溶け込まないようにする） */
    SDL_SetRenderDrawColor(ren, 120, 128, 145, 255);
    SDL_RenderDrawRect(ren, &(SDL_Rect){ sx, y0, sw, rh });
    /* 白ゴム左・上下の薄い輪郭 */
    SDL_RenderDrawLine(ren, x0, y0, sx, y0);
    SDL_RenderDrawLine(ren, x0, y0 + rh - 1, sx, y0 + rh - 1);
    SDL_RenderDrawLine(ren, x0, y0, x0, y0 + rh - 1);
}

static int get_visible_floor_pal_count(void) {
    int cnt = 0;
    for (int i = 0; i < FLOOR_PAL_COUNT; i++) {
        if (is_floor_pal_sub_item(i)) continue;
        if (floor_pal_edit_mode || i == 0 || !(floor_pal_hidden_mask & (1u << i))) cnt++;
    }
    return cnt > 0 ? cnt : 1;
}

static int get_visible_wall_pal_count(void) {
    int cnt = 0;
    for (int i = 0; i < WALL_PAL_COUNT; i++) {
        if (i == 7 || i == 9) continue; /* 6+7, 8+9 は1セルに統合 */
        if (wall_pal_edit_mode || i == 0 || !(wall_pal_hidden_mask & (1u << i))) cnt++;
    }
    return cnt > 0 ? cnt : 1;
}

static int slot_to_floor_pal_idx(int slot) {
    int cur = 0;
    for (int i = 0; i < FLOOR_PAL_COUNT; i++) {
        if (is_floor_pal_sub_item(i)) continue;
        if (floor_pal_edit_mode || i == 0 || !(floor_pal_hidden_mask & (1u << i))) {
            if (cur == slot) return i;
            cur++;
        }
    }
    return -1;
}

static int slot_to_wall_pal_idx(int slot) {
    int cur = 0;
    for (int i = 0; i < WALL_PAL_COUNT; i++) {
        if (i == 7 || i == 9) continue;
        if (wall_pal_edit_mode || i == 0 || !(wall_pal_hidden_mask & (1u << i))) {
            if (cur == slot) return i;
            cur++;
        }
    }
    return -1;
}

static void draw_wrench_icon(SDL_Renderer *ren, SDL_Rect r, SDL_Color col) {
    static const char *const glyph[14] = {
        "        ####  ",
        "       ####   ",
        "      ####  # ",
        "      ###  ## ",
        "      ### ### ",
        "      ####### ",
        "     ######## ",
        "    ######    ",
        "   #####      ",
        "  #####       ",
        " #####        ",
        "## ##         ",
        "## ##         ",
        " ###          "
    };
    int ox = r.x + (r.w - 14) / 2;
    int oy = r.y + (r.h - 14) / 2;
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, col.a);
    for (int y = 0; y < 14; y++) {
        for (int x = 0; x < 14; x++) {
            if (glyph[y][x] == '#') {
                SDL_RenderDrawPoint(ren, ox + x, oy + y);
            }
        }
    }
}

static void draw_tri_outline(SDL_Renderer *ren, SDL_Rect ir, bool upper_right, SDL_Color col, int thick) {
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, col.a);
    int x1 = ir.x, y1 = ir.y;
    int x2 = ir.x + ir.w - 1, y2 = ir.y + ir.h - 1;
    for (int t = 0; t < thick; t++) {
        if (upper_right) {
            /* 右上三角: (x1,y1) -> (x2,y1) -> (x2,y2) -> (x1,y1) */
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, x2 - t, y1 + t);
            SDL_RenderDrawLine(ren, x2 - t, y1 + t, x2 - t, y2 - t);
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, x2 - t, y2 - t);
        } else {
            /* 左下三角: (x1,y1) -> (x1,y2) -> (x2,y2) -> (x1,y1) */
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, x1 + t, y2 - t);
            SDL_RenderDrawLine(ren, x1 + t, y2 - t, x2 - t, y2 - t);
            SDL_RenderDrawLine(ren, x1 + t, y1 + t, x2 - t, y2 - t);
        }
    }
}

static void draw_hidden_cross_overlay(SDL_Renderer *ren, SDL_Rect ir) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 150);
    SDL_RenderFillRect(ren, &ir);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(ren, 235, 70, 70, 255);
    int p = 5;
    SDL_RenderDrawLine(ren, ir.x + p, ir.y + p, ir.x + ir.w - p, ir.y + ir.h - p);
    SDL_RenderDrawLine(ren, ir.x + p + 1, ir.y + p, ir.x + ir.w - p, ir.y + ir.h - p - 1);
    SDL_RenderDrawLine(ren, ir.x + ir.w - p, ir.y + p, ir.x + p, ir.y + ir.h - p);
    SDL_RenderDrawLine(ren, ir.x + ir.w - p - 1, ir.y + p, ir.x + p, ir.y + ir.h - p - 1);
}


bool wall_palette_open = false;
bool floor_pal_ghost = false;
bool wall_pal_ghost = false;
bool move_pad_ghost = false;
bool info_float_ghost = false;

void set_all_pal_ghost(bool v) {
    floor_pal_ghost = v;
    wall_pal_ghost = v;
    move_pad_ghost = v;
    info_float_ghost = v;
}
int wall_pal_x = 300, wall_pal_y = 60;
int wall_pal_hover = -1;
bool wall_pal_dragging = false;
int wall_pal_drag_ox = 0, wall_pal_drag_oy = 0;


const FloorPalItem FLOOR_PAL_ITEMS[] = {
    { FBRUSH_VISITED,       TILE_NONE },
    { FBRUSH_CLEAR,         TILE_NONE },
    { FBRUSH_CLEAR_ALL,     TILE_NONE },
    { FBRUSH_CLEAR_VISITED, TILE_NONE },
    { FBRUSH_TILE,          TILE_ENEMY },
    { FBRUSH_TILE,          TILE_EVENT },
    { FBRUSH_TILE,          TILE_STAIR_UP },
    { FBRUSH_TILE,          TILE_STAIR_DN },
    { FBRUSH_TILE,          TILE_ELEVATOR },
    { FBRUSH_TILE,          TILE_PIT },
    { FBRUSH_TILE,          TILE_CHUTE },
    { FBRUSH_TILE,          TILE_WARP },
    { FBRUSH_TILE,          TILE_DARK },
    { FBRUSH_TILE,          TILE_MSG },
    { FBRUSH_MEMO,          TILE_NONE },
    { FBRUSH_TILE,          TILE_CONV_N },
    { FBRUSH_TILE,          TILE_CONV_E },
    { FBRUSH_TILE,          TILE_CONV_S },
    { FBRUSH_TILE,          TILE_CONV_W },
    { FBRUSH_TILE,          TILE_SPINNER },
    { FBRUSH_TILE,          TILE_SWITCH },
    { FBRUSH_TILE,          TILE_ANTIMAGIC },
    { FBRUSH_TILE,          TILE_ROCK }
};

const uint8_t WALL_PAL_ITEMS[] = {
    WALL_SOLID,
    WALL_DOOR,
    WALL_SECRET,
    WALL_LOCKED,
    WALL_INVISIBLE,
    WALL_GRATE,
    WALL_BARRED_POS,
    WALL_BARRED_NEG,
    WALL_ONEWAY_POS,
    WALL_ONEWAY_NEG
};


void ensure_float_visible_on_open(int id) {
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    SDL_Rect box = { 0, 0, 0, 0 };
    int *px = NULL, *py = NULL;
    int *pw = NULL, *ph = NULL;
    int def_w = 0, def_h = 0;
    if (id == FWIN_FLOOR_PAL) {
        get_floor_pal_rect(&box, NULL, NULL, NULL, NULL, NULL, NULL);
        px = &floor_pal_x;
        py = &floor_pal_y;
    } else if (id == FWIN_WALL_PAL) {
        get_wall_pal_rect(&box, NULL, NULL, NULL, NULL, NULL, NULL);
        px = &wall_pal_x;
        py = &wall_pal_y;
    } else if (id == FWIN_MOVE_PAD) {
        get_move_pad_rect(&box, NULL, NULL, NULL);
        px = &move_pad_x;
        py = &move_pad_y;
    } else if (id == FWIN_HEADUP) {
        get_headup_float_rects(&box, NULL, NULL, NULL);
        px = &headup_float_x;
        py = &headup_float_y;
        pw = &headup_float_w;
    } else if (id == FWIN_INFO) {
        get_info_float_rects(&box, NULL, NULL, NULL);
        px = &info_float_x;
        py = &info_float_y;
        pw = &info_float_w;
        ph = &info_float_h;
        def_w = 260;
        def_h = 278;
        if (*px < 0 || *px + box.w > ww) *px = (ww - box.w) / 2;
        if (*py < 0 || *py + box.h > wh) *py = (wh - box.h) / 2;
        if (*px < 0) *px = 0;
        if (*py < 0) *py = 0;
        if (*px + *pw > ww || *py + *ph > wh) {
            *pw = def_w;
            *ph = def_h;
        }
    } else if (id == FWIN_2D) {
        px = &map2d_float_x;
        py = &map2d_float_y;
        pw = &map2d_float_w;
        ph = &map2d_float_h;
        def_w = 420;
        def_h = 444;
        if (*px + *pw > ww || *py + *ph > wh) {
            *pw = def_w;
            *ph = def_h;
        }
        box.w = *pw;
        box.h = *ph;
    } else if (id == FWIN_3D) {
        px = &view3d_float_x;
        py = &view3d_float_y;
        pw = &view3d_float_w;
        ph = &view3d_float_h;
        def_w = 440;
        def_h = 340;
        if (*px + *pw > ww || *py + *ph > wh) {
            *pw = def_w;
            *ph = def_h;
        }
        box.w = *pw;
        box.h = *ph;
    } else {
        return;
    }
    if (box.w >= ww) {
        *px = 0;
    } else {
        if (*px < 0) *px = 0;
        if (*px + box.w > ww) *px = ww - box.w;
    }
    if (box.h >= wh) {
        *py = 0;
    } else {
        if (*py < 0) *py = 0;
        if (*py + box.h > wh) *py = wh - box.h;
    }
}

static void clamp_float_pos_title_1px(int *x, int *y, int w, int title_h, int ww, int wh) {
    if (*x > ww - 1) *x = ww - 1;
    if (*x + w < 1) *x = 1 - w;
    if (*y > wh - 1) *y = wh - 1;
    if (*y + title_h < 1) *y = 1 - title_h;
}

void get_floor_pal_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close,
                               int *out_cell, int *out_cols, int *out_gx, int *out_gy) {
    int pad = 8;
    int title_h = 18;
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int min_w = pad * 2 + 48;
    int min_h = title_h + pad + 24 + pad + info_h;
    int w = floor_pal_w;
    int h = floor_pal_h;
    if (w < min_w) w = min_w;
    if (h < min_h) h = min_h;
    int cols, rows, cell;
    load_pal_visibility_cfg();
    calc_best_pal_layout(get_visible_floor_pal_count(), w - pad * 2, h - title_h - pad * 2 - info_h, &cols, &rows, &cell);
    int req_w = pad * 2 + cols * cell;
    int req_h = title_h + pad * 2 + rows * cell + info_h;
    w = req_w;
    h = req_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    clamp_float_pos_title_1px(&floor_pal_x, &floor_pal_y, w, title_h, ww, wh);
    if (out_box)   *out_box   = (SDL_Rect){ floor_pal_x, floor_pal_y, w, h };
    floor_pal_cfg_rect = (SDL_Rect){ floor_pal_x + w - title_h * 2, floor_pal_y, title_h, title_h };
    if (out_title) *out_title = (SDL_Rect){ floor_pal_x, floor_pal_y, w - title_h * 2, title_h };
    if (out_close) *out_close = (SDL_Rect){ floor_pal_x + w - title_h, floor_pal_y, title_h, title_h };
    if (out_cell)  *out_cell  = cell;
    if (out_cols)  *out_cols  = cols;
    if (out_gx)    *out_gx    = floor_pal_x + pad;
    if (out_gy)    *out_gy    = floor_pal_y + title_h + pad;
}

void get_wall_pal_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close,
                              int *out_cell, int *out_cols, int *out_gx, int *out_gy) {
    int pad = 8;
    int title_h = 18;
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int min_w = pad * 2 + 48;
    int min_h = title_h + pad + 24 + pad + info_h;
    int w = wall_pal_w;
    int h = wall_pal_h;
    if (w < min_w) w = min_w;
    if (h < min_h) h = min_h;
    int cols, rows, cell;
    load_pal_visibility_cfg();
    calc_best_pal_layout(get_visible_wall_pal_count(), w - pad * 2, h - title_h - pad * 2 - info_h, &cols, &rows, &cell);
    int req_w = pad * 2 + cols * cell;
    int req_h = title_h + pad * 2 + rows * cell + info_h;
    w = req_w;
    h = req_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    clamp_float_pos_title_1px(&wall_pal_x, &wall_pal_y, w, title_h, ww, wh);
    if (out_box)   *out_box   = (SDL_Rect){ wall_pal_x, wall_pal_y, w, h };
    wall_pal_cfg_rect = (SDL_Rect){ wall_pal_x + w - title_h * 2, wall_pal_y, title_h, title_h };
    if (out_title) *out_title = (SDL_Rect){ wall_pal_x, wall_pal_y, w - title_h * 2, title_h };
    if (out_close) *out_close = (SDL_Rect){ wall_pal_x + w - title_h, wall_pal_y, title_h, title_h };
    if (out_cell)  *out_cell  = cell;
    if (out_cols)  *out_cols  = cols;
    if (out_gx)    *out_gx    = wall_pal_x + pad;
    if (out_gy)    *out_gy    = wall_pal_y + title_h + pad;
}

bool point_in_rect(int px, int py, SDL_Rect r) {
    return (px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h);
}

int hit_floor_palette_item(int mx, int my) {
    if (!floor_palette_open) return -1;
    int cell, cols, gx, gy;
    get_floor_pal_rect(NULL, NULL, NULL, &cell, &cols, &gx, &gy);
    int rx = mx - gx;
    int ry = my - gy;
    if (rx < 0 || ry < 0) return -1;
    int col = rx / cell;
    int row = ry / cell;
    if (col >= cols) return -1;
    int slot = row * cols + col;
    int idx = slot_to_floor_pal_idx(slot);
    int lx = rx % cell;
    int ly = ry % cell;
    if (idx >= 0) {
        FloorPalItem it = FLOOR_PAL_ITEMS[idx];
        if (it.kind == FBRUSH_CLEAR || (it.kind == FBRUSH_TILE && (it.tile == TILE_STAIR_UP || it.tile == TILE_PIT))) {
            /* 2分割: 右上=idx, 左下=idx+1 */
            if (lx < ly) return idx + 1;
        } else if (it.kind == FBRUSH_TILE && it.tile == TILE_CONV_N) {
            /* 4分割(コンベア): 上=N(idx), 右=E(idx+1), 下=S(idx+2), 左=W(idx+3) */
            int dx = lx - cell / 2;
            int dy = ly - cell / 2;
            if (abs(dy) >= abs(dx)) {
                return (dy < 0) ? idx : idx + 2;
            } else {
                return (dx >= 0) ? idx + 1 : idx + 3;
            }
        }
    }
    return idx;
}

int hit_wall_palette_item(int mx, int my) {
    if (!wall_palette_open) return -1;
    int cell, cols, gx, gy;
    get_wall_pal_rect(NULL, NULL, NULL, &cell, &cols, &gx, &gy);
    int rx = mx - gx;
    int ry = my - gy;
    if (rx < 0 || ry < 0) return -1;
    int col = rx / cell;
    int row = ry / cell;
    if (col >= cols) return -1;
    int slot = row * cols + col;
    int idx = slot_to_wall_pal_idx(slot);
    if (idx == 6 || idx == 8) {
        int lx = rx % cell;
        int ly = ry % cell;
        if (lx < ly) return idx + 1; /* 左下三角 = NEG (7 or 9) */
    }
    return idx;
}

static void draw_resize_grip(SDL_Renderer *ren, SDL_Rect *out_grip, SDL_Rect box, SDL_Color border) {
    int g = 16;
    SDL_Rect gr = { box.x + box.w - g, box.y + box.h - g, g, g };
    if (out_grip) *out_grip = gr;
    SDL_SetRenderDrawColor(ren, border.r, border.g, border.b, 220);
    for (int i = 0; i < 3; i++) {
        int off = 4 + i * 4;
        SDL_RenderDrawLine(ren, gr.x + off, gr.y + g - 3, gr.x + g - 3, gr.y + off);
    }
}

static void draw_resize_grip_bl(SDL_Renderer *ren, SDL_Rect *out_grip, SDL_Rect box, SDL_Color border) {
    int g = 16;
    SDL_Rect gr = { box.x, box.y + box.h - g, g, g };
    if (out_grip) *out_grip = gr;
    SDL_SetRenderDrawColor(ren, border.r, border.g, border.b, 220);
    for (int i = 0; i < 3; i++) {
        int off = 4 + i * 4;
        SDL_RenderDrawLine(ren, gr.x + 3, gr.y + off, gr.x + g - off, gr.y + g - 3);
    }
}

bool is_point_over_floor_pal_box(int mx, int my) {
    if (!floor_palette_open) return false;
    SDL_Rect box, tr, cr;
    int cell, cols, gx, gy;
    get_floor_pal_rect(&box, &tr, &cr, &cell, &cols, &gx, &gy);
    return (mx >= box.x && mx < box.x + box.w && my >= box.y && my < box.y + box.h);
}

bool is_point_over_floor_pal_icons(int mx, int my) {
    if (!floor_palette_open) return false;
    SDL_Rect box, tr, cr;
    int cell, cols, gx, gy;
    get_floor_pal_rect(&box, &tr, &cr, &cell, &cols, &gx, &gy);
    int cnt = get_visible_floor_pal_count();
    int rows = (cnt + cols - 1) / cols;
    if (rows < 1) rows = 1;
    return (mx >= gx && mx < gx + cols * cell && my >= gy && my < gy + rows * cell);
}

bool is_point_over_wall_pal_box(int mx, int my) {
    if (!wall_palette_open) return false;
    SDL_Rect box, tr, cr;
    int cell, cols, gx, gy;
    get_wall_pal_rect(&box, &tr, &cr, &cell, &cols, &gx, &gy);
    return (mx >= box.x && mx < box.x + box.w && my >= box.y && my < box.y + box.h);
}

bool is_point_over_wall_pal_icons(int mx, int my) {
    if (!wall_palette_open) return false;
    SDL_Rect box, tr, cr;
    int cell, cols, gx, gy;
    get_wall_pal_rect(&box, &tr, &cr, &cell, &cols, &gx, &gy);
    int cnt = get_visible_wall_pal_count();
    int rows = (cnt + cols - 1) / cols;
    if (rows < 1) rows = 1;
    return (mx >= gx && mx < gx + cols * cell && my >= gy && my < gy + rows * cell);
}

bool is_point_over_move_pad_box(int mx, int my) {
    if (!move_pad_open) return false;
    SDL_Rect box, tr, cr, btns[MPAD_COUNT];
    get_move_pad_rect(&box, &tr, &cr, btns);
    return (mx >= box.x && mx < box.x + box.w && my >= box.y && my < box.y + box.h);
}

bool is_point_over_move_pad_icons(int mx, int my) {
    if (!move_pad_open) return false;
    SDL_Rect box, tr, cr, btns[MPAD_COUNT];
    get_move_pad_rect(&box, &tr, &cr, btns);
    int min_x = btns[0].x, min_y = btns[0].y;
    int max_x = btns[0].x + btns[0].w, max_y = btns[0].y + btns[0].h;
    for (int i = 1; i < MPAD_COUNT; i++) {
        if (btns[i].x < min_x) min_x = btns[i].x;
        if (btns[i].y < min_y) min_y = btns[i].y;
        if (btns[i].x + btns[i].w > max_x) max_x = btns[i].x + btns[i].w;
        if (btns[i].y + btns[i].h > max_y) max_y = btns[i].y + btns[i].h;
    }
    return (mx >= min_x && mx < max_x && my >= min_y && my < max_y);
}

void draw_floor_palette(SDL_Renderer *ren) {
    bool prev_sup = tile_rot_suppressed;
    tile_rot_suppressed = true;
    if (!floor_palette_open) return;
    const ThemePalette *th = cur_theme();
    SDL_Rect box, title_r, close_r;
    int cell, cols, gx, gy;
    get_floor_pal_rect(&box, &title_r, &close_r, &cell, &cols, &gx, &gy);

    bool ghost = (floor_pal_ghost && !floor_pal_edit_mode);
    if (ghost) {
        int cnt = get_visible_floor_pal_count();
        int rows = (cnt + cols - 1) / cols;
        if (rows < 1) rows = 1;
        SDL_Rect frame_r = { gx - 2, gy - 2, cols * cell + 4, rows * cell + 4 };
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &frame_r);
    }
    if (!ghost) {
        /* 背景・枠 */
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &box);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &box);

        /* タイトルバー & 閉じるボタン */
        SDL_Color tfg = { 235, 240, 248, 255 };
        if (floor_pal_edit_mode) SDL_SetRenderDrawColor(ren, 205, 115, 20, 255);
        else SDL_SetRenderDrawColor(ren, 40, 95, 165, 255);
        SDL_RenderFillRect(ren, &title_r);
        SDL_SetRenderDrawColor(ren, 160, 50, 50, 255);
        SDL_RenderFillRect(ren, &close_r);
        SDL_SetRenderDrawColor(ren, floor_pal_edit_mode ? 235 : 220, floor_pal_edit_mode ? 185 : 120, 30, 255);
        SDL_RenderFillRect(ren, &floor_pal_cfg_rect);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderDrawRect(ren, &floor_pal_cfg_rect);
        draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "床パレット" : "Floor Palette",
                           title_r.x, title_r.y, title_r.w, title_r.h, tfg);
        draw_wrench_icon(ren, floor_pal_cfg_rect, (SDL_Color){ 25, 25, 30, 255 });
        draw_text_centered(ren, font_xs, "×", close_r.x, close_r.y, close_r.w, close_r.h, tfg);
    }

    /* アイコン群 */
    int f_vis_slot = 0;
    for (int i = 0; i < FLOOR_PAL_COUNT; i++) {
        if (is_floor_pal_sub_item(i)) continue;
        if (!floor_pal_edit_mode && i != 0 && (floor_pal_hidden_mask & (1u << i))) continue;
        int col = f_vis_slot % cols;
        int row = f_vis_slot / cols;
        f_vis_slot++;
        int ix = gx + col * cell;
        int iy = gy + row * cell;
        SDL_Rect ir = { ix + 1, iy + 1, cell - 2, cell - 2 };

        SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
        SDL_RenderFillRect(ren, &ir);

        if (FLOOR_PAL_ITEMS[i].kind == FBRUSH_CLEAR || (FLOOR_PAL_ITEMS[i].kind == FBRUSH_TILE && (FLOOR_PAL_ITEMS[i].tile == TILE_STAIR_UP || FLOOR_PAL_ITEMS[i].tile == TILE_PIT))) {
            /* 2分割セル: 右上=i, 左下=i+1 */
            FloorPalItem it_a = FLOOR_PAL_ITEMS[i];
            FloorPalItem it_b = FLOOR_PAL_ITEMS[i + 1];
            bool sel_a = (floor_brush_kind == it_a.kind && (it_a.kind != FBRUSH_TILE || floor_brush_tile == it_a.tile));
            bool sel_b = (floor_brush_kind == it_b.kind && (it_b.kind != FBRUSH_TILE || floor_brush_tile == it_b.tile));
            bool hov_a = (floor_pal_hover == i);
            bool hov_b = (floor_pal_hover == i + 1);

            /* 薄い対角線を背面に描画 */
            SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_RenderDrawLine(ren, ir.x, ir.y, ir.x + ir.w - 1, ir.y + ir.h - 1);

            /* 見本描画 */
            if (it_a.kind == FBRUSH_CLEAR) {
                /* F/A 消しゴム風アイコン */
                draw_eraser_icon(ren, ix + cell / 2, iy + cell / 2, cell / 2 + 2,
                                 (SDL_Color){ 230, 232, 236, 255 }, (SDL_Color){ 90, 95, 105, 255 });
                draw_text_centered(ren, font_xs, "F", ix + cell / 2 - 2, iy + 2, cell / 2, cell / 2, th->accent_yellow);
                draw_text_centered(ren, font_xs, "A", ix + 2, iy + cell / 2 - 2, cell / 2, cell / 2, th->accent_cyan);
            } else {
                draw_tile_sprite(ren, ix, iy, cell, it_a.tile);
            }

            /* 通常枠 */
            SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_RenderDrawRect(ren, &ir);

            if (hov_a) draw_tri_outline(ren, ir, true, th->accent_cyan, 1);
            if (hov_b) draw_tri_outline(ren, ir, false, th->accent_cyan, 1);
            if (sel_a) draw_tri_outline(ren, ir, true, floor_brush_pinned ? th->accent_red : th->accent_yellow, 2);
            if (sel_b) draw_tri_outline(ren, ir, false, floor_brush_pinned ? th->accent_red : th->accent_yellow, 2);
            if (floor_pal_edit_mode && (floor_pal_hidden_mask & (1u << i))) {
                draw_hidden_cross_overlay(ren, ir);
            }
        } else if (FLOOR_PAL_ITEMS[i].kind == FBRUSH_TILE && FLOOR_PAL_ITEMS[i].tile == TILE_CONV_N) {
            /* 4分割セル(コンベア): 上=18(N), 右=19(E), 下=20(S), 左=21(W) */
            SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_RenderDrawLine(ren, ir.x, ir.y, ir.x + ir.w - 1, ir.y + ir.h - 1);
            SDL_RenderDrawLine(ren, ir.x + ir.w - 1, ir.y, ir.x, ir.y + ir.h - 1);

            draw_tile_sprite(ren, ix, iy, cell, FLOOR_PAL_ITEMS[i].tile);

            SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_RenderDrawRect(ren, &ir);

            for (int d = 0; d < 4; d++) {
                int idx = i + d;
                bool is_sel = (floor_brush_kind == FBRUSH_TILE && floor_brush_tile == FLOOR_PAL_ITEMS[idx].tile);
                bool is_hov = (floor_pal_hover == idx);
                if (is_hov) draw_quad_tri_outline(ren, ir, d, th->accent_cyan, 1);
                if (is_sel) draw_quad_tri_outline(ren, ir, d, floor_brush_pinned ? th->accent_red : th->accent_yellow, 2);
            }
            if (floor_pal_edit_mode && (floor_pal_hidden_mask & (1u << i))) {
                draw_hidden_cross_overlay(ren, ir);
            }
        } else {
            FloorPalItem it = FLOOR_PAL_ITEMS[i];
            bool is_sel = (it.kind == FBRUSH_VISITED)
                ? (floor_brush_kind == FBRUSH_VISITED || floor_brush_kind == FBRUSH_MOVE)
                : (floor_brush_kind == it.kind && (it.kind != FBRUSH_TILE || floor_brush_tile == it.tile));
            bool is_hov = (i == floor_pal_hover);

            if (it.kind == FBRUSH_VISITED) {
                if (fp_autovisit || floor_brush_kind == FBRUSH_VISITED) {
                    SDL_Rect vr = { ix + 5, iy + 5, cell - 10, cell - 10 };
                    SDL_SetRenderDrawColor(ren, th->cell_visited.r, th->cell_visited.g, th->cell_visited.b, 255);
                    SDL_RenderFillRect(ren, &vr);
                }
                SDL_SetRenderDrawColor(ren, th->accent_green.r, th->accent_green.g, th->accent_green.b, 255);
                draw_equilateral_triangle(ren, ix + cell / 2, iy + cell / 2, 'U', cell / 4);
            } else if (it.kind == FBRUSH_CLEAR_VISITED) {
                /* V 消しゴム風アイコン */
                draw_eraser_icon(ren, ix + cell / 2, iy + cell / 2, cell / 2 + 2,
                                 (SDL_Color){ 210, 225, 215, 255 }, (SDL_Color){ 75, 100, 85, 255 });
                draw_text_centered(ren, font_xs, "V", ix, iy, cell, cell, (SDL_Color){ 25, 35, 30, 255 });
            } else if (it.kind == FBRUSH_MEMO) {
                draw_text_centered(ren, font_sm, "M", ix, iy, cell, cell, th->accent_cyan);
            } else {
                draw_tile_sprite(ren, ix, iy, cell, it.tile);
            }

            if (is_sel) {
                SDL_Color sel_c = (floor_brush_pinned && it.kind != FBRUSH_VISITED)
                    ? th->accent_red : th->accent_yellow;
                if (floor_brush_pinned && it.kind != FBRUSH_VISITED) {
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                    SDL_SetRenderDrawColor(ren, th->accent_red.r, th->accent_red.g, th->accent_red.b, 55);
                    SDL_RenderFillRect(ren, &ir);
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
                }
                SDL_SetRenderDrawColor(ren, sel_c.r, sel_c.g, sel_c.b, 255);
                SDL_RenderDrawRect(ren, &ir);
                SDL_Rect ir2 = { ix + 2, iy + 2, cell - 4, cell - 4 };
                SDL_RenderDrawRect(ren, &ir2);
            } else if (is_hov) {
                SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
                SDL_RenderDrawRect(ren, &ir);
            } else {
                SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
                SDL_RenderDrawRect(ren, &ir);
            }
            if (floor_pal_edit_mode && i != 0 && (floor_pal_hidden_mask & (1u << i))) {
                draw_hidden_cross_overlay(ren, ir);
            }
        }
    }

    if (!ghost) {
    /* 下部ホバー説明バー */
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect info_r = { box.x + 2, box.y + box.h - info_h, box.w - 4, info_h - 2 };
    SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderFillRect(ren, &info_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, info_r.y, box.x + box.w, info_r.y);

    if (floor_pal_edit_mode) {
        int btn_w = info_r.w * 35 / 100;
        if (btn_w < 72) btn_w = 72;
        if (btn_w > info_r.w - 40) btn_w = info_r.w / 2;
        SDL_Rect desc_r = { info_r.x + 2, info_r.y, info_r.w - btn_w - 6, info_r.h };
        floor_pal_ok_rect = (SDL_Rect){ info_r.x + info_r.w - btn_w - 2, info_r.y + 2, btn_w, info_r.h - 4 };
        draw_text_centered(ren, font_xs,
                           ui_lang == LANG_JA ? "クリックで非表示切替" : "Click to hide/show",
                           desc_r.x, desc_r.y, desc_r.w, desc_r.h,
                           th->accent_yellow);
        SDL_SetRenderDrawColor(ren, 30, 175, 75, 255);
        SDL_RenderFillRect(ren, &floor_pal_ok_rect);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderDrawRect(ren, &floor_pal_ok_rect);
        draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "決定 (反映)" : "APPLY",
                           floor_pal_ok_rect.x, floor_pal_ok_rect.y, floor_pal_ok_rect.w, floor_pal_ok_rect.h,
                           (SDL_Color){255, 255, 255, 255});
    } else {
        floor_pal_ok_rect = (SDL_Rect){ 0, 0, 0, 0 };
    }
    const char *lbl = NULL;
    if (floor_pal_edit_mode) {
        lbl = NULL;
    } else if (floor_pal_hover >= 0 && floor_pal_hover < FLOOR_PAL_COUNT) {
        FloorPalItem hit = FLOOR_PAL_ITEMS[floor_pal_hover];
        int disp_kind = (hit.kind == FBRUSH_VISITED)
            ? (fp_autovisit ? FBRUSH_VISITED : FBRUSH_MOVE)
            : hit.kind;
        lbl = get_floor_brush_label(disp_kind, hit.tile);
    } else {
        lbl = get_floor_brush_label(floor_brush_kind, floor_brush_tile);
    }
    draw_text_centered(ren, font_xs, lbl, info_r.x, info_r.y, info_r.w, info_r.h,
                       (floor_pal_hover >= 0) ? th->accent_yellow : th->text_sub);
    draw_resize_grip(ren, &floor_pal_resize_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    draw_resize_grip_bl(ren, &floor_pal_resize_l_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    } else {
        int rows = (f_vis_slot + cols - 1) / cols;
        if (rows < 1) rows = 1;
        SDL_Rect frame_r = { gx - 2, gy - 2, cols * cell + 4, rows * cell + 4 };
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 200);
        SDL_RenderDrawRect(ren, &frame_r);
    }

    tile_rot_suppressed = prev_sup;
}

void draw_wall_palette(SDL_Renderer *ren) {
    if (!wall_palette_open) return;
    const ThemePalette *th = cur_theme();
    SDL_Rect box, title_r, close_r;
    int cell, cols, gx, gy;
    get_wall_pal_rect(&box, &title_r, &close_r, &cell, &cols, &gx, &gy);

    bool ghost = (wall_pal_ghost && !wall_pal_edit_mode);
    if (ghost) {
        int cnt = get_visible_wall_pal_count();
        int rows = (cnt + cols - 1) / cols;
        if (rows < 1) rows = 1;
        SDL_Rect frame_r = { gx - 2, gy - 2, cols * cell + 4, rows * cell + 4 };
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &frame_r);
    }
    if (!ghost) {
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &box);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &box);

        SDL_Color tfg = { 235, 240, 248, 255 };
        if (wall_pal_edit_mode) SDL_SetRenderDrawColor(ren, 205, 115, 20, 255);
        else SDL_SetRenderDrawColor(ren, 40, 95, 165, 255);
        SDL_RenderFillRect(ren, &title_r);
        SDL_SetRenderDrawColor(ren, 160, 50, 50, 255);
        SDL_RenderFillRect(ren, &close_r);
        SDL_SetRenderDrawColor(ren, wall_pal_edit_mode ? 235 : 220, wall_pal_edit_mode ? 185 : 120, 30, 255);
        SDL_RenderFillRect(ren, &wall_pal_cfg_rect);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderDrawRect(ren, &wall_pal_cfg_rect);
        draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "壁パレット" : "Wall Palette",
                           title_r.x, title_r.y, title_r.w, title_r.h, tfg);
        draw_wrench_icon(ren, wall_pal_cfg_rect, (SDL_Color){ 25, 25, 30, 255 });
        draw_text_centered(ren, font_xs, "×", close_r.x, close_r.y, close_r.w, close_r.h, tfg);
    }

    int w_vis_slot = 0;
    for (int i = 0; i < WALL_PAL_COUNT; i++) {
        if (i == 7 || i == 9) continue; /* 6+7(閂扉), 8+9(一方通行)は1セルに統合 */
        if (!wall_pal_edit_mode && i != 0 && (wall_pal_hidden_mask & (1u << i))) continue;
        int col = w_vis_slot % cols;
        int row = w_vis_slot / cols;
        w_vis_slot++;
        int ix = gx + col * cell;
        int iy = gy + row * cell;
        SDL_Rect ir = { ix + 1, iy + 1, cell - 2, cell - 2 };

        SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
        SDL_RenderFillRect(ren, &ir);

        if (i == 6 || i == 8) {
            /* 斜め分割セル: 右上=POS(i), 左下=NEG(i+1) */
            uint8_t wt_pos = WALL_PAL_ITEMS[i];
            uint8_t wt_neg = WALL_PAL_ITEMS[i + 1];
            bool sel_pos = (wall_brush_type == wt_pos);
            bool sel_neg = (wall_brush_type == wt_neg);
            bool hov_pos = (wall_pal_hover == i);
            bool hov_neg = (wall_pal_hover == i + 1);

            /* 薄い対角線を背面（アイコンより先）に描画 */
            SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_RenderDrawLine(ren, ir.x, ir.y, ir.x + ir.w - 1, ir.y + ir.h - 1);

            /* 中央に1つだけ他アイコンと同じサイズで見本を描画 */
            draw_wall_segment(ren, ix + 6, iy + cell / 2, ix + cell - 6, iy + cell / 2, wt_pos, true, cell - 8);

            /* 通常枠 */
            SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_RenderDrawRect(ren, &ir);

            if (hov_pos) draw_tri_outline(ren, ir, true, th->accent_cyan, 1);
            if (hov_neg) draw_tri_outline(ren, ir, false, th->accent_cyan, 1);
            if (sel_pos) {
                SDL_Color sc = wall_brush_pinned ? th->accent_red : th->accent_yellow;
                draw_tri_outline(ren, ir, true, sc, 2);
            }
            if (sel_neg) {
                SDL_Color sc = wall_brush_pinned ? th->accent_red : th->accent_yellow;
                draw_tri_outline(ren, ir, false, sc, 2);
            }
            if (wall_pal_edit_mode && (wall_pal_hidden_mask & (1u << i))) {
                draw_hidden_cross_overlay(ren, ir);
            }
        } else {
            uint8_t wt = WALL_PAL_ITEMS[i];
            bool is_sel = (wall_brush_type == wt) || (wt == WALL_SOLID && wall_brush_type == WALL_NONE);
            bool is_hov = (i == wall_pal_hover);

            int wx1 = ix + 6;
            int wx2 = ix + cell - 6;
            int wy = iy + cell / 2;
            draw_wall_segment(ren, wx1, wy, wx2, wy, wt, true, cell - 8);

            if (is_sel) {
                SDL_Color sel_c = (wall_brush_pinned && wt != WALL_SOLID)
                    ? th->accent_red : th->accent_yellow;
                if (wall_brush_pinned && wt != WALL_SOLID) {
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                    SDL_SetRenderDrawColor(ren, th->accent_red.r, th->accent_red.g, th->accent_red.b, 55);
                    SDL_RenderFillRect(ren, &ir);
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
                }
                SDL_SetRenderDrawColor(ren, sel_c.r, sel_c.g, sel_c.b, 255);
                SDL_RenderDrawRect(ren, &ir);
                SDL_Rect ir2 = { ix + 2, iy + 2, cell - 4, cell - 4 };
                SDL_RenderDrawRect(ren, &ir2);
            } else if (is_hov) {
                SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
                SDL_RenderDrawRect(ren, &ir);
            } else {
                SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
                SDL_RenderDrawRect(ren, &ir);
            }
            if (wall_pal_edit_mode && i != 0 && (wall_pal_hidden_mask & (1u << i))) {
                draw_hidden_cross_overlay(ren, ir);
            }
        }
    }

    if (!ghost) {
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect info_r = { box.x + 2, box.y + box.h - info_h, box.w - 4, info_h - 2 };
    SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderFillRect(ren, &info_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, info_r.y, box.x + box.w, info_r.y);

    if (wall_pal_edit_mode) {
        int btn_w = info_r.w * 35 / 100;
        if (btn_w < 72) btn_w = 72;
        if (btn_w > info_r.w - 40) btn_w = info_r.w / 2;
        SDL_Rect desc_r = { info_r.x + 2, info_r.y, info_r.w - btn_w - 6, info_r.h };
        wall_pal_ok_rect = (SDL_Rect){ info_r.x + info_r.w - btn_w - 2, info_r.y + 2, btn_w, info_r.h - 4 };
        draw_text_centered(ren, font_xs,
                           ui_lang == LANG_JA ? "クリックで非表示切替" : "Click to hide/show",
                           desc_r.x, desc_r.y, desc_r.w, desc_r.h,
                           th->accent_yellow);
        SDL_SetRenderDrawColor(ren, 30, 175, 75, 255);
        SDL_RenderFillRect(ren, &wall_pal_ok_rect);
        SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
        SDL_RenderDrawRect(ren, &wall_pal_ok_rect);
        draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "決定 (反映)" : "APPLY",
                           wall_pal_ok_rect.x, wall_pal_ok_rect.y, wall_pal_ok_rect.w, wall_pal_ok_rect.h,
                           (SDL_Color){255, 255, 255, 255});
    } else {
        wall_pal_ok_rect = (SDL_Rect){ 0, 0, 0, 0 };
        const char *lbl = (wall_pal_hover >= 0 && wall_pal_hover < WALL_PAL_COUNT)
            ? get_wall_brush_label(WALL_PAL_ITEMS[wall_pal_hover])
            : get_wall_brush_label(wall_brush_type);
        draw_text_centered(ren, font_xs, lbl, info_r.x, info_r.y, info_r.w, info_r.h,
                           (wall_pal_hover >= 0) ? th->accent_yellow : th->text_sub);
    }
    draw_resize_grip(ren, &wall_pal_resize_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    draw_resize_grip_bl(ren, &wall_pal_resize_l_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    } else {
        int rows = (w_vis_slot + cols - 1) / cols;
        if (rows < 1) rows = 1;
        SDL_Rect frame_r = { gx - 2, gy - 2, cols * cell + 4, rows * cell + 4 };
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 200);
        SDL_RenderDrawRect(ren, &frame_r);
    }

}

/* =========================================================================
 * フローティング3D移動ウィンドウ（アイコンのみ・コンパクト）
 * ========================================================================= */

bool move_pad_open = false;
int move_pad_x = 560, move_pad_y = 60;
int move_pad_hover = -1;
bool move_pad_dragging = false;
int move_pad_drag_ox = 0, move_pad_drag_oy = 0;
int move_pad_btn_sz = 44;
bool move_pad_resizing = false;
SDL_Rect move_pad_resize_rect = {0, 0, 0, 0};
SDL_Rect move_pad_resize_l_rect = {0, 0, 0, 0};
bool move_pad_resizing_left = false;
int move_pad_resize_ox = 0, move_pad_resize_oy = 0;

void get_move_pad_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect out_btns[MPAD_COUNT]) {
    if (move_pad_btn_sz < 28) move_pad_btn_sz = 28;
    if (move_pad_btn_sz > 96) move_pad_btn_sz = 96;
    int btn = move_pad_btn_sz;
    int gap = 6;
    int pad = 8;
    int title_h = 18;
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int w = pad * 2 + btn * 3 + gap * 2;
    int h = title_h + pad * 2 + btn + info_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    clamp_float_pos_title_1px(&move_pad_x, &move_pad_y, w, title_h, ww, wh);
    if (out_box)   *out_box   = (SDL_Rect){ move_pad_x, move_pad_y, w, h };
    if (out_title) *out_title = (SDL_Rect){ move_pad_x, move_pad_y, w - title_h, title_h };
    if (out_close) *out_close = (SDL_Rect){ move_pad_x + w - title_h, move_pad_y, title_h, title_h };
    if (out_btns) {
        int gx = move_pad_x + pad;
        int gy = move_pad_y + title_h + pad;
        out_btns[MPAD_NOCLIP]    = (SDL_Rect){ gx + (btn + gap) * 0, gy, btn, btn };
        out_btns[MPAD_AUTOVISIT] = (SDL_Rect){ gx + (btn + gap) * 1, gy, btn, btn };
        out_btns[MPAD_DOWN_MODE] = (SDL_Rect){ gx + (btn + gap) * 2, gy, btn, btn };
    }
}

int hit_move_pad_btn(int mx, int my) {
    if (!move_pad_open) return -1;
    SDL_Rect btns[MPAD_COUNT];
    get_move_pad_rect(NULL, NULL, NULL, btns);
    for (int i = 0; i < MPAD_COUNT; i++) {
        if (point_in_rect(mx, my, btns[i])) return i;
    }
    return -1;
}

void toggle_autovisit_and_sync_brush(void) {
    fp_autovisit = !fp_autovisit;
    if (floor_brush_kind == FBRUSH_VISITED || floor_brush_kind == FBRUSH_MOVE) {
        floor_brush_kind = fp_autovisit ? FBRUSH_VISITED : FBRUSH_MOVE;
        floor_brush_tile = TILE_NONE;
    }
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA
                 ? (fp_autovisit ? "自動踏破: ON（踏破色ON・現在地移動）" : "自動踏破: OFF（現在地移動）")
                 : (fp_autovisit ? "AutoVisit: ON (Visited ON & Move)" : "AutoVisit: OFF (Move Cursor)"));
    needs_redraw = true;
}

void execute_move_pad_btn(int id) {
    if (id == MPAD_NOCLIP) {
        fp_noclip = !fp_noclip;
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA
                     ? (fp_noclip ? "壁すり抜け: ON" : "壁すり抜け: OFF")
                     : (fp_noclip ? "NoClip: ON" : "NoClip: OFF"));
    } else if (id == MPAD_AUTOVISIT) {
        toggle_autovisit_and_sync_brush();
    } else if (id == MPAD_DOWN_MODE) {
        fp_down_mode = (fp_down_mode + 1) % FP_DOWN_MODE_COUNT;
#ifdef __EMSCRIPTEN__
        save_web_prefs();
#else
        save_dir_config();
#endif
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA
                     ? ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "↓動作: 後退（向き維持）"
                                                              : "↓動作: 回転（180度反転）")
                     : ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "Down mode: Step Back"
                                                              : "Down mode: Turn 180"));
    }
    needs_redraw = true;
}

static void draw_thick_line(SDL_Renderer *ren, float x1, float y1, float x2, float y2) {
    int ix1 = (int)(x1 + 0.5f), iy1 = (int)(y1 + 0.5f);
    int ix2 = (int)(x2 + 0.5f), iy2 = (int)(y2 + 0.5f);
    SDL_RenderDrawLine(ren, ix1, iy1, ix2, iy2);
    SDL_RenderDrawLine(ren, ix1 + 1, iy1, ix2 + 1, iy2);
    SDL_RenderDrawLine(ren, ix1, iy1 + 1, ix2, iy2 + 1);
}

void draw_move_pad_icon(SDL_Renderer *ren, int id, SDL_Rect r, SDL_Color col) {
    float cx = r.x + r.w * 0.5f - 0.5f;
    float cy = r.y + r.h * 0.5f - 0.5f;
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);

    if (id == MPAD_FWD) {
        /* 上向き中抜きブロック矢印 */
        draw_thick_line(ren, cx, cy - 10, cx - 8, cy - 2);
        draw_thick_line(ren, cx, cy - 10, cx + 8, cy - 2);
        draw_thick_line(ren, cx - 8, cy - 2, cx - 3, cy - 2);
        draw_thick_line(ren, cx + 8, cy - 2, cx + 3, cy - 2);
        draw_thick_line(ren, cx - 3, cy - 2, cx - 3, cy + 9);
        draw_thick_line(ren, cx + 3, cy - 2, cx + 3, cy + 9);
        draw_thick_line(ren, cx - 3, cy + 9, cx + 3, cy + 9);
    } else if (id == MPAD_BACK) {
        /* 下向き中抜きブロック矢印 */
        draw_thick_line(ren, cx, cy + 10, cx - 8, cy + 2);
        draw_thick_line(ren, cx, cy + 10, cx + 8, cy + 2);
        draw_thick_line(ren, cx - 8, cy + 2, cx - 3, cy + 2);
        draw_thick_line(ren, cx + 8, cy + 2, cx + 3, cy + 2);
        draw_thick_line(ren, cx - 3, cy + 2, cx - 3, cy - 9);
        draw_thick_line(ren, cx + 3, cy + 2, cx + 3, cy - 9);
        draw_thick_line(ren, cx - 3, cy - 9, cx + 3, cy - 9);
    } else if (id == MPAD_STRAFE_L) {
        /* 左向き中抜きブロック矢印 */
        draw_thick_line(ren, cx - 10, cy, cx - 2, cy - 8);
        draw_thick_line(ren, cx - 10, cy, cx - 2, cy + 8);
        draw_thick_line(ren, cx - 2, cy - 8, cx - 2, cy - 3);
        draw_thick_line(ren, cx - 2, cy + 8, cx - 2, cy + 3);
        draw_thick_line(ren, cx - 2, cy - 3, cx + 9, cy - 3);
        draw_thick_line(ren, cx - 2, cy + 3, cx + 9, cy + 3);
        draw_thick_line(ren, cx + 9, cy - 3, cx + 9, cy + 3);
    } else if (id == MPAD_STRAFE_R) {
        /* 右向き中抜きブロック矢印 */
        draw_thick_line(ren, cx + 10, cy, cx + 2, cy - 8);
        draw_thick_line(ren, cx + 10, cy, cx + 2, cy + 8);
        draw_thick_line(ren, cx + 2, cy - 8, cx + 2, cy - 3);
        draw_thick_line(ren, cx + 2, cy + 8, cx + 2, cy + 3);
        draw_thick_line(ren, cx + 2, cy - 3, cx - 9, cy - 3);
        draw_thick_line(ren, cx + 2, cy + 3, cx - 9, cy + 3);
        draw_thick_line(ren, cx - 9, cy - 3, cx - 9, cy + 3);
    } else if (id == MPAD_STRAFE_B) {
        /* 二重の下向き中抜き三角形（あとずさり） */
        draw_thick_line(ren, cx - 9, cy - 7, cx + 9, cy - 7);
        draw_thick_line(ren, cx - 9, cy - 7, cx, cy + 9);
        draw_thick_line(ren, cx + 9, cy - 7, cx, cy + 9);
        SDL_RenderDrawLine(ren, (int)(cx - 4), (int)(cy - 4), (int)(cx + 4), (int)(cy - 4));
        SDL_RenderDrawLine(ren, (int)(cx - 4), (int)(cy - 4), (int)cx, (int)(cy + 3));
        SDL_RenderDrawLine(ren, (int)(cx + 4), (int)(cy - 4), (int)cx, (int)(cy + 3));
    } else if (id == MPAD_TURN_L) {
        /* 左旋回（Uターン左） */
        float arc_cx = cx + 1.0f, arc_cy = cy + 1.5f, rad = 6.5f;
        int steps = 10;
        for (int i = 0; i < steps; i++) {
            float a0 = -3.14159f * 0.5f + 3.14159f * (float)i / steps;
            float a1 = -3.14159f * 0.5f + 3.14159f * (float)(i + 1) / steps;
            draw_thick_line(ren, arc_cx + SDL_cosf(a0) * rad, arc_cy + SDL_sinf(a0) * rad,
                                 arc_cx + SDL_cosf(a1) * rad, arc_cy + SDL_sinf(a1) * rad);
        }
        draw_thick_line(ren, arc_cx, arc_cy - rad, cx - 7, arc_cy - rad);
        draw_thick_line(ren, cx - 8, arc_cy - rad, cx - 3, arc_cy - rad - 5);
        draw_thick_line(ren, cx - 8, arc_cy - rad, cx - 3, arc_cy - rad + 5);
    } else if (id == MPAD_TURN_R) {
        /* 右旋回（Uターン右） */
        float arc_cx = cx - 1.0f, arc_cy = cy + 1.5f, rad = 6.5f;
        int steps = 10;
        for (int i = 0; i < steps; i++) {
            float a0 = 3.14159f * 0.5f + 3.14159f * (float)i / steps;
            float a1 = 3.14159f * 0.5f + 3.14159f * (float)(i + 1) / steps;
            draw_thick_line(ren, arc_cx + SDL_cosf(a0) * rad, arc_cy + SDL_sinf(a0) * rad,
                                 arc_cx + SDL_cosf(a1) * rad, arc_cy + SDL_sinf(a1) * rad);
        }
        draw_thick_line(ren, arc_cx, arc_cy - rad, cx + 7, arc_cy - rad);
        draw_thick_line(ren, cx + 8, arc_cy - rad, cx + 3, arc_cy - rad - 5);
        draw_thick_line(ren, cx + 8, arc_cy - rad, cx + 3, arc_cy - rad + 5);
    } else if (id == MPAD_TURN_180) {
        /* 後ろ振り向き（循環アーク2本） */
        float rad = 7.5f;
        int steps = 10;
        /* 上側アーク -> 右端で右向き矢じり */
        for (int i = 0; i < steps; i++) {
            float a0 = -3.14159f * 0.90f + 3.14159f * 0.72f * (float)i / steps;
            float a1 = -3.14159f * 0.90f + 3.14159f * 0.72f * (float)(i + 1) / steps;
            draw_thick_line(ren, cx + SDL_cosf(a0) * rad, cy + SDL_sinf(a0) * rad,
                                 cx + SDL_cosf(a1) * rad, cy + SDL_sinf(a1) * rad);
        }
        float tx = cx + SDL_cosf(-3.14159f * 0.18f) * rad;
        float ty = cy + SDL_sinf(-3.14159f * 0.18f) * rad;
        draw_thick_line(ren, tx, ty, tx - 5, ty);
        draw_thick_line(ren, tx, ty, tx, ty - 5);
        /* 下側アーク -> 左端で左向き矢じり */
        for (int i = 0; i < steps; i++) {
            float a0 = 3.14159f * 0.10f + 3.14159f * 0.72f * (float)i / steps;
            float a1 = 3.14159f * 0.10f + 3.14159f * 0.72f * (float)(i + 1) / steps;
            draw_thick_line(ren, cx + SDL_cosf(a0) * rad, cy + SDL_sinf(a0) * rad,
                                 cx + SDL_cosf(a1) * rad, cy + SDL_sinf(a1) * rad);
        }
        float bx = cx + SDL_cosf(3.14159f * 0.82f) * rad;
        float by = cy + SDL_sinf(3.14159f * 0.82f) * rad;
        draw_thick_line(ren, bx, by, bx + 5, by);
        draw_thick_line(ren, bx, by, bx, by + 5);
    } else if (id == MPAD_NOCLIP) {
        /* n: 壁を矢印が通り抜けるアイコン */
        draw_thick_line(ren, cx, cy - 10, cx, cy + 10);
        if (fp_noclip) {
            /* すり抜けON: 矢印が壁を貫通 */
            draw_thick_line(ren, cx - 11, cy, cx + 10, cy);
            draw_thick_line(ren, cx + 10, cy, cx + 5, cy - 5);
            draw_thick_line(ren, cx + 10, cy, cx + 5, cy + 5);
        } else {
            /* すり抜けOFF: 矢印が壁の手前で止まる */
            draw_thick_line(ren, cx - 11, cy, cx - 3, cy);
            draw_thick_line(ren, cx - 3, cy, cx - 7, cy - 4);
            draw_thick_line(ren, cx - 3, cy, cx - 7, cy + 4);
            SDL_RenderDrawLine(ren, (int)(cx + 4), (int)(cy - 6), (int)(cx + 10), (int)(cy + 6));
            SDL_RenderDrawLine(ren, (int)(cx + 10), (int)(cy - 6), (int)(cx + 4), (int)(cy + 6));
        }
    } else if (id == MPAD_DOWN_MODE) {
        /* x: 向き維持後退 / 回転(反転) */
        if (fp_down_mode == FP_DOWN_STRAFE_BACK) {
            draw_move_pad_icon(ren, MPAD_STRAFE_B, r, col);
        } else {
            draw_move_pad_icon(ren, MPAD_TURN_180, r, col);
        }
    } else if (id == MPAD_AUTOVISIT) {
        /* 自動踏破アイコン（枠＋チェック風線画） */
        SDL_Rect box_i = { (int)(cx - 8), (int)(cy - 8), 16, 16 };
        SDL_RenderDrawRect(ren, &box_i);
        if (fp_autovisit) {
            draw_thick_line(ren, cx - 5, cy, cx - 1, cy + 4);
            draw_thick_line(ren, cx - 1, cy + 4, cx + 6, cy - 4);
        } else {
            SDL_RenderDrawLine(ren, (int)(cx - 5), (int)(cy - 5), (int)(cx + 5), (int)(cy + 5));
        }
    }
}

void draw_move_pad(SDL_Renderer *ren) {
    if (!move_pad_open) return;
    const ThemePalette *th = cur_theme();
    SDL_Rect box, title_r, close_r, btns[MPAD_COUNT];
    get_move_pad_rect(&box, &title_r, &close_r, btns);

    if (!move_pad_ghost) {
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &box);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &box);

        /* ドラッグ用タイトルバー & 閉じるボタン */
        SDL_Color tfg = { 235, 240, 248, 255 };
        SDL_SetRenderDrawColor(ren, 40, 95, 165, 255);
        SDL_RenderFillRect(ren, &title_r);
        SDL_SetRenderDrawColor(ren, 160, 50, 50, 255);
        SDL_RenderFillRect(ren, &close_r);
        draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "設定ｳｨﾝﾄﾞｳ" : "3D MOVE CFG",
                           title_r.x, title_r.y, title_r.w, title_r.h, tfg);
        draw_text_centered(ren, font_xs, "×", close_r.x, close_r.y, close_r.w, close_r.h, tfg);
    }

    for (int i = 0; i < MPAD_COUNT; i++) {
        SDL_Rect r = btns[i];
        bool is_hov = (i == move_pad_hover);
        bool is_on = (i == MPAD_NOCLIP && fp_noclip) ||
                     (i == MPAD_AUTOVISIT && fp_autovisit) ||
                     (i == MPAD_DOWN_MODE);
        SDL_Color down_c = (fp_down_mode == FP_DOWN_STRAFE_BACK) ? th->accent_cyan : th->accent_green;
        SDL_Color on_c = (i == MPAD_NOCLIP) ? th->accent_orange :
                         (i == MPAD_AUTOVISIT) ? th->accent_cyan :
                         down_c;
        SDL_Color bg = (is_hov || is_on) ? th->list_sel_bg : th->bg;
        SDL_Color bd = is_hov ? th->accent_yellow : (is_on ? on_c : th->box_border);
        SDL_Color fg = is_hov ? th->accent_yellow : (is_on ? on_c : th->text_dim);
        SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
        SDL_RenderFillRect(ren, &r);
        SDL_SetRenderDrawColor(ren, bd.r, bd.g, bd.b, 255);
        SDL_RenderDrawRect(ren, &r);
        draw_move_pad_icon(ren, i, r, fg);
    }

    if (!move_pad_ghost) {
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect info_r = { box.x + 2, box.y + box.h - info_h, box.w - 4, info_h - 2 };
    SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderFillRect(ren, &info_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, info_r.y, box.x + box.w, info_r.y);

    const char *lbl = (ui_lang == LANG_JA) ? "n / v / x / u 設定" : "n / v / x cfg";
    if (move_pad_hover == MPAD_NOCLIP) {
        lbl = ui_lang == LANG_JA ? (fp_noclip ? "n すり抜け:ON" : "n すり抜け:OFF")
                                 : (fp_noclip ? "n NoClip:ON" : "n NoClip:OFF");
    } else if (move_pad_hover == MPAD_AUTOVISIT) {
        lbl = ui_lang == LANG_JA ? (fp_autovisit ? "v 自動踏破:ON" : "v 自動踏破:OFF")
                                 : (fp_autovisit ? "v AutoVisit:ON" : "v AutoVisit:OFF");
    } else if (move_pad_hover == MPAD_DOWN_MODE) {
        lbl = ui_lang == LANG_JA
            ? ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "x ↓:後退"
                                                     : "x ↓:回転")
            : ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "x Dn:Back"
                                                     : "x Dn:Turn180");

    }
    draw_text_centered(ren, font_xs, lbl, info_r.x, info_r.y, info_r.w, info_r.h,
                       (move_pad_hover >= 0) ? th->accent_yellow : th->text_sub);

    draw_resize_grip(ren, &move_pad_resize_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    draw_resize_grip_bl(ren, &move_pad_resize_l_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    } else {
        int min_x = btns[0].x, min_y = btns[0].y;
        int max_x = btns[0].x + btns[0].w, max_y = btns[0].y + btns[0].h;
        for (int i = 1; i < MPAD_COUNT; i++) {
            if (btns[i].x < min_x) min_x = btns[i].x;
            if (btns[i].y < min_y) min_y = btns[i].y;
            if (btns[i].x + btns[i].w > max_x) max_x = btns[i].x + btns[i].w;
            if (btns[i].y + btns[i].h > max_y) max_y = btns[i].y + btns[i].h;
        }
        SDL_Rect frame_r = { min_x - 2, min_y - 2, (max_x - min_x) + 4, (max_y - min_y) + 4 };
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 200);
        SDL_RenderDrawRect(ren, &frame_r);
    }
}




/* === アプリ内フローティング窓 (2Dマップ / 3Dビュー) === */
bool map2d_float_open = false;
int map2d_float_x = 40, map2d_float_y = 60, map2d_float_w = 420, map2d_float_h = 444;
bool map2d_float_dragging = false, map2d_float_resizing = false;
int map2d_float_drag_ox = 0, map2d_float_drag_oy = 0;
SDL_Rect map2d_float_resize_rect = { 0, 0, 0, 0 };
SDL_Rect map2d_float_resize_l_rect = { 0, 0, 0, 0 };
bool map2d_float_resizing_left = false;

bool view3d_float_open = false;
int view3d_float_x = 480, view3d_float_y = 80, view3d_float_w = 440, view3d_float_h = 340;
bool view3d_float_dragging = false, view3d_float_resizing = false;
int view3d_float_drag_ox = 0, view3d_float_drag_oy = 0;
SDL_Rect view3d_float_resize_rect = { 0, 0, 0, 0 };
SDL_Rect view3d_float_resize_l_rect = { 0, 0, 0, 0 };
bool view3d_float_resizing_left = false;

static void get_float_rects_common(int *x, int *y, int *w, int *h, int min_w, int min_h,
                                   SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body) {
    int title_h = 18;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (*w < min_w) *w = min_w;
    if (*h < min_h) *h = min_h;
    clamp_float_pos_title_1px(x, y, *w, title_h, ww, wh);
    if (out_box)   *out_box   = (SDL_Rect){ *x, *y, *w, *h };
    if (out_title) *out_title = (SDL_Rect){ *x, *y, *w - title_h, title_h };
    if (out_close) *out_close = (SDL_Rect){ *x + *w - title_h, *y, title_h, title_h };
    if (out_body)  *out_body  = (SDL_Rect){ *x + 2, *y + title_h + 2, *w - 4, *h - title_h - 4 };
}

void get_map2d_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body) {
    get_float_rects_common(&map2d_float_x, &map2d_float_y, &map2d_float_w, &map2d_float_h,
                           240, 260, out_box, out_title, out_close, out_body);
}

void get_headup_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body) {
    get_float_rects_common(&headup_float_x, &headup_float_y, &headup_float_w, &headup_float_h,
                           180, 198, out_box, out_title, out_close, out_body);
}

void get_view3d_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body) {
    get_float_rects_common(&view3d_float_x, &view3d_float_y, &view3d_float_w, &view3d_float_h,
                           120, 100, out_box, out_title, out_close, out_body);
}

static void draw_float_frame(SDL_Renderer *ren, SDL_Rect box, SDL_Rect title, SDL_Rect close_r,
                             const char *label, SDL_Rect *out_resize) {
    SDL_Color fg = { 235, 240, 248, 255 };
    SDL_SetRenderDrawColor(ren, 12, 16, 24, 245);
    SDL_RenderFillRect(ren, &box);
    SDL_SetRenderDrawColor(ren, 40, 95, 165, 255);
    SDL_RenderFillRect(ren, &title);
    SDL_SetRenderDrawColor(ren, 160, 50, 50, 255);
    SDL_RenderFillRect(ren, &close_r);
    SDL_SetRenderDrawColor(ren, 120, 170, 220, 255);
    SDL_RenderDrawRect(ren, &box);
    draw_text_centered(ren, font_xs, label, title.x, title.y, title.w, title.h, fg);
    draw_text_centered(ren, font_xs, "×", close_r.x, close_r.y, close_r.w, close_r.h, fg);
    draw_resize_grip(ren, out_resize, box, (SDL_Color){ 160, 175, 200, 220 });
}

void draw_floating_3d_window(SDL_Renderer *ren) {
    if (!view3d_float_open) return;
    SDL_Rect box, title, close_r, body;
    get_view3d_float_rects(&box, &title, &close_r, &body);
    draw_float_frame(ren, box, title, close_r, ui_lang == LANG_JA ? "3Dビュー" : "3D View", &view3d_float_resize_rect);
    last_fp_rect = body;
    last_fp_visible = true;
    render_first_person_view(ren, body.x, body.y, body.w, body.h);
    draw_resize_grip(ren, &view3d_float_resize_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    draw_resize_grip_bl(ren, &view3d_float_resize_l_rect, box, (SDL_Color){ 160, 175, 200, 220 });
}

void draw_floating_2d_window(SDL_Renderer *ren) {
    if (!map2d_float_open) return;
    SDL_Rect box, title, close_r, body;
    get_map2d_float_rects(&box, &title, &close_r, &body);
    draw_float_frame(ren, box, title, close_r, ui_lang == LANG_JA ? "2Dマップ" : "2D Map", &map2d_float_resize_rect);
    draw_2d_map_grid(ren, body.x, body.y, body.w, body.h);
    draw_resize_grip(ren, &map2d_float_resize_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    draw_resize_grip_bl(ren, &map2d_float_resize_l_rect, box, (SDL_Color){ 160, 175, 200, 220 });
}

void draw_floating_headup_window(SDL_Renderer *ren) {
    if (!headup_float_open) return;
    SDL_Rect box, title, close_r, body;
    get_headup_float_rects(&box, &title, &close_r, &body);
    draw_float_frame(ren, box, title, close_r, ui_lang == LANG_JA ? "ヘッドアップ" : "Head-Up", &headup_float_resize_rect);
    draw_2d_map_grid_ex(ren, body.x, body.y, body.w, body.h, true);
    draw_resize_grip(ren, &headup_float_resize_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    draw_resize_grip_bl(ren, &headup_float_resize_l_rect, box, (SDL_Color){ 160, 175, 200, 220 });
}

void get_info_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body) {
    get_float_rects_common(&info_float_x, &info_float_y, &info_float_w, &info_float_h,
                           180, 48, out_box, out_title, out_close, out_body);
}

void draw_floating_info_window(SDL_Renderer *ren) {
    if (!info_float_open) return;
    if (info_float_y < 0) info_float_y = 0;
    bool ghost = info_float_ghost;
    SDL_Rect box, title, close_r, body;
    get_info_float_rects(&box, &title, &close_r, &body);
    if (ghost) {
        const ThemePalette *th = cur_theme();
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &body);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &body);
    } else {
        draw_float_frame(ren, box, title, close_r, ui_lang == LANG_JA ? "情報パネル" : "Info Panel", &info_float_resize_rect);
    }
    SDL_RenderSetClipRect(ren, &body);
    int content_end_y = draw_info_panel_contents(ren, body.x + 8, body.y + 6, body.w - 16, body.y + body.h - 4);
    SDL_RenderSetClipRect(ren, NULL);
    int needed_h = (content_end_y - box.y) + 6;
    if (needed_h < 48) needed_h = 48;
    if (info_float_h != needed_h && !info_float_resizing && !info_float_resizing_left) {
        /* 項目の増減に合わせて拡大・縮小の両方に追従させる */
        info_float_h = needed_h;
    }
    if (!ghost) draw_resize_grip(ren, &info_float_resize_rect, box, (SDL_Color){ 160, 175, 200, 220 });
    if (!ghost) draw_resize_grip_bl(ren, &info_float_resize_l_rect, box, (SDL_Color){ 160, 175, 200, 220 });
}

SDL_Rect get_info_menu_rect(void) {
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int mw = 210;
    int mh = item_h * INFO_MENU_COUNT + 8;
    int x = info_menu_x, y = info_menu_y;
    int win_w = DEFAULT_WIN_W, win_h = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &win_w, &win_h);
    if (x + mw > win_w - 4) x = win_w - mw - 4;
    if (y + mh > win_h - 4) y = win_h - mh - 4;
    if (x < 4) x = 4;
    if (y < 4) y = 4;
    return (SDL_Rect){ x, y, mw, mh };
}

void draw_info_menu(SDL_Renderer *ren) {
    if (!info_menu_open) return;
    const ThemePalette *th = cur_theme();
    static const char *labels_ja[INFO_MENU_COUNT] = {
        "ヘッダー (タイトル)",
        "座標・階層",
        "床・壁の状態",
        "メモ欄",
        "フッター"
    };
    static const char *labels_en[INFO_MENU_COUNT] = {
        "Header (Title)",
        "Coords / Floor",
        "Cell Status",
        "Memo Box",
        "Footer"
    };
    const char **labels = (ui_lang == LANG_JA) ? labels_ja : labels_en;
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect mr = get_info_menu_rect();

    SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 245);
    SDL_RenderFillRect(ren, &mr);
    SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
    SDL_RenderDrawRect(ren, &mr);

    for (int i = 0; i < INFO_MENU_COUNT; i++) {
        SDL_Rect ir = { mr.x + 2, mr.y + 4 + i * item_h, mr.w - 4, item_h };
        if (i == info_menu_hover) {
            SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
            SDL_RenderFillRect(ren, &ir);
        }
        bool shown = ((info_panel_hidden_mask & (1u << i)) == 0);
        char buf[128];
        snprintf(buf, sizeof(buf), "%s %s", shown ? (ui_lang == LANG_JA ? "[o]" : "[x]") : "[ ]", labels[i]);
        draw_text(ren, font_sm, buf, ir.x + 8, ir.y + 4,
                  (i == info_menu_hover) ? th->accent_yellow : (shown ? th->text_main : th->text_sub));
    }
}
