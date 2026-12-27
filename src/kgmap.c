#include "kgmap.h"

static const ThemePalette THEMES[THEME_MAX] = {
    /* 0: THEME_DARK */
    {
        "ダーク", "Dark",
        {22, 24, 28, 255},      {46, 50, 58, 255},
        {44, 86, 118, 255},     {55, 42, 68, 255},
        {34, 38, 44, 255},      {70, 75, 85, 255},
        {45, 75, 105, 255},
        {235, 235, 235, 255},   {145, 150, 160, 255},   {90, 95, 105, 255},
        {100, 225, 225, 255},   {255, 210, 80, 255},    {90, 230, 130, 255},
        {255, 165, 80, 255},    {255, 110, 110, 255},
        {235, 235, 235, 255},   {255, 200, 60, 255},    {90, 200, 255, 255},
        {255, 95, 95, 255},     {170, 170, 190, 255},
        {14, 17, 22, 255},      {38, 45, 58, 255},
        {16, 19, 24, 255},      {46, 53, 64, 255},
        {84, 92, 106, 255},     {128, 138, 156, 255},   {52, 58, 68, 255}
    },
    /* 1: THEME_LIGHT */
    {
        "ライト", "Light",
        {242, 244, 247, 255},   {202, 210, 220, 255},
        {172, 212, 248, 255},   {196, 182, 216, 255},
        {255, 255, 255, 255},   {150, 160, 175, 255},
        {200, 224, 248, 255},
        {24, 28, 36, 255},      {82, 92, 106, 255},     {135, 145, 158, 255},
        {0, 128, 145, 255},     {180, 110, 0, 255},     {20, 145, 65, 255},
        {210, 95, 15, 255},     {205, 42, 42, 255},
        {28, 36, 52, 255},      {215, 125, 10, 255},    {25, 125, 215, 255},
        {215, 45, 45, 255},     {95, 105, 122, 255},
        {182, 192, 206, 255},   {226, 232, 240, 255},
        {172, 182, 196, 255},   {216, 222, 232, 255},
        {142, 152, 168, 255},   {68, 78, 94, 255},      {108, 118, 134, 255}
    },
    /* 2: THEME_SEPIA */
    {
        "セピア", "Sepia",
        {240, 232, 214, 255},   {208, 194, 168, 255},
        {182, 206, 162, 255},   {186, 168, 188, 255},
        {248, 242, 228, 255},   {162, 142, 114, 255},
        {224, 206, 174, 255},
        {48, 36, 26, 255},      {102, 84, 66, 255},     {148, 132, 112, 255},
        {32, 118, 112, 255},    {168, 96, 14, 255},     {44, 128, 62, 255},
        {192, 82, 24, 255},     {185, 40, 36, 255},
        {64, 44, 28, 255},      {198, 86, 28, 255},     {36, 122, 92, 255},
        {190, 42, 38, 255},     {122, 108, 90, 255},
        {176, 160, 134, 255},   {224, 212, 190, 255},
        {162, 146, 120, 255},   {212, 198, 174, 255},
        {148, 130, 106, 255},   {84, 66, 48, 255},      {112, 94, 72, 255}
    },
    /* 3: THEME_GREEN_CRT */
    {
        "グリーンCRT", "Green CRT",
        {10, 20, 14, 255},      {26, 56, 38, 255},
        {26, 78, 52, 255},      {32, 26, 48, 255},
        {14, 30, 20, 255},      {46, 110, 68, 255},
        {26, 78, 46, 255},
        {145, 245, 165, 255},   {88, 172, 110, 255},    {52, 106, 68, 255},
        {85, 235, 215, 255},    {235, 210, 85, 255},    {105, 255, 145, 255},
        {255, 180, 75, 255},    {255, 105, 95, 255},
        {110, 250, 145, 255},   {245, 205, 70, 255},    {75, 235, 235, 255},
        {255, 105, 90, 255},    {95, 180, 125, 255},
        {8, 18, 12, 255},       {22, 48, 32, 255},
        {10, 22, 14, 255},      {28, 58, 38, 255},
        {42, 102, 62, 255},     {95, 215, 130, 255},    {24, 62, 38, 255}
    },
    /* 4: THEME_HIGH_CONTRAST */
    {
        "ハイコントラスト", "High Contrast",
        {0, 0, 0, 255},         {64, 64, 72, 255},
        {30, 88, 142, 255},     {68, 24, 88, 255},
        {16, 16, 20, 255},      {180, 180, 195, 255},
        {0, 90, 160, 255},
        {255, 255, 255, 255},   {200, 205, 215, 255},   {125, 130, 140, 255},
        {0, 245, 255, 255},     {255, 230, 0, 255},     {0, 255, 110, 255},
        {255, 150, 0, 255},     {255, 65, 65, 255},
        {255, 255, 255, 255},   {255, 220, 0, 255},     {0, 225, 255, 255},
        {255, 55, 55, 255},     {200, 200, 220, 255},
        {0, 0, 0, 255},         {28, 32, 42, 255},
        {0, 0, 0, 255},         {36, 40, 50, 255},
        {78, 86, 102, 255},     {230, 235, 245, 255},   {32, 36, 46, 255}
    }
};

MapData map;
static MapData *undo_stack = NULL;
static int undo_count = 0;
static int undo_pos = 0;

TTF_Font *font_xs = NULL;
TTF_Font *font_sm = NULL;
TTF_Font *font_md = NULL;
int loaded_font_base = 0;

int ui_lang = LANG_JA;
int ui_theme = THEME_DARK;
int view_mode = MODE_OVERVIEW;       /* Tabで俯瞰/主観切替 */
bool fp_show_help = true;           /* 主観モード中に3で操作キー表示トグル */
bool fp_noclip = false;              /* 主観モード中にnで壁すり抜けトグル */
bool fp_autovisit = false;           /* 主観モード中にvで自動踏破トグル */
int fp_down_mode = FP_DOWN_TURN_ONLY; /* xで↓動作を2種切替 (回転/後退) */
int pending_wall = PENDING_NONE;     /* 特殊壁・コンベアの2タッチ待機状態 */
bool tp_mode = false;                /* tキー: テレポーテーション計測モード */
int tp_orig_f = 0;
int tp_orig_x = 0;
int tp_orig_y = 0;
bool warp_select_mode = false;       /* wキー: 同一階層ワープ先選択モード */
int warp_orig_x = 0;
int warp_orig_y = 0;
int confirm_warp_x = 0;
int confirm_warp_y = 0;
static int confirm_lock_x = 0;
static int confirm_lock_y = 0;
int confirm_del_dungeon_idx = 0;
static char confirm_del_file_path[512] = "";
char confirm_del_file_disp[128] = "";
char rename_src_path[512] = "";
char rename_src_disp[128] = "";
bool map_dirty = false;
static int saved_undo_pos = 0;
bool needs_redraw = true;

#ifdef __EMSCRIPTEN__
bool g_exiting_web = false;
bool web_ime_active = false;
#endif

/* 矩形コピー・カット・ペースト用ステート */
int clip_mode = CLIP_NONE;
bool clip_is_cut = false;
static int clip_orig_f = 0;
int clip_x1 = 0, clip_y1 = 0;
static int clip_w = 0, clip_h = 0;
int clip_rot = 0; /* 0:0度, 1:時計回り90度, 2:180度, 3:反時計回り90度 */
static Cell clip_cells[24][24];
static WarpDest clip_warps[24][24];

int wrap_coord(int v, int sz) {
    int r = v % sz;
    return (r < 0) ? (r + sz) : r;
}

static uint8_t rotate_wall_dir_cw(uint8_t w, int dir_from, int dir_to) {
    if (w == WALL_ONEWAY_POS || w == WALL_ONEWAY_NEG) {
        bool pos_from = (dir_from == 0 || dir_from == 1);
        bool pos_to   = (dir_to == 0 || dir_to == 1);
        if (pos_from == pos_to) return w;
        return (w == WALL_ONEWAY_POS) ? WALL_ONEWAY_NEG : WALL_ONEWAY_POS;
    }
    if (w == WALL_BARRED_POS || w == WALL_BARRED_NEG) {
        bool pos_from = (dir_from == 0 || dir_from == 1);
        bool pos_to   = (dir_to == 0 || dir_to == 1);
        if (pos_from == pos_to) return w;
        return (w == WALL_BARRED_POS) ? WALL_BARRED_NEG : WALL_BARRED_POS;
    }
    return w;
}

static uint8_t rotate_tile_cw(uint8_t t) {
    switch (t) {
        case TILE_CONV_N: return TILE_CONV_E;
        case TILE_CONV_E: return TILE_CONV_S;
        case TILE_CONV_S: return TILE_CONV_W;
        case TILE_CONV_W: return TILE_CONV_N;
        default: return t;
    }
}

void get_clip_rotated_dims(int *rw, int *rh) {
    if (clip_rot % 2 == 0) {
        *rw = clip_w;
        *rh = clip_h;
    } else {
        *rw = clip_h;
        *rh = clip_w;
    }
}

void get_clip_rotated_cell(int rdx, int rdy, Cell *out_c, WarpDest *out_w) {
    int sx = 0, sy = 0;
    if (clip_rot == 0) {
        sx = rdx;
        sy = rdy;
    } else if (clip_rot == 1) {
        /* 時計回り90度: (sx, sy) -> (sy, clip_w - 1 - sx) */
        sx = clip_w - 1 - rdy;
        sy = rdx;
    } else if (clip_rot == 2) {
        sx = clip_w - 1 - rdx;
        sy = clip_h - 1 - rdy;
    } else {
        /* 反時計回り90度: (sx, sy) -> (clip_h - 1 - sy, sx) */
        sx = rdy;
        sy = clip_h - 1 - rdx;
    }
    Cell c = clip_cells[sy][sx];
    WarpDest w = clip_warps[sy][sx];
    for (int step = 0; step < clip_rot; step++) {
        uint8_t old_n = c.n, old_e = c.e, old_s = c.s, old_w = c.w;
        c.n = rotate_wall_dir_cw(old_w, 3, 0);
        c.e = rotate_wall_dir_cw(old_n, 0, 1);
        c.s = rotate_wall_dir_cw(old_e, 1, 2);
        c.w = rotate_wall_dir_cw(old_s, 2, 3);
        c.tile = rotate_tile_cw(c.tile);
    }
    *out_c = c;
    *out_w = w;
}

static void capture_clip_rect(int f, int ax, int ay, int bx, int by) {
    int x0 = (ax < bx) ? ax : bx;
    int x1 = (ax > bx) ? ax : bx;
    int y0 = (ay < by) ? ay : by;
    int y1 = (ay > by) ? ay : by;
    clip_orig_f = f;
    clip_x1 = x0;
    clip_y1 = y0;
    clip_w = x1 - x0 + 1;
    clip_h = y1 - y0 + 1;
    clip_rot = 0;
    for (int dy = 0; dy < clip_h; dy++) {
        for (int dx = 0; dx < clip_w; dx++) {
            clip_cells[dy][dx] = map.grid[f][y0 + dy][x0 + dx];
            clip_warps[dy][dx] = map.warps[f][y0 + dy][x0 + dx];
        }
    }
}



static void apply_clip_paste(int f, int base_x, int base_y) {
    int sz = map.size;
    int rw = 0, rh = 0;
    get_clip_rotated_dims(&rw, &rh);

    history_push();

    /* カット時は元範囲のセルおよび四方隣接セル側の対向壁を両面消去 */
    if (clip_is_cut) {
        for (int dy = 0; dy < clip_h; dy++) {
            for (int dx = 0; dx < clip_w; dx++) {
                int ox_c = clip_x1 + dx;
                int oy_c = clip_y1 + dy;
                memset(&map.grid[clip_orig_f][oy_c][ox_c], 0, sizeof(Cell));
                memset(&map.warps[clip_orig_f][oy_c][ox_c], 0, sizeof(WarpDest));
                map.grid[clip_orig_f][wrap_coord(oy_c + 1, sz)][ox_c].s = WALL_NONE;
                map.grid[clip_orig_f][wrap_coord(oy_c - 1, sz)][ox_c].n = WALL_NONE;
                map.grid[clip_orig_f][oy_c][wrap_coord(ox_c - 1, sz)].e = WALL_NONE;
                map.grid[clip_orig_f][oy_c][wrap_coord(ox_c + 1, sz)].w = WALL_NONE;
            }
        }
    }

    /* マップ端ループ対応で貼り付け＋外周壁の両面同期 */
    for (int rdy = 0; rdy < rh; rdy++) {
        for (int rdx = 0; rdx < rw; rdx++) {
            int tx = wrap_coord(base_x + rdx, sz);
            int ty = wrap_coord(base_y + rdy, sz);
            Cell rc;
            WarpDest rwd;
            get_clip_rotated_cell(rdx, rdy, &rc, &rwd);
            map.grid[f][ty][tx] = rc;
            if (rc.tile == TILE_WARP && rwd.active) {
                /* ワープ先座標も移動・回転差分に合わせてループ補正 */
                int odx = (int)rwd.dest_x - clip_x1;
                int ody = (int)rwd.dest_y - clip_y1;
                int nrdx = odx, nrdy = ody;
                if (clip_rot == 1) {
                    nrdx = ody;
                    nrdy = clip_w - 1 - odx;
                } else if (clip_rot == 2) {
                    nrdx = clip_w - 1 - odx;
                    nrdy = clip_h - 1 - ody;
                } else if (clip_rot == 3) {
                    nrdx = clip_h - 1 - ody;
                    nrdy = odx;
                }
                rwd.dest_x = (uint8_t)wrap_coord(base_x + nrdx, sz);
                rwd.dest_y = (uint8_t)wrap_coord(base_y + nrdy, sz);
                map.warps[f][ty][tx] = rwd;
            } else {
                memset(&map.warps[f][ty][tx], 0, sizeof(WarpDest));
            }
        }
    }

    /* 貼り付け領域の壁を隣接セルおよびマップ端ループ反対側と同期 */
    for (int rdy = 0; rdy < rh; rdy++) {
        for (int rdx = 0; rdx < rw; rdx++) {
            int tx = wrap_coord(base_x + rdx, sz);
            int ty = wrap_coord(base_y + rdy, sz);
            Cell *tc = &map.grid[f][ty][tx];
            int ny_n = wrap_coord(ty + 1, sz);
            int ny_s = wrap_coord(ty - 1, sz);
            int nx_w = wrap_coord(tx - 1, sz);
            int nx_e = wrap_coord(tx + 1, sz);
            map.grid[f][ny_n][tx].s = tc->n;
            map.grid[f][ny_s][tx].n = tc->s;
            map.grid[f][ty][nx_w].e = tc->w;
            map.grid[f][ty][nx_e].w = tc->e;

            if (ty == sz - 1) map.grid[f][0][tx].s = tc->n;
            if (ty == 0)      map.grid[f][sz - 1][tx].n = tc->s;
            if (tx == 0)      map.grid[f][ty][sz - 1].e = tc->w;
            if (tx == sz - 1) map.grid[f][ty][0].w = tc->e;
        }
    }
    clip_is_cut = false;
}
char current_file[512] = DEFAULT_FILENAME;
char status_msg[256] = "Ready";
int input_mode = INPUT_NONE;

/* マウスホバー判定用ステート (2Dグリッドのみ) */
int hover_kind = HOVER_NONE;
int hover_x = -1, hover_y = -1;
int hover_dir = DIR_N;
int last_grid_ox = 0, last_grid_oy = 0, last_grid_cell_px = 0;
bool map2d_headup = false;
bool headup_float_open = false;
int headup_view_size = 7;
int size_menu_stage = 0;
int last_hu_grid_ox = 0, last_hu_grid_oy = 0, last_hu_grid_cell_px = 0;
bool headup_float_dragging = false, headup_float_resizing = false, headup_float_resizing_left = false;
int headup_float_x = 460, headup_float_y = 60, headup_float_w = 260, headup_float_h = 278;
int headup_float_drag_ox = 0, headup_float_drag_oy = 0;
SDL_Rect headup_float_resize_rect = {0}, headup_float_resize_l_rect = {0};
bool info_float_open = false;
bool info_float_dragging = false, info_float_resizing = false, info_float_resizing_left = false;
int info_float_x = 500, info_float_y = 60, info_float_w = 280, info_float_h = 420;
int info_float_drag_ox = 0, info_float_drag_oy = 0;
SDL_Rect info_float_resize_rect = {0}, info_float_resize_l_rect = {0};
uint32_t info_panel_hidden_mask = 0;
bool info_menu_open = false;
int info_menu_x = 0, info_menu_y = 0, info_menu_hover = -1;

/* 3Dビュー直接操作用ステート */
SDL_Rect last_fp_rect = { 0, 0, 0, 0 };
SDL_Rect last_fp_frame0 = { 0, 0, 0, 0 };
SDL_Rect last_fp_frame1 = { 0, 0, 0, 0 };
bool last_fp_visible = false;
int fp_hover_zone = FPZ_NONE;
static bool fp_press_active = false;
static bool map2d_swipe_active = false;
static int map2d_swipe_x = 0, map2d_swipe_y = 0;
static int fp_press_zone = FPZ_NONE;
static int fp_press_x = 0, fp_press_y = 0;
int fp_drag_flash_zone = FPZ_NONE;
Uint32 fp_drag_flash_until = 0;

static void execute_fp_zone_action(int fpz);
bool other_menu_open = false;

int float_z_order[FWIN_COUNT] = {
    FWIN_2D,
    FWIN_3D,
    FWIN_HEADUP,
    FWIN_INFO,
    FWIN_FLOOR_PAL,
    FWIN_WALL_PAL,
    FWIN_MOVE_PAD
};

static bool is_view_float_win(int id) {
    return (id == FWIN_2D || id == FWIN_3D || id == FWIN_HEADUP || id == FWIN_INFO);
}

void bring_float_to_front(int id) {
    /* 0..2: 下位グループ(2D/3D/ヘッドアップ)、3..5: 上位グループ(床/壁/移動パッド) に分離 */
    int start = is_view_float_win(id) ? 0 : 4;
    int end   = is_view_float_win(id) ? 3 : (FWIN_COUNT - 1);
    int pos = -1;
    for (int i = start; i <= end; i++) {
        if (float_z_order[i] == id) { pos = i; break; }
    }
    if (pos < 0 || pos == end) return;
    for (int i = pos; i < end; i++) {
        float_z_order[i] = float_z_order[i + 1];
    }
    float_z_order[end] = id;
    needs_redraw = true;
}
bool mouse_help_open = false;

static int hit_fp_zone(int mx, int my) {
    if (!last_fp_visible || last_fp_rect.w <= 0 || last_fp_rect.h <= 0) return FPZ_NONE;
    if (headup_float_open) {
        SDL_Rect hbox;
        get_headup_float_rects(&hbox, NULL, NULL, NULL);
        if (mx >= hbox.x && mx < hbox.x + hbox.w && my >= hbox.y && my < hbox.y + hbox.h) {
            return FPZ_NONE;
        }
    }
    if (wall_palette_open) {
        if (wall_pal_ghost) {
            if (is_point_over_wall_pal_icons(mx, my)) return FPZ_NONE;
        } else {
            SDL_Rect wbox;
            get_wall_pal_rect(&wbox, NULL, NULL, NULL, NULL, NULL, NULL);
            if (mx >= wbox.x && mx < wbox.x + wbox.w && my >= wbox.y && my < wbox.y + wbox.h) {
                return FPZ_NONE;
            }
        }
    }
    if (floor_palette_open) {
        if (floor_pal_ghost) {
            if (is_point_over_floor_pal_icons(mx, my)) return FPZ_NONE;
        } else {
            SDL_Rect fbox;
            get_floor_pal_rect(&fbox, NULL, NULL, NULL, NULL, NULL, NULL);
            if (mx >= fbox.x && mx < fbox.x + fbox.w && my >= fbox.y && my < fbox.y + fbox.h) {
                return FPZ_NONE;
            }
        }
    }
    if (mx < last_fp_rect.x || mx >= last_fp_rect.x + last_fp_rect.w ||
        my < last_fp_rect.y || my >= last_fp_rect.y + last_fp_rect.h) {
        return FPZ_NONE;
    }
    SDL_Rect f0 = last_fp_frame0;
    SDL_Rect f1 = last_fp_frame1;
    if (f1.w <= 0 || f1.h <= 0) return FPZ_NONE;

    int turn_margin = last_fp_rect.w / 12;
    if (turn_margin < 24) turn_margin = 24;

    /* 1. 左右端の狭い旋回ゾーン */
    if (mx < last_fp_rect.x + turn_margin) return FPZ_TURN_L;
    if (mx >= last_fp_rect.x + last_fp_rect.w - turn_margin) return FPZ_TURN_R;

    /* 2. 上端（奥枠 frame[1] より上）は前進 */
    if (my < f1.y) return FPZ_MOVE_FWD;

    /* 3. 左右の壁設置ゾーン（実際の奥枠 frame[1] の左右端を境目にする） */
    if (mx < f1.x) {
        if (mx >= f0.x) return FPZ_PLACE_WALL_L;
        return FPZ_TURN_L;
    }
    if (mx >= f1.x + f1.w) {
        if (mx < f0.x + f0.w) return FPZ_PLACE_WALL_R;
        return FPZ_TURN_R;
    }

    /* 4. 奥枠 frame[1] の内側全体 = 前壁 */
    int f1_bot = f1.y + f1.h;
    if (my < f1_bot) return FPZ_PLACE_WALL_F;

    /* 5. 奥枠より下の床面: 上側(55%)は床設置、下側(45%)は後退/反転 */
    int f0_bot = f0.y + f0.h;
    int floor_split = f1_bot + ((f0_bot - f1_bot) * 55) / 100;
    if (my < floor_split) return FPZ_PLACE_FLOOR;
    return FPZ_MOVE_BACK;
}

/* 壁長押し / ダブルクリック用サブメニュー */
bool wall_menu_open = false;
static int wall_menu_x = 0, wall_menu_y = 0;
int wall_menu_dir = DIR_N;
static int wall_menu_px = 0, wall_menu_py = 0;
int wall_menu_hover = -1;
int wall_menu_sub_hover = -1; /* 0:POS(北/東), 1:NEG(南/西) */

static bool wall_press_active = false;
static bool wall_longpress_fired = false;
static Uint32 wall_press_start = 0;
static int wall_press_x = -1, wall_press_y = -1, wall_press_dir = DIR_N;

/* 壁固定ブラシ & 壁メニュー項目の長押し/ダブルクリック判定用 */
uint8_t wall_brush_type = WALL_NONE; /* WALL_NONE: 通常壁ON / 各種壁OFF */
static bool wmenu_item_press = false;
static bool wmenu_item_lp_fired = false;
static Uint32 wmenu_item_press_start = 0;
static int wmenu_item_main = -1, wmenu_item_sub = -1;
static Uint32 last_wmenu_click_tick = 0;
static int last_wmenu_main = -1, last_wmenu_sub = -1;
static int last_wmenu_mx = -9999, last_wmenu_my = -9999;
static bool wmenu_last_applied = false;
static Uint32 wmenu_last_apply_tick = 0;
static int wmenu_last_apply_main = -1, wmenu_last_apply_sub = -1;
static int wmenu_last_apply_mx = -9999, wmenu_last_apply_my = -9999;

/* 厳密なダブルクリック判定用 */
/* 床長押し / ダブルクリック用サブメニュー & 固定ブラシ */
int floor_brush_kind = FBRUSH_VISITED;
uint8_t floor_brush_tile = TILE_NONE;
bool floor_brush_pinned = false;
bool wall_brush_pinned = false;

static bool fpal_press_active = false;
static bool fpal_lp_fired = false;
static Uint32 fpal_press_start = 0;
static int fpal_press_idx = -1;
static Uint32 last_fpal_click_tick = 0;
static int last_fpal_click_idx = -1;

static bool wpal_press_active = false;
static bool wpal_lp_fired = false;
static Uint32 wpal_press_start = 0;
static int wpal_press_idx = -1;
static Uint32 last_wpal_click_tick = 0;
static int last_wpal_click_idx = -1;

bool floor_menu_open = false;
static int floor_menu_x = 0, floor_menu_y = 0;
static int floor_menu_px = 0, floor_menu_py = 0;
int floor_menu_hover = -1;
int floor_menu_sub_hover = -1;

static bool floor_press_active = false;
static bool floor_longpress_fired = false;
static Uint32 floor_press_start = 0;
static int floor_press_x = -1, floor_press_y = -1;

/* 床メニュー項目自体の長押し/ダブルクリック判定用 */
static bool fmenu_item_press = false;
static bool fmenu_item_lp_fired = false;
static Uint32 fmenu_item_press_start = 0;
static int fmenu_item_main = -1, fmenu_item_sub = -1;
static Uint32 last_fmenu_click_tick = 0;
static int last_fmenu_main = -1, last_fmenu_sub = -1;
static int last_fmenu_mx = -9999, last_fmenu_my = -9999;
/* 床メニュー項目のシングルクリック即適用後のダブルクリック固定化用 */
static bool fmenu_last_applied = false;
static Uint32 fmenu_last_apply_tick = 0;
static int fmenu_last_apply_main = -1, fmenu_last_apply_sub = -1;
static int fmenu_last_apply_mx = -9999, fmenu_last_apply_my = -9999;

/* 厳密な床ダブルクリック判定用 */
static Uint32 last_floor_click_tick = 0;
static int last_floor_click_x = -1, last_floor_click_y = -1;
static int last_floor_click_mx = -9999, last_floor_click_my = -9999;

int get_floor_sub_count(int main_idx) {
    switch (main_idx) {
        case FMENU_CLEAR:    return 3; /* 床のみ, 床・壁, 踏破色 */
        case FMENU_FLOOR:    return 3; /* 上り, 下り, EV */
        case FMENU_TRAP:     return 4; /* ピット, シュート, 回転, ワープ */
        case FMENU_SPECIAL:  return 2; /* ダーク, 魔法禁止 */
        case FMENU_CONVEYOR: return 4; /* 北, 東, 南, 西 */
        case FMENU_OTHER:    return 3; /* スイッチ, Msg, 石 */
        default:             return 0;
    }
}

static bool floor_menu_item_to_action(int main_idx, int sub_idx, int *out_kind, uint8_t *out_tile) {
    if (main_idx == FMENU_CLEAR) {
        if (sub_idx == 0) { *out_kind = FBRUSH_CLEAR;         *out_tile = TILE_NONE; return true; }
        if (sub_idx == 1) { *out_kind = FBRUSH_CLEAR_ALL;     *out_tile = TILE_NONE; return true; }
        if (sub_idx == 2) { *out_kind = FBRUSH_CLEAR_VISITED; *out_tile = TILE_NONE; return true; }
        return false;
    }
    if (main_idx == FMENU_ENEMY)   { *out_kind = FBRUSH_TILE;    *out_tile = TILE_ENEMY; return true; }
    if (main_idx == FMENU_EVENT)   { *out_kind = FBRUSH_TILE;    *out_tile = TILE_EVENT; return true; }
    if (main_idx == FMENU_FLOOR) {
        static const uint8_t t[3] = { TILE_STAIR_UP, TILE_STAIR_DN, TILE_ELEVATOR };
        if (sub_idx >= 0 && sub_idx < 3) { *out_kind = FBRUSH_TILE; *out_tile = t[sub_idx]; return true; }
    } else if (main_idx == FMENU_TRAP) {
        static const uint8_t t[4] = { TILE_PIT, TILE_CHUTE, TILE_SPINNER, TILE_WARP };
        if (sub_idx >= 0 && sub_idx < 4) { *out_kind = FBRUSH_TILE; *out_tile = t[sub_idx]; return true; }
    } else if (main_idx == FMENU_SPECIAL) {
        static const uint8_t t[2] = { TILE_DARK, TILE_ANTIMAGIC };
        if (sub_idx >= 0 && sub_idx < 2) { *out_kind = FBRUSH_TILE; *out_tile = t[sub_idx]; return true; }
    } else if (main_idx == FMENU_CONVEYOR) {
        static const uint8_t t[4] = { TILE_CONV_N, TILE_CONV_E, TILE_CONV_S, TILE_CONV_W };
        if (sub_idx >= 0 && sub_idx < 4) { *out_kind = FBRUSH_TILE; *out_tile = t[sub_idx]; return true; }
    } else if (main_idx == FMENU_OTHER) {
        static const uint8_t t[3] = { TILE_SWITCH, TILE_MSG, TILE_ROCK };
        if (sub_idx >= 0 && sub_idx < 3) { *out_kind = FBRUSH_TILE; *out_tile = t[sub_idx]; return true; }
    }
    return false;
}

static void clear_warp_dest(int f, int x, int y);
void clear_floor_only(int f, int x, int y);
void clear_cell_and_walls(int f, int x, int y);

char input_buf[256] = "";
char composition_buf[MEMO_LEN] = "";
#ifdef __EMSCRIPTEN__
#endif

static void apply_floor_action_at(int f, int x, int y, int kind, uint8_t tile) {
    if (x < 0 || x >= map.size || y < 0 || y >= map.size) return;
    Cell *cell = &map.grid[f][y][x];
    if (kind == FBRUSH_CLEAR) {
        clear_floor_only(f, x, y);
    } else if (kind == FBRUSH_CLEAR_ALL) {
        clear_cell_and_walls(f, x, y);
    } else if (kind == FBRUSH_MEMO) {
        map.cx = x;
        map.cy = y;
        snprintf(input_buf, MEMO_LEN, "%.127s", cell->memo);
        composition_buf[0] = '\0';
        input_mode = INPUT_MEMO;
#ifdef __EMSCRIPTEN__
        web_open_text_input(ui_lang == LANG_JA ? "メモ入力:" : "Memo:", cell->memo);
#else
        SDL_StartTextInput();
#endif
        needs_redraw = true;
    } else if (kind == FBRUSH_CLEAR_VISITED) {
        if (cell->visited) {
            history_push();
            cell->visited = 0;
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA ? "踏破色を消去しました" : "Cleared visited");
        }
    } else if (kind == FBRUSH_MOVE) {
        int dx = x - map.cx;
        int dy = y - map.cy;
        if (dx != 0 || dy != 0) {
            int adx = (dx < 0) ? -dx : dx;
            int ady = (dy < 0) ? -dy : dy;
            if (ady >= adx) {
                map.dir = (dy > 0) ? DIR_N : DIR_S;
            } else {
                map.dir = (dx > 0) ? DIR_E : DIR_W;
            }
        }
        map.cx = x;
        map.cy = y;
    } else if (kind == FBRUSH_VISITED) {
        if (!cell->visited) {
            history_push();
            cell->visited = 1;
        }
        int dx = x - map.cx;
        int dy = y - map.cy;
        if (dx != 0 || dy != 0) {
            int adx = (dx < 0) ? -dx : dx;
            int ady = (dy < 0) ? -dy : dy;
            if (ady >= adx) {
                map.dir = (dy > 0) ? DIR_N : DIR_S;
            } else {
                map.dir = (dx > 0) ? DIR_E : DIR_W;
            }
        }
        map.cx = x;
        map.cy = y;
    } else if (kind == FBRUSH_TILE) {
        uint8_t next_t = tile;
        bool cycled_brush = false;
        set_all_pal_ghost(true);
        if (cell->tile == tile) {
            if (tile == TILE_STAIR_UP)      { next_t = TILE_STAIR_DN; cycled_brush = true; }
            else if (tile == TILE_STAIR_DN) { next_t = TILE_STAIR_UP; cycled_brush = true; }
            else if (tile == TILE_PIT)      { next_t = TILE_CHUTE;    cycled_brush = true; }
            else if (tile == TILE_CHUTE)    { next_t = TILE_PIT;      cycled_brush = true; }
            else if (tile == TILE_ENEMY)    { next_t = TILE_EVENT;    cycled_brush = true; }
            else if (tile == TILE_EVENT)    { next_t = TILE_ENEMY;    cycled_brush = true; }
            else if (tile == TILE_SPINNER)  { next_t = TILE_SWITCH;   cycled_brush = true; }
            else if (tile == TILE_SWITCH)   { next_t = TILE_SPINNER;  cycled_brush = true; }
            else if (tile == TILE_CONV_N)   { next_t = TILE_CONV_E;   cycled_brush = true; }
            else if (tile == TILE_CONV_E)   { next_t = TILE_CONV_S;   cycled_brush = true; }
            else if (tile == TILE_CONV_S)   { next_t = TILE_CONV_W;   cycled_brush = true; }
            else if (tile == TILE_CONV_W)   { next_t = TILE_CONV_N;   cycled_brush = true; }
            else                            { return; }
        }
        history_push();
        if (cell->tile == TILE_WARP && next_t != TILE_WARP) clear_warp_dest(f, x, y);
        if (next_t == TILE_WARP && cell->tile != TILE_WARP) {
            map.cx = x;
            map.cy = y;
            warp_select_mode = true;
            warp_orig_x = x;
            warp_orig_y = y;
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA ? "ワープ先を選択してください (クリック/Enter:確定 / Esc,w:取消)"
                                        : "Select warp target (Click/Enter:OK / Esc,w:Cancel)");
        } else {
            cell->tile = next_t;
            if (cycled_brush && floor_brush_kind == FBRUSH_TILE && floor_brush_tile == tile) {
                floor_brush_tile = next_t;
                snprintf(status_msg, sizeof(status_msg),
                         ui_lang == LANG_JA ? "床パレットを「%s」に切替しました"
                                            : "Floor palette cycled to: %s",
                         get_floor_brush_label(FBRUSH_TILE, next_t));
            }
        }
    }
    needs_redraw = true;
}

SDL_Rect get_floor_menu_rect(void) {
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int mw = (ui_lang == LANG_JA) ? 156 : 148;
    int mh = item_h * FMENU_COUNT + 8;
    int mx = floor_menu_px - mw / 2;
    int my = floor_menu_py - (4 + item_h / 2);
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (mx + mw > ww - 8) mx = ww - mw - 8;
    if (my + mh > wh - 8) my = wh - mh - 8;
    if (mx < 8) mx = 8;
    if (my < 8) my = 8;
    return (SDL_Rect){ mx, my, mw, mh };
}

SDL_Rect get_floor_submenu_rect(int main_idx) {
    SDL_Rect mr = get_floor_menu_rect();
    int cnt = get_floor_sub_count(main_idx);
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int sw = (ui_lang == LANG_JA) ? 164 : 156;
    int sh = item_h * cnt + 8;
    int sx = mr.x + mr.w;
    int sy = mr.y + 4 + main_idx * item_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (sx + sw > ww - 8) sx = mr.x - sw;
    if (sy + sh > wh - 8) sy = wh - sh - 8;
    if (sx < 8) sx = 8;
    if (sy < 8) sy = 8;
    return (SDL_Rect){ sx, sy, sw, sh };
}

static void set_floor_brush_mode(int kind, uint8_t tile, bool pinned);

static void handle_floor_secondary_action_ex(int gx, int gy, int px, int py, bool pinned) {
    (void)px;
    (void)py;
    if (gx < 0 || gx >= map.size || gy < 0 || gy >= map.size) return;
    Cell *c = &map.grid[map.cur_floor][gy][gx];
    floor_palette_open = true;
    save_layout_config();
    floor_pal_hover = -1;
    ensure_float_visible_on_open(FWIN_FLOOR_PAL);
    bring_float_to_front(FWIN_FLOOR_PAL);
    if (c->tile != TILE_NONE) {
        set_floor_brush_mode(FBRUSH_TILE, c->tile, pinned);
    } else if (c->memo[0] != '\0') {
        set_floor_brush_mode(FBRUSH_MEMO, TILE_NONE, pinned);
    } else if (c->visited) {
        set_floor_brush_mode(FBRUSH_VISITED, TILE_NONE, false);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "スポイト: 踏破色" : "Eyedropper: Visited");
    } else {
        set_floor_brush_mode(FBRUSH_CLEAR, TILE_NONE, false);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "スポイト: 床なし(消去)" : "Eyedropper: Empty (Clear)");
    }
    needs_redraw = true;
}

static void handle_floor_secondary_action(int gx, int gy, int px, int py) {
    handle_floor_secondary_action_ex(gx, gy, px, py, true);
}

static void close_floor_menu(void) {
    if (floor_menu_open) {
        floor_menu_open = false;
        floor_menu_hover = -1;
        floor_menu_sub_hover = -1;
        fmenu_item_press = false;
        fmenu_item_lp_fired = false;
        needs_redraw = true;
    }
}

static void update_floor_menu_hover(int mx, int my) {
    if (!floor_menu_open) return;
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect mr = get_floor_menu_rect();
    int old_h = floor_menu_hover;
    int old_s = floor_menu_sub_hover;

    int sub_cnt = get_floor_sub_count(floor_menu_hover);
    if (sub_cnt > 0) {
        SDL_Rect sr = get_floor_submenu_rect(floor_menu_hover);
        if (mx >= sr.x && mx < sr.x + sr.w && my >= sr.y && my < sr.y + sr.h) {
            int si = (my - (sr.y + 4)) / item_h;
            if (si >= 0 && si < sub_cnt) {
                floor_menu_sub_hover = si;
                if (old_s != floor_menu_sub_hover) needs_redraw = true;
                return;
            }
        }
        int bx0 = (mr.x < sr.x ? mr.x : sr.x);
        int bx1 = (mr.x + mr.w > sr.x + sr.w ? mr.x + mr.w : sr.x + sr.w);
        int by0 = sr.y - 6;
        int by1 = sr.y + sr.h + 6;
        if (mx >= bx0 && mx < bx1 && my >= by0 && my < by1 &&
            !(mx >= mr.x && mx < mr.x + mr.w && my >= mr.y && my < mr.y + mr.h)) {
            floor_menu_sub_hover = -1;
            if (old_s != floor_menu_sub_hover) needs_redraw = true;
            return;
        }
    }

    floor_menu_sub_hover = -1;
    if (mx >= mr.x && mx < mr.x + mr.w && my >= mr.y && my < mr.y + mr.h) {
        int mi = (my - (mr.y + 4)) / item_h;
        floor_menu_hover = (mi >= 0 && mi < FMENU_COUNT) ? mi : -1;
    } else {
        floor_menu_hover = -1;
    }
    if (old_h != floor_menu_hover || old_s != floor_menu_sub_hover) needs_redraw = true;
}


const char *get_floor_brush_label(int kind, uint8_t tile) {
    if (kind == FBRUSH_MEMO)          return (ui_lang == LANG_JA) ? "メモ入力" : "Edit Memo";
    if (kind == FBRUSH_MOVE)          return (ui_lang == LANG_JA) ? "現在地移動" : "Move Cursor";
    if (kind == FBRUSH_CLEAR)         return (ui_lang == LANG_JA) ? "消去（床のみ）" : "Clear (Floor)";
    if (kind == FBRUSH_CLEAR_ALL)     return (ui_lang == LANG_JA) ? "消去（床・壁）" : "Clear (Floor+Walls)";
    if (kind == FBRUSH_CLEAR_VISITED) return (ui_lang == LANG_JA) ? "消去（踏破色）" : "Clear (Visited)";
    if (kind == FBRUSH_VISITED)       return (ui_lang == LANG_JA) ? "踏破色ON・現在地移動" : "Visited ON & Move";
    if (tile < TILE_MAX) {
        static char buf[64];
        const char *raw = (ui_lang == LANG_JA) ? TILE_NAMES_JA[tile] : TILE_NAMES_EN[tile];
        snprintf(buf, sizeof(buf), "%s", raw);
        char *p = strstr(buf, " (");
        if (p) *p = '\0';
        return buf;
    }
    return (ui_lang == LANG_JA) ? "なし" : "None";
}

static void set_floor_brush_mode(int kind, uint8_t tile, bool pinned) {
    if (kind == FBRUSH_VISITED || kind == FBRUSH_MOVE) pinned = false;
    floor_brush_kind = kind;
    floor_brush_tile = tile;
    floor_brush_pinned = pinned;
    if (pinned) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "床パレットを「%s」に固定しました"
                                    : "Floor palette pinned to: %s",
                 get_floor_brush_label(kind, tile));
    } else {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "床パレットを「%s」に設定しました"
                                    : "Floor palette set to: %s",
                 get_floor_brush_label(kind, tile));
    }
}

static void set_floor_brush_pinned(int kind, uint8_t tile) {
    set_floor_brush_mode(kind, tile, true);
}

static void reset_floor_brush_to_default(void) {
    floor_brush_pinned = false;
    floor_brush_kind = fp_autovisit ? FBRUSH_VISITED : FBRUSH_MOVE;
    floor_brush_tile = TILE_NONE;
}

static void commit_floor_menu_selection(int main_idx, int sub_idx, bool pin_brush) {
    int kind = FBRUSH_VISITED;
    uint8_t tile = TILE_NONE;
    if (!floor_menu_item_to_action(main_idx, sub_idx, &kind, &tile)) return;
    if (pin_brush) {
        set_floor_brush_pinned(kind, tile);
    }
    apply_floor_action_at(map.cur_floor, floor_menu_x, floor_menu_y, kind, tile);
    close_floor_menu();
}

/* ダブルクリック成立時に直前のシングルクリック変更を Undo で取り消すためのフラグ */
static bool last_click_modified_wall = false;
static bool last_click_modified_floor = false;
static void toggle_solid_or_clear_wall(int f, int x, int y, int abs_dir);
static void perform_undo(void);

static Uint32 last_wall_click_tick = 0;
static int last_wall_click_x = -1, last_wall_click_y = -1, last_wall_click_dir = DIR_N;
static int last_wall_click_mx = -9999, last_wall_click_my = -9999;

static void set_wall_edge(int f, int x, int y, int abs_dir, uint8_t new_val);

SDL_Rect get_wall_menu_rect(void) {
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int mw = (ui_lang == LANG_JA) ? 148 : 140;
    int mh = item_h * WMENU_COUNT + 8;
    int mx = wall_menu_px - mw / 2;
    int my = wall_menu_py - (4 + item_h / 2);
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (mx + mw > ww - 8) mx = ww - mw - 8;
    if (my + mh > wh - 8) my = wh - mh - 8;
    if (mx < 8) mx = 8;
    if (my < 8) my = 8;
    return (SDL_Rect){ mx, my, mw, mh };
}

SDL_Rect get_wall_submenu_rect(int main_idx) {
    SDL_Rect mr = get_wall_menu_rect();
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int sw = (ui_lang == LANG_JA) ? 176 : 168;
    int sh = item_h * 2 + 8;
    int sx = mr.x + mr.w;
    int sy = mr.y + 4 + main_idx * item_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (sx + sw > ww - 8) sx = mr.x - sw;
    if (sy + sh > wh - 8) sy = wh - sh - 8;
    if (sx < 8) sx = 8;
    if (sy < 8) sy = 8;
    return (SDL_Rect){ sx, sy, sw, sh };
}

static bool wall_menu_item_to_type(int main_idx, int sub_idx, uint8_t *out_type) {
    if (main_idx == WMENU_DOOR)   { *out_type = WALL_DOOR;   return true; }
    if (main_idx == WMENU_LOCKED) { *out_type = WALL_LOCKED; return true; }
    if (main_idx == WMENU_SECRET) { *out_type = WALL_SECRET; return true; }
    if (main_idx == WMENU_GRATE)  { *out_type = WALL_GRATE;  return true; }
    if (main_idx == WMENU_BARRED) {
        if (sub_idx == 0) { *out_type = WALL_BARRED_POS; return true; }
        if (sub_idx == 1) { *out_type = WALL_BARRED_NEG; return true; }
        return false;
    }
    if (main_idx == WMENU_ONEWAY) {
        if (sub_idx == 0) { *out_type = WALL_ONEWAY_POS; return true; }
        if (sub_idx == 1) { *out_type = WALL_ONEWAY_NEG; return true; }
        return false;
    }
    return false;
}

const char *get_wall_brush_label(uint8_t wtype) {
    switch (wtype) {
        case WALL_DOOR:       return (ui_lang == LANG_JA) ? "扉" : "Door";
        case WALL_LOCKED:     return (ui_lang == LANG_JA) ? "鍵付き扉" : "Locked Door";
        case WALL_SECRET:     return (ui_lang == LANG_JA) ? "隠し扉" : "Secret Door";
        case WALL_GRATE:      return (ui_lang == LANG_JA) ? "鉄格子" : "Grate";
        case WALL_INVISIBLE:  return (ui_lang == LANG_JA) ? "見えない壁" : "Invisible Wall";
        case WALL_BARRED_POS: return (ui_lang == LANG_JA) ? "閂扉（北/東側）" : "Barred (N/E)";
        case WALL_BARRED_NEG: return (ui_lang == LANG_JA) ? "閂扉（南/西側）" : "Barred (S/W)";
        case WALL_ONEWAY_POS: return (ui_lang == LANG_JA) ? "一方通行（北/東）" : "One-Way (N/E)";
        case WALL_ONEWAY_NEG: return (ui_lang == LANG_JA) ? "一方通行（南/西）" : "One-Way (S/W)";
        default:              return (ui_lang == LANG_JA) ? "通常壁ON / 各種壁OFF" : "Solid / Clear";
    }
}

static void set_wall_brush_mode(uint8_t wtype, bool pinned) {
    if (wtype == WALL_NONE || wtype == WALL_SOLID) {
        wtype = WALL_NONE;
        pinned = false;
    }
    wall_brush_type = wtype;
    wall_brush_pinned = pinned;
    if (pinned) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "壁パレットを「%s」に固定しました"
                                    : "Wall palette pinned to: %s",
                 get_wall_brush_label(wtype));
    } else {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "壁パレットを「%s」に設定しました"
                                    : "Wall palette set to: %s",
                 get_wall_brush_label(wtype));
    }
}

static void set_wall_brush_pinned(uint8_t wtype) {
    set_wall_brush_mode(wtype, true);
}

static void reset_wall_brush_to_default(void) {
    wall_brush_pinned = false;
    wall_brush_type = WALL_NONE;
}

static void handle_wall_secondary_action_ex(int gx, int gy, int dir, int px, int py, bool pinned) {
    (void)px;
    (void)py;
    if (gx < 0 || gx >= map.size || gy < 0 || gy >= map.size) return;
    uint8_t w = get_cell_wall(&map.grid[map.cur_floor][gy][gx], dir);
    wall_palette_open = true;
    save_layout_config();
    wall_pal_hover = -1;
    ensure_float_visible_on_open(FWIN_WALL_PAL);
    bring_float_to_front(FWIN_WALL_PAL);
    if (w == WALL_NONE || w == WALL_SOLID) {
        set_wall_brush_mode(WALL_NONE, false);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA
                     ? (w == WALL_SOLID ? "スポイト: 通常壁" : "スポイト: 壁なし")
                     : (w == WALL_SOLID ? "Eyedropper: Solid Wall" : "Eyedropper: No Wall"));
    } else {
        set_wall_brush_mode(w, pinned);
    }
    needs_redraw = true;
}

static void handle_wall_secondary_action(int gx, int gy, int dir, int px, int py) {
    handle_wall_secondary_action_ex(gx, gy, dir, px, py, true);
}

static void close_wall_menu(void) {
    if (wall_menu_open) {
        wall_menu_open = false;
        wall_menu_hover = -1;
        wall_menu_sub_hover = -1;
        wmenu_item_press = false;
        wmenu_item_lp_fired = false;
        needs_redraw = true;
    }
}

static void commit_wall_menu_selection(int main_idx, int sub_idx, bool pin_brush) {
    uint8_t w = WALL_NONE;
    if (!wall_menu_item_to_type(main_idx, sub_idx, &w)) return;
    if (pin_brush) {
        set_wall_brush_pinned(w);
    }
    history_push();
    set_wall_edge(map.cur_floor, wall_menu_x, wall_menu_y, wall_menu_dir, w);
    close_wall_menu();
}

static void update_wall_menu_hover(int mx, int my) {
    if (!wall_menu_open) return;
    int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect mr = get_wall_menu_rect();
    int old_h = wall_menu_hover;
    int old_s = wall_menu_sub_hover;

    /* まず開いているサブメニュー内（＋親メニューとの境界余白ブリッジ）を判定 */
    if (wall_menu_hover == WMENU_BARRED || wall_menu_hover == WMENU_ONEWAY) {
        SDL_Rect sr = get_wall_submenu_rect(wall_menu_hover);
        if (mx >= sr.x && mx < sr.x + sr.w && my >= sr.y && my < sr.y + sr.h) {
            int si = (my - (sr.y + 4)) / item_h;
            if (si >= 0 && si < 2) {
                wall_menu_sub_hover = si;
                if (old_s != wall_menu_sub_hover) needs_redraw = true;
                return;
            }
        }
        /* サブメニュー周辺（上下・左右の少しのはみ出し）にいる間は閉じずに維持 */
        int bx0 = (mr.x < sr.x ? mr.x : sr.x);
        int bx1 = (mr.x + mr.w > sr.x + sr.w ? mr.x + mr.w : sr.x + sr.w);
        int by0 = sr.y - 6;
        int by1 = sr.y + sr.h + 6;
        if (mx >= bx0 && mx < bx1 && my >= by0 && my < by1 &&
            !(mx >= mr.x && mx < mr.x + mr.w && my >= mr.y && my < mr.y + mr.h)) {
            wall_menu_sub_hover = -1;
            if (old_s != wall_menu_sub_hover) needs_redraw = true;
            return;
        }
    }

    wall_menu_sub_hover = -1;
    if (mx >= mr.x && mx < mr.x + mr.w && my >= mr.y && my < mr.y + mr.h) {
        int mi = (my - (mr.y + 4)) / item_h;
        if (mi >= 0 && mi < WMENU_COUNT) {
            wall_menu_hover = mi;
        } else {
            wall_menu_hover = -1;
        }
    } else {
        wall_menu_hover = -1;
    }
    if (old_h != wall_menu_hover || old_s != wall_menu_sub_hover) needs_redraw = true;
}

static void clear_hover(void) {
    if (hover_kind != HOVER_NONE) {
        hover_kind = HOVER_NONE;
        hover_x = -1;
        hover_y = -1;
        needs_redraw = true;
    }
}

static void update_hover_from_mouse(int mx, int my) {
    if (input_mode != INPUT_NONE) {
        clear_hover();
        return;
    }
    int sz = map.size;
    bool over_hu = false;
    int cell_px = last_grid_cell_px;
    int ox = last_grid_ox, oy = last_grid_oy;
    int disp_sz = sz;

    if (headup_float_open && last_hu_grid_cell_px > 0) {
        SDL_Rect hbox, htitle, hclose, hbody;
        get_headup_float_rects(&hbox, &htitle, &hclose, &hbody);
        if (point_in_rect(mx, my, hbody)) {
            over_hu = true;
            cell_px = last_hu_grid_cell_px;
            ox = last_hu_grid_ox;
            oy = last_hu_grid_oy;
            disp_sz = HEADUP_VIEW_SIZE;
        }
    }
    if (cell_px <= 0) {
        clear_hover();
        return;
    }

    int grid_px = disp_sz * cell_px;
    int rx = mx - ox;
    int ry = my - oy;

    if (rx < 0 || ry < 0 || rx >= grid_px || ry >= grid_px) {
        clear_hover();
        return;
    }

    int sx = rx / cell_px;
    int sy = ry / cell_px;
    int gx = sx, gy = sz - 1 - sy;
    if (over_hu) {
        headup9_screen_to_map(sx, sy, map.cx, map.cy, map.dir, &gx, &gy);
        gx = wrap_coord(gx, sz);
        gy = wrap_coord(gy, sz);
    }
    int lx = rx % cell_px;
    int ly = ry % cell_px;

    int edge = cell_px * 22 / 100;
    if (edge < 4) edge = 4;

    int d_n = ly;
    int d_s = (cell_px - 1) - ly;
    int d_w = lx;
    int d_e = (cell_px - 1) - lx;

    int min_d = d_n;
    int dir = DIR_N;
    if (d_s < min_d) { min_d = d_s; dir = DIR_S; }
    if (d_w < min_d) { min_d = d_w; dir = DIR_W; }
    if (d_e < min_d) { min_d = d_e; dir = DIR_E; }

    if (over_hu) {
        dir = headup_screen_to_dir(dir, map.dir);
    }
    int new_kind = (min_d < edge) ? HOVER_WALL : HOVER_CELL;
    if (new_kind != hover_kind || gx != hover_x || gy != hover_y ||
        (new_kind == HOVER_WALL && dir != hover_dir)) {
        hover_kind = new_kind;
        hover_x = gx;
        hover_y = gy;
        hover_dir = dir;
        needs_redraw = true;
    }
}


int fullscreen_stage = 0; /* 0:通常, 1:全画面 */
#ifdef __EMSCRIPTEN__
bool header_adjust_mode = false; /* hキー: ヘッダー上部余白調整モード */
int header_top_pad = 0;          /* ヘッダー追加上部余白 (px: -60〜160) */

void save_web_prefs(void) {
    EM_ASM({
        try {
            localStorage.setItem('kgmap_prefs', JSON.stringify({
                ui_lang: $0,
                ui_theme: $1,
                header_top_pad: $2,
                last_file: UTF8ToString($3),
                fp_down_mode: $4,
                fp_3d_view: $5 ? 1 : 0
            }));
        } catch (e) {}
    }, ui_lang, ui_theme, header_top_pad, current_file, fp_down_mode, !fp_show_help ? 1 : 0);
}

void load_web_last_file(void) {
    char buf[512];
    buf[0] = '\0';
    EM_ASM({
        try {
            var p = JSON.parse(localStorage.getItem('kgmap_prefs') || '{}');
            if (typeof p.last_file === 'string' && p.last_file.length > 0) {
                stringToUTF8(p.last_file, $0, $1);
            }
        } catch (e) {}
    }, buf, (int)sizeof(buf));
    if (buf[0] != '\0') {
        FILE *fp = fopen(buf, "r");
        if (fp) {
            fclose(fp);
            snprintf(current_file, sizeof(current_file), "%s", buf);
        }
    }
}

static void apply_web_header_pad(void) {
    EM_ASM({
        var pos = ($0 > 0) ? $0 : 0;
        var neg = ($0 < 0) ? $0 : 0;
        document.documentElement.style.setProperty('--kgm-header-top-pad', pos + 'px');
        document.documentElement.style.setProperty('--kgm-header-neg-margin', neg + 'px');
        if (typeof kgmSyncCanvasSize === 'function') {
            setTimeout(kgmSyncCanvasSize, 20);
            setTimeout(kgmSyncCanvasSize, 120);
        }
    }, header_top_pad);
}

void load_web_prefs(void) {
    int loaded_lang = EM_ASM_INT({
        try {
            var p = JSON.parse(localStorage.getItem('kgmap_prefs') || '{}');
            return (typeof p.ui_lang === 'number') ? p.ui_lang : -1;
        } catch (e) { return -1; }
    });
    int loaded_theme = EM_ASM_INT({
        try {
            var p = JSON.parse(localStorage.getItem('kgmap_prefs') || '{}');
            return (typeof p.ui_theme === 'number') ? p.ui_theme : -1;
        } catch (e) { return -1; }
    });
    int loaded_pad = EM_ASM_INT({
        try {
            var p = JSON.parse(localStorage.getItem('kgmap_prefs') || '{}');
            return (typeof p.header_top_pad === 'number') ? p.header_top_pad : -1;
        } catch (e) { return -1; }
    });
    if (loaded_lang == LANG_JA || loaded_lang == LANG_EN) {
        ui_lang = loaded_lang;
    }
    if (loaded_theme >= 0 && loaded_theme < THEME_MAX) {
        ui_theme = loaded_theme;
    }
    if (loaded_pad >= -60 && loaded_pad <= 160) {
        header_top_pad = loaded_pad;
        apply_web_header_pad();
    }
    int loaded_down_mode = EM_ASM_INT({
        try {
            var p = JSON.parse(localStorage.getItem('kgmap_prefs') || '{}');
            if (typeof p.fp_down_mode === 'number') return p.fp_down_mode;
            if (typeof p.fp_down_turns === 'number') return p.fp_down_turns ? 2 : 0;
            return -1;
        } catch (e) { return -1; }
    });
    if (loaded_down_mode == 2 || loaded_down_mode == 1) {
        fp_down_mode = FP_DOWN_TURN_ONLY;
    } else if (loaded_down_mode == 0) {
        fp_down_mode = FP_DOWN_STRAFE_BACK;
    }
    int loaded_3d = EM_ASM_INT({
        try {
            var p = JSON.parse(localStorage.getItem('kgmap_prefs') || '{}');
            return (typeof p.fp_3d_view === 'number') ? p.fp_3d_view : -1;
        } catch (e) { return -1; }
    });
    if (loaded_3d == 0 || loaded_3d == 1) {
        fp_show_help = (loaded_3d == 0);
    }
}
#endif

FileListItem file_list[MAX_FILE_LIST];
int file_list_count = 0;
int file_list_sel = 0;
int reset_menu_sel = 0;
int size_menu_sel = 0;

#define MAX_DUNGEONS 20


DungeonHeader dungeon_headers[MAX_DUNGEONS];
int dungeon_count = 1;
int active_dungeon_idx = 0;

/* 2キー サブメニュー・操作用ステート */
int dmenu_stage = DMENU_MAIN;
int dmenu_sel = 0;
static int dmenu_src_idx = 0;
int dmenu_reorder_step = 0;
static int dmenu_reorder_list[MAX_DUNGEONS];
bool dmenu_reorder_used[MAX_DUNGEONS];
static char dmenu_target_file[512] = "";


const char *DIR_CHARS = "NESW";
const char *DIR_NAMES_JA[4] = { "北 (N)", "東 (E)", "南 (S)", "西 (W)" };
const char *DIR_NAMES_EN[4] = { "North (N)", "East (E)", "South (S)", "West (W)" };

const char *PENDING_NAMES_EN[] = {
    "None",
    "Door / Secret (d)",
    "One-Way (o)",
    "InvisWall / Grate (i)",
    "Conveyor (c)",
    "Barred Door (b)",
    "Locked Door (l)"
};

const char *PENDING_NAMES_JA[] = {
    "なし",
    "扉 / 隠し扉 (d)",
    "一方通行 (o)",
    "見えない壁 / 鉄格子 (i)",
    "コンベア (c)",
    "閂扉 (b)",
    "鍵付き扉 (l)"
};

const char *TILE_NAMES_EN[] = {
    "None",
    "Stairs Up (f)",
    "Stairs Down (f)",
    "Elevator (f)",
    "Warp (w)",
    "Dark Zone (z)",
    "Spinner (s)",
    "Pit (p)",
    "Anti-Magic (a)",
    "Switch (s)",
    "Event (e)",
    "Message (m)",
    "Chute (p)",
    "Enemy Room (e)",
    "Conveyor N (c)",
    "Conveyor E (c)",
    "Conveyor S (c)",
    "Conveyor W (c)",
    "Rock (r)"
};

const char *TILE_NAMES_JA[] = {
    "なし",
    "上り階段 (f)",
    "下り階段 (f)",
    "エレベーター (f)",
    "ワープ (w)",
    "ダークゾーン (z)",
    "回転床 (s)",
    "ピット (p)",
    "魔法禁止 (a)",
    "スイッチ (s)",
    "イベント (e)",
    "メッセージ (m)",
    "シュート (p)",
    "玄室 (e)",
    "コンベア・北 (c)",
    "コンベア・東 (c)",
    "コンベア・南 (c)",
    "コンベア・西 (c)",
    "石 (r)"
};

const ThemePalette *cur_theme(void) {
    return &THEMES[ui_theme % THEME_MAX];
}

/* ループマップ上の最短相対移動量を算出 */
int calc_shortest_delta(int from, int to, int sz) {
    int d = (to - from) % sz;
    if (d < 0) d += sz;
    if (d > sz / 2) d -= sz;
    return d;
}

int get_conveyor_dir(uint8_t tile) {
    if (tile == TILE_CONV_N) return DIR_N;
    if (tile == TILE_CONV_E) return DIR_E;
    if (tile == TILE_CONV_S) return DIR_S;
    if (tile == TILE_CONV_W) return DIR_W;
    return -1;
}

bool has_valid_warp_dest(int f, int x, int y) {
    if (f < 0 || f >= MAX_FLOORS || x < 0 || x >= map.size || y < 0 || y >= map.size) {
        return false;
    }
    if (map.grid[f][y][x].tile != TILE_WARP) return false;
    const WarpDest *wd = &map.warps[f][y][x];
    return wd->active && wd->dest_x < (uint8_t)map.size && wd->dest_y < (uint8_t)map.size;
}

static void clear_warp_dest(int f, int x, int y) {
    if (f < 0 || f >= MAX_FLOORS || x < 0 || x >= MAX_SIZE || y < 0 || y >= MAX_SIZE) return;
    map.warps[f][y][x].active = 0;
    map.warps[f][y][x].dest_x = 0;
    map.warps[f][y][x].dest_y = 0;
}

/* =========================================================================
 * 床タイル用ドット絵スプライト (15x15 ピクセルパターン, 0=透明, 1..5=パレット)
 * ========================================================================= */

static void utf8_pop_back(char *str) {
    size_t len = strlen(str);
    if (len == 0) return;
    size_t i = len - 1;
    while (i > 0 && ((unsigned char)str[i] & 0xC0) == 0x80) {
        i--;
    }
    str[i] = '\0';
}

/* 履歴管理 (Undo / Redo) + 未保存(Dirty)管理 */
void mark_clean(void) {
    map_dirty = false;
    saved_undo_pos = undo_pos;
}

void history_clear(void) {
    undo_count = 0;
    undo_pos = 0;
    saved_undo_pos = 0;
    map_dirty = false;
}

void history_push(void) {
    if (!undo_stack) {
        map_dirty = true;
        return;
    }
    if (saved_undo_pos > undo_pos) {
        saved_undo_pos = -1;
    }
    undo_count = undo_pos;
    if (undo_count >= MAX_HISTORY) {
        memmove(&undo_stack[0], &undo_stack[1], sizeof(MapData) * (MAX_HISTORY - 1));
        undo_count = MAX_HISTORY - 1;
        undo_pos = undo_count;
        if (saved_undo_pos >= 0) saved_undo_pos--;
    }
    undo_stack[undo_pos] = map;
    undo_pos++;
    undo_count = undo_pos;
    map_dirty = true;
}

static void perform_undo(void) {
    if (!undo_stack || undo_pos <= 0) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "これ以上戻せません" : "Nothing to undo");
        return;
    }
    if (undo_pos < MAX_HISTORY) {
        undo_stack[undo_pos] = map;
    }
    undo_pos--;
    map = undo_stack[undo_pos];
    map_dirty = (undo_pos != saved_undo_pos);
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "元に戻しました (Undo)" : "Undone");
}

static void perform_redo(void) {
    if (!undo_stack || undo_pos + 1 >= undo_count) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "やり直す操作がありません" : "Nothing to redo");
        return;
    }
    undo_pos++;
    map = undo_stack[undo_pos];
    map_dirty = (undo_pos != saved_undo_pos);
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "やり直しました (Redo)" : "Redone");
}

void extract_display_name(const char *filepath, char *out, size_t out_sz) {
    const char *slash = strrchr(filepath, '/');
    const char *bslash = strrchr(filepath, '\\');
    const char *base = slash > bslash ? slash + 1 : (bslash ? bslash + 1 : filepath);
    snprintf(out, out_sz, "%s", base);
    size_t len = strlen(out);
    if (len >= 4 &&
        tolower((unsigned char)out[len - 4]) == '.' &&
        tolower((unsigned char)out[len - 3]) == 'k' &&
        tolower((unsigned char)out[len - 2]) == 'g' &&
        tolower((unsigned char)out[len - 1]) == 'm') {
        out[len - 4] = '\0';
    }
}

void set_map_size(int new_size) {
    if (new_size != 16 && new_size != 20 && new_size != 24) return;
    if (map.size == new_size) return;
    history_push();
    map.size = new_size;
    if (map.cx >= new_size) map.cx = new_size - 1;
    if (map.cy >= new_size) map.cy = new_size - 1;
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "マップサイズ: %dx%d" : "Map size: %dx%d", new_size, new_size);
}

static void set_floor_tile_direct(uint8_t next_t) {
    if (next_t >= TILE_MAX) return;
    Cell *c = &map.grid[map.cur_floor][map.cy][map.cx];
    history_push();
    if (c->tile == TILE_WARP && next_t != TILE_WARP) {
        clear_warp_dest(map.cur_floor, map.cx, map.cy);
    }
    c->tile = next_t;
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "床記号: %s" : "Floor: %s",
             ui_lang == LANG_JA ? TILE_NAMES_JA[c->tile] : TILE_NAMES_EN[c->tile]);
}

static void toggle_floor_tile(uint8_t t) {
    if (t <= TILE_NONE || t >= TILE_MAX) return;
    Cell *c = &map.grid[map.cur_floor][map.cy][map.cx];
    uint8_t next_t = (c->tile == t) ? (uint8_t)TILE_NONE : t;
    set_floor_tile_direct(next_t);
}

/* 巡回切替 (seq配列の順に巡回し、末尾の次はTILE_NONEへ) */
static int normalize_wall_pal_idx(int wi) {
    if (wi == 7) return 6; /* WALL_BARRED_NEG -> WALL_BARRED_POS */
    if (wi == 9) return 8; /* WALL_ONEWAY_NEG -> WALL_ONEWAY_POS */
    return wi;
}

static int normalize_floor_pal_idx(int fi) {
    if (fi < 0 || fi >= FLOOR_PAL_COUNT) return fi;
    FloorPalItem it = FLOOR_PAL_ITEMS[fi];
    if (it.kind == FBRUSH_CLEAR_ALL) return fi - 1;
    if (it.kind == FBRUSH_TILE) {
        if (it.tile == TILE_STAIR_DN || it.tile == TILE_CHUTE || it.tile == TILE_CONV_E) return fi - 1;
        if (it.tile == TILE_CONV_S) return fi - 2;
        if (it.tile == TILE_CONV_W) return fi - 3;
    }
    return fi;
}

static void cycle_floor_tiles(const uint8_t *seq, int count) {
    Cell *c = &map.grid[map.cur_floor][map.cy][map.cx];
    uint8_t next_t = seq[0];
    for (int i = 0; i < count; i++) {
        if (c->tile == seq[i]) {
            next_t = (i + 1 < count) ? seq[i + 1] : (uint8_t)TILE_NONE;
            break;
        }
    }
    set_floor_tile_direct(next_t);
}

static void set_wall_edge(int f, int x, int y, int abs_dir, uint8_t new_val) {
    int sz = map.size;
    Cell *c = &map.grid[f][y][x];
    if (abs_dir == DIR_N) {
        c->n = new_val;
        map.grid[f][wrap_coord(y + 1, sz)][x].s = new_val;
    } else if (abs_dir == DIR_S) {
        c->s = new_val;
        map.grid[f][wrap_coord(y - 1, sz)][x].n = new_val;
    } else if (abs_dir == DIR_W) {
        c->w = new_val;
        map.grid[f][y][wrap_coord(x - 1, sz)].e = new_val;
    } else if (abs_dir == DIR_E) {
        c->e = new_val;
        map.grid[f][y][wrap_coord(x + 1, sz)].w = new_val;
    }
}

uint8_t get_cell_wall(const Cell *c, int abs_dir) {
    if (abs_dir == DIR_N) return c->n;
    if (abs_dir == DIR_E) return c->e;
    if (abs_dir == DIR_S) return c->s;
    return c->w;
}

/* Shift+矢印: 壁なしなら通常壁ON、何らかの壁(特殊壁含む)があればOFF */
static void toggle_solid_or_clear_wall(int f, int x, int y, int abs_dir) {
    history_push();
    Cell *c = &map.grid[f][y][x];
    uint8_t cur = get_cell_wall(c, abs_dir);
    uint8_t next_v = (cur == WALL_NONE) ? (uint8_t)WALL_SOLID : (uint8_t)WALL_NONE;
    set_wall_edge(f, x, y, abs_dir, next_v);
}

/* 特殊壁・コンベアの2タッチ配置 */
static void apply_pending_wall(int f, int x, int y, int abs_dir, int pend_type) {
    if (pend_type == PENDING_CONVEYOR) {
        static const uint8_t conv_tiles[4] = {
            TILE_CONV_N, TILE_CONV_E, TILE_CONV_S, TILE_CONV_W
        };
        uint8_t target_tile = conv_tiles[abs_dir & 3];
        Cell *c = &map.grid[f][y][x];
        uint8_t next_t = (c->tile == target_tile) ? (uint8_t)TILE_NONE : target_tile;
        set_floor_tile_direct(next_t);
        return;
    }

    Cell *cur_cell = &map.grid[f][y][x];
    uint8_t cur_wall = get_cell_wall(cur_cell, abs_dir);
    uint8_t target = WALL_NONE;
    const char *placed_ja = PENDING_NAMES_JA[pend_type];
    const char *placed_en = PENDING_NAMES_EN[pend_type];

    if (pend_type == PENDING_DOOR) {
        if (cur_wall == WALL_DOOR) {
            target = WALL_SECRET;
            placed_ja = "隠し扉";
            placed_en = "Secret Door";
        } else {
            target = WALL_DOOR;
            placed_ja = "扉";
            placed_en = "Door";
        }
    } else if (pend_type == PENDING_ONEWAY) {
        if (cur_wall == WALL_ONEWAY_POS) {
            target = WALL_ONEWAY_NEG;
            placed_ja = "一方通行 (反転)";
            placed_en = "One-Way (Flipped)";
        } else if (cur_wall == WALL_ONEWAY_NEG) {
            target = WALL_ONEWAY_POS;
            placed_ja = "一方通行 (反転)";
            placed_en = "One-Way (Flipped)";
        } else {
            target = (abs_dir == DIR_N || abs_dir == DIR_E) ? WALL_ONEWAY_POS : WALL_ONEWAY_NEG;
            placed_ja = "一方通行";
            placed_en = "One-Way";
        }
    } else if (pend_type == PENDING_LOCKED) {
        target = WALL_LOCKED;
        placed_ja = "鍵付き扉";
        placed_en = "Locked Door";
    } else if (pend_type == PENDING_GRATE) {
        if (cur_wall == WALL_INVISIBLE) {
            target = WALL_GRATE;
            placed_ja = "鉄格子";
            placed_en = "Grate";
        } else {
            target = WALL_INVISIBLE;
            placed_ja = "見えない壁";
            placed_en = "Invisible Wall";
        }
    } else if (pend_type == PENDING_BARRED) {
        if (cur_wall == WALL_BARRED_POS) {
            target = WALL_BARRED_NEG;
            placed_ja = "閂扉 (反転)";
            placed_en = "Barred Door (Flipped)";
        } else if (cur_wall == WALL_BARRED_NEG) {
            target = WALL_BARRED_POS;
            placed_ja = "閂扉 (反転)";
            placed_en = "Barred Door (Flipped)";
        } else {
            /* 1回目: 押した方向キーの向こう側に閂がある状態（こちら側から開けられる状態） */
            target = (abs_dir == DIR_N || abs_dir == DIR_E) ? WALL_BARRED_POS : WALL_BARRED_NEG;
            placed_ja = "閂扉 (向こう側に閂)";
            placed_en = "Barred Door (Bar on far side)";
        }
    }
    if (target == WALL_NONE) return;

    history_push();
    set_wall_edge(f, x, y, abs_dir, target);
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "配置しました: %s" : "Placed: %s",
             ui_lang == LANG_JA ? placed_ja : placed_en);
}

static void toggle_pending_wall(int pend_type) {
    if (pending_wall == pend_type) {
        pending_wall = PENDING_NONE;
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "配置待機を解除しました" : "Placement canceled");
    } else {
        pending_wall = pend_type;
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "[%s] 配置する方向の矢印キーを押してください (Esc:取消)"
                                    : "[%s] Press Arrow key to place (Esc:Cancel)",
                 ui_lang == LANG_JA ? PENDING_NAMES_JA[pend_type] : PENDING_NAMES_EN[pend_type]);
    }
}

void clear_floor_only(int f, int x, int y) {
    history_push();
    Cell *c = &map.grid[f][y][x];
    c->tile = TILE_NONE;
    c->visited = 0;
    c->memo[0] = '\0';
    clear_warp_dest(f, x, y);
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "床情報を消去しました（壁は保持）" : "Cleared floor (walls kept)");
}

void clear_cell_and_walls(int f, int x, int y) {
    history_push();
    int sz = map.size;
    Cell *c = &map.grid[f][y][x];
    memset(c, 0, sizeof(Cell));
    clear_warp_dest(f, x, y);

    map.grid[f][wrap_coord(y + 1, sz)][x].s = WALL_NONE;
    map.grid[f][wrap_coord(y - 1, sz)][x].n = WALL_NONE;
    map.grid[f][y][wrap_coord(x - 1, sz)].e = WALL_NONE;
    map.grid[f][y][wrap_coord(x + 1, sz)].w = WALL_NONE;

    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "セルと四方の壁を消去しました" : "Cleared cell & walls");
}

static bool can_pass_edge(int f, int x, int y, uint8_t wtype, int move_dir) {
    if (wtype == WALL_NONE || wtype == WALL_DOOR || wtype == WALL_SECRET || wtype == WALL_LOCKED) {
        return true;
    }
    if (wtype == WALL_ONEWAY_POS) {
        return (move_dir == DIR_N || move_dir == DIR_E);
    }
    if (wtype == WALL_ONEWAY_NEG) {
        return (move_dir == DIR_S || move_dir == DIR_W);
    }
    if (wtype == WALL_BARRED_POS || wtype == WALL_BARRED_NEG) {
        /* POS: 北(N)/東(E)の隣接マス側に閂がある, NEG: 南(S)/西(W)の隣接マス側に閂がある */
        bool bar_on_far = false;
        if ((move_dir == DIR_N || move_dir == DIR_E) && wtype == WALL_BARRED_POS) bar_on_far = true;
        if ((move_dir == DIR_S || move_dir == DIR_W) && wtype == WALL_BARRED_NEG) bar_on_far = true;

        /* こちら側に閂がある場合は自分で外せるため通行可能 */
        if (!bar_on_far) return true;

        /* 向こう側に閂がある場合でも、向こう側マスに踏破色が塗られていれば解除済みとみなす */
        int sz = map.size;
        static const int dx[4] = { 0, 1, 0, -1 };
        static const int dy[4] = { 1, 0, -1, 0 };
        int nx = wrap_coord(x + dx[move_dir], sz);
        int ny = wrap_coord(y + dy[move_dir], sz);
        if (map.grid[f][ny][nx].visited) return true;

        return false;
    }
    return false;
}

static void step_in_direction(int move_dir) {
    int sz = map.size;
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { 1, 0, -1, 0 };
    move_dir = (move_dir + 4) % 4;

    if (!fp_noclip) {
        Cell *c = &map.grid[map.cur_floor][map.cy][map.cx];
        uint8_t wtype = get_cell_wall(c, move_dir);
        if (wtype == WALL_LOCKED) {
            int nx = (map.cx + dx[move_dir] + sz) % sz;
            int ny = (map.cy + dy[move_dir] + sz) % sz;
            if (!map.grid[map.cur_floor][ny][nx].visited) {
                confirm_lock_x = nx;
                confirm_lock_y = ny;
                input_mode = INPUT_CONFIRM_LOCKED;
                return;
            }
        }
        if (!can_pass_edge(map.cur_floor, map.cx, map.cy, wtype, move_dir)) {
            if (wtype == WALL_BARRED_POS || wtype == WALL_BARRED_NEG) {
                snprintf(status_msg, sizeof(status_msg),
                         ui_lang == LANG_JA ? "向こう側に閂がかかっていて開きません [n:すり抜け]"
                                            : "Barred from the other side [n:NoClip]");
            } else {
                snprintf(status_msg, sizeof(status_msg),
                         ui_lang == LANG_JA ? "壁に阻まれて進めません [n:すり抜け]"
                                            : "Blocked by wall [n:NoClip]");
            }
            return;
        }
    }

    map.cx = (map.cx + dx[move_dir] + sz) % sz;
    map.cy = (map.cy + dy[move_dir] + sz) % sz;

    if (fp_autovisit && !map.grid[map.cur_floor][map.cy][map.cx].visited) {
        history_push();
        map.grid[map.cur_floor][map.cy][map.cx].visited = 1;
    }

    /* 主観モードでワープ先設定済みセルへ進入した場合は確認ダイアログを表示 */
    if (has_valid_warp_dest(map.cur_floor, map.cx, map.cy)) {
        const WarpDest *wd = &map.warps[map.cur_floor][map.cy][map.cx];
        confirm_warp_x = wd->dest_x;
        confirm_warp_y = wd->dest_y;
        input_mode = INPUT_CONFIRM_WARP;
    }
}

static void step_forward(int delta) {
    int move_dir = (delta >= 0) ? map.dir : (map.dir + 2) % 4;
    step_in_direction(move_dir);
}

static bool is_pomera_mouse_disabled(void);

static void update_fullscreen_cursor(SDL_Window *win, bool fullscreen) {
    (void)win;
    (void)fullscreen;
    SDL_ShowCursor(is_pomera_mouse_disabled() ? SDL_DISABLE : SDL_ENABLE);
}

static bool is_modifier_key(SDL_Keycode k) {
    return (k == SDLK_LSHIFT || k == SDLK_RSHIFT ||
            k == SDLK_LCTRL  || k == SDLK_RCTRL  ||
            k == SDLK_LALT   || k == SDLK_RALT   ||
            k == SDLK_LGUI   || k == SDLK_RGUI   ||
            k == SDLK_CAPSLOCK || k == SDLK_NUMLOCKCLEAR);
}

static bool is_pomera_mouse_disabled(void) {
#ifdef __EMSCRIPTEN__
    return false;
#else
    static int cached = -1;
    if (cached != -1) return cached == 1;

    const char *env_override = getenv("KGMAP_NO_MOUSE");
    if (env_override && env_override[0] != '\0') {
        if (strcmp(env_override, "1") == 0 || strcasecmp(env_override, "true") == 0) {
            cached = 1;
            return true;
        }
        if (strcmp(env_override, "0") == 0 || strcasecmp(env_override, "false") == 0) {
            cached = 0;
            return false;
        }
    }

    const char *dt_paths[] = {
        "/proc/device-tree/model",
        "/sys/firmware/devicetree/base/model",
        NULL
    };
    for (int i = 0; dt_paths[i]; i++) {
        FILE *fp = fopen(dt_paths[i], "rb");
        if (!fp) continue;
        char buf[128] = {0};
        size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
        fclose(fp);
        for (size_t j = 0; j < n; j++) {
            buf[j] = (char)tolower((unsigned char)buf[j]);
        }
        if (strstr(buf, "pomera") || strstr(buf, "dm250") || strstr(buf, "kingjim")) {
            cached = 1;
            return true;
        }
    }

#ifndef _WIN32
    char host[128] = {0};
    if (gethostname(host, sizeof(host) - 1) == 0) {
        for (size_t j = 0; host[j]; j++) {
            host[j] = (char)tolower((unsigned char)host[j]);
        }
        if (strstr(host, "pomera")) {
            cached = 1;
            return true;
        }
    }
#endif

    cached = 0;
    return false;
#endif
}

static SDL_Window *g_win = NULL;

EMSCRIPTEN_KEEPALIVE
void on_web_canvas_resized(int w, int h) {
    if (g_win && w > 0 && h > 0) {
        SDL_SetWindowSize(g_win, w, h);
        needs_redraw = true;
    }
}
SDL_Renderer *g_ren = NULL;
static bool g_running = true;

static Uint32 last_turn_key_tick = 0;

static void handle_slash_strafe_or_turn(int side_delta) {
    if (pending_wall != PENDING_NONE) {
        pending_wall = PENDING_NONE;
    }
    last_turn_key_tick = SDL_GetTicks();
    if (view_mode == MODE_FIRSTPERSON) {
        int strafe_dir = (map.dir + side_delta + 4) % 4;
        step_in_direction(strafe_dir);
    } else {
        map.dir = (map.dir + side_delta + 4) % 4;
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "向き変更: %s" : "Facing: %s",
                 ui_lang == LANG_JA ? DIR_NAMES_JA[map.dir] : DIR_NAMES_EN[map.dir]);
    }
}

static bool is_slash_turn_left_key(SDL_Keycode k, SDL_Scancode sc, Uint16 mod) {
    if ((mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) != 0) return false;
    if (k == SDLK_KP_DIVIDE) return true;
    if ((mod & KMOD_SHIFT) != 0) return false;
    return (k == SDLK_SLASH || sc == SDL_SCANCODE_SLASH);
}

static bool is_backslash_turn_right_key(SDL_Keycode k, SDL_Scancode sc, Uint16 mod) {
    if ((mod & (KMOD_CTRL | KMOD_ALT | KMOD_GUI)) != 0) return false;
    if ((mod & KMOD_SHIFT) != 0) return false;
    return (k == SDLK_BACKSLASH ||
            sc == SDL_SCANCODE_BACKSLASH ||
            sc == SDL_SCANCODE_INTERNATIONAL1 ||
            sc == SDL_SCANCODE_INTERNATIONAL3);
}

static void process_event(SDL_Event *ev_ptr);

static void dispatch_synthetic_key(SDL_Keycode sym, Uint16 mod) {
    SDL_Event syn;
    memset(&syn, 0, sizeof(syn));
    syn.type = SDL_KEYDOWN;
    syn.key.keysym.sym = sym;
    syn.key.keysym.mod = mod;
    process_event(&syn);
}

static void execute_other_menu_action(int main_idx, int sub_idx) {
    if (main_idx == OMENU_UNDO) {
        perform_undo();
    } else if (main_idx == OMENU_REDO) {
        perform_redo();
    } else if (main_idx == OMENU_MOUSE_HELP) {
        mouse_help_open = true;
    } else if (main_idx == OMENU_FLOOR_PAL) {
        bool next_open = !(floor_palette_open && wall_palette_open);
        floor_palette_open = next_open;
        wall_palette_open = next_open;
        floor_pal_hover = -1;
        wall_pal_hover = -1;
        if (next_open) {
            ensure_float_visible_on_open(FWIN_FLOOR_PAL);
            ensure_float_visible_on_open(FWIN_WALL_PAL);
            bring_float_to_front(FWIN_FLOOR_PAL);
            bring_float_to_front(FWIN_WALL_PAL);
        }
    } else if (main_idx == OMENU_MOVE_PAD) {
        move_pad_open = !move_pad_open;
        save_layout_config();
        move_pad_hover = -1;
        if (move_pad_open) {
            ensure_float_visible_on_open(FWIN_MOVE_PAD);
            bring_float_to_front(FWIN_MOVE_PAD);
        }
    } else if (main_idx == OMENU_VIEW) {
        if (sub_idx == 0) {
            view_mode = (view_mode == MODE_OVERVIEW) ? MODE_FIRSTPERSON : MODE_OVERVIEW;
            if (view_mode == MODE_OVERVIEW) map2d_headup = false;
            fp_show_help = (view_mode == MODE_OVERVIEW);
            snprintf(status_msg, sizeof(status_msg),
                     view_mode == MODE_FIRSTPERSON
                         ? (ui_lang == LANG_JA ? "主観モードへ切替" : "Switched to 1st-Person mode")
                         : (ui_lang == LANG_JA ? "俯瞰モードへ切替" : "Switched to Overview mode"));
        } else if (sub_idx == 1) {
            fp_show_help = !fp_show_help;
#ifdef __EMSCRIPTEN__
            save_web_prefs();
#else
            save_dir_config();
#endif
        } else if (sub_idx == 2) {
#ifdef __EMSCRIPTEN__
            EM_ASM({
                var btn = document.getElementById('btn-fullscreen');
                if (btn) btn.click();
            });
#else
            fullscreen_stage = (fullscreen_stage == 0) ? 1 : 0;
            SDL_SetWindowFullscreen(g_win, fullscreen_stage ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
            update_fullscreen_cursor(g_win, fullscreen_stage > 0);
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA
                         ? (fullscreen_stage == 0 ? "通常表示へ切替" : "全画面表示へ切替")
                         : (fullscreen_stage == 0 ? "Normal window mode" : "Fullscreen mode"));
#endif
        } else if (sub_idx == 3) {
            ui_theme = (ui_theme + 1) % THEME_MAX;
#ifdef __EMSCRIPTEN__
            save_web_prefs();
#else
            save_dir_config();
#endif
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA ? "テーマ変更: %s" : "Theme: %s",
                     ui_lang == LANG_JA ? THEMES[ui_theme].name_ja : THEMES[ui_theme].name_en);
        } else if (sub_idx == 4) {
            ui_lang = (ui_lang == LANG_JA) ? LANG_EN : LANG_JA;
#ifdef __EMSCRIPTEN__
            save_web_prefs();
#else
            save_dir_config();
#endif
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA ? "表示言語: 日本語" : "Language: English");
        }
    } else if (main_idx == OMENU_FLOOR) {
        if (sub_idx == 0) {
            if (map.cur_floor > 0) {
                map.cur_floor--;
                snprintf(status_msg, sizeof(status_msg),
                         ui_lang == LANG_JA ? "上の階層へ移動 (B%dF)" : "Moved up (B%dF)", map.cur_floor + 1);
            }
        } else if (sub_idx == 1) {
            if (map.cur_floor + 1 < MAX_FLOORS) {
                map.cur_floor++;
                snprintf(status_msg, sizeof(status_msg),
                         ui_lang == LANG_JA ? "下の階層へ移動 (B%dF)" : "Moved down (B%dF)", map.cur_floor + 1);
            }
        } else if (sub_idx == 2) {
            tp_mode = true;
            tp_orig_f = map.cur_floor;
            tp_orig_x = map.cx;
            tp_orig_y = map.cy;
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA ? "テレポート計測中: 目的セルをクリックしてください"
                                        : "Teleport calc: Click destination cell");
        }
    } else if (main_idx == OMENU_EDIT) {
        if (sub_idx == 0 || sub_idx == 1) {
            clip_mode = CLIP_SELECT;
            clip_is_cut = (sub_idx == 1);
            clip_orig_f = map.cur_floor;
            clip_x1 = map.cx;
            clip_y1 = map.cy;
            clip_select_waiting_first = true;
            clip_dragging = false;
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA ? "%s範囲選択: 始点セルをクリック／ドラッグしてください"
                                        : "%s select: Click or drag start cell",
                     clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"));
        } else if (sub_idx == 2) {
            if (clip_w > 0 && clip_h > 0) {
                clip_rot = 0;
                clip_mode = CLIP_PASTE;
                clip_dragging = false;
                int rw = 0, rh = 0;
                get_clip_rotated_dims(&rw, &rh);
                snprintf(status_msg, sizeof(status_msg),
                         ui_lang == LANG_JA ? "%s (%dx%d): 位置をクリックして「貼付実行」"
                                            : "%s (%dx%d): Click position and paste",
                         clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"),
                         rw, rh);
            } else {
                snprintf(status_msg, sizeof(status_msg),
                         ui_lang == LANG_JA ? "貼り付けデータがありません" : "Clipboard is empty");
            }
        }
    } else if (main_idx == OMENU_DETACH_2D) {
        map2d_float_open = !map2d_float_open;
        save_layout_config();
        other_menu_open = false;
        if (map2d_float_open) {
            ensure_float_visible_on_open(FWIN_2D);
            bring_float_to_front(FWIN_2D);
        }
        snprintf(status_msg, sizeof(status_msg), "%s", map2d_float_open
            ? (ui_lang == LANG_JA ? "2Dを別窓表示にしました" : "2D window floated")
            : (ui_lang == LANG_JA ? "2Dを元の位置に戻しました" : "2D window docked"));
    } else if (main_idx == OMENU_DETACH_3D) {
        view3d_float_open = !view3d_float_open;
        save_layout_config();
        other_menu_open = false;
        if (view3d_float_open) {
            ensure_float_visible_on_open(FWIN_3D);
            bring_float_to_front(FWIN_3D);
        }
        snprintf(status_msg, sizeof(status_msg), "%s", view3d_float_open
            ? (ui_lang == LANG_JA ? "3Dを別窓表示にしました" : "3D window floated")
            : (ui_lang == LANG_JA ? "3Dを元の位置に戻しました" : "3D window docked"));
    } else if (main_idx == OMENU_DETACH_INFO) {
        info_float_open = !info_float_open;
        save_layout_config();
        other_menu_open = false;
        if (info_float_open) {
            ensure_float_visible_on_open(FWIN_INFO);
            bring_float_to_front(FWIN_INFO);
        }
        snprintf(status_msg, sizeof(status_msg), "%s", info_float_open
            ? (ui_lang == LANG_JA ? "情報パネルを別窓表示にしました" : "Info panel floated")
            : (ui_lang == LANG_JA ? "情報パネルを元の位置に戻しました" : "Info panel docked"));
        needs_redraw = true;
    } else if (main_idx == OMENU_HEADUP) {
        map2d_headup = !map2d_headup;
        headup_float_open = map2d_headup;
        other_menu_open = false;
        other_menu_hover = -1;
        other_menu_sub_hover = -1;
        if (headup_float_open) {
            ensure_float_visible_on_open(FWIN_HEADUP);
            bring_float_to_front(FWIN_HEADUP);
        }
        snprintf(status_msg, sizeof(status_msg), "%s",
            headup_float_open
            ? (ui_lang == LANG_JA ? "ﾍｯﾄﾞｱｯﾌﾟｳｨﾝﾄﾞｳ: ON" : "Head-up window: ON")
            : (ui_lang == LANG_JA ? "ﾍｯﾄﾞｱｯﾌﾟｳｨﾝﾄﾞｳ: OFF" : "Head-up window: OFF"));
        needs_redraw = true;
    } else if (main_idx == OMENU_FILE) {
        if (sub_idx == 0) {
            save_map(current_file);
        } else if (sub_idx == 1) {
            extract_display_name(current_file, input_buf, sizeof(input_buf));
            composition_buf[0] = '\0';
            input_mode = INPUT_SAVE_AS;
#ifdef __EMSCRIPTEN__
            web_open_text_input(ui_lang == LANG_JA ? "別名保存:" : "Save As:", input_buf);
#else
            SDL_StartTextInput();
#endif
        } else if (sub_idx == 2) {
            scan_saved_files();
            extract_display_name(current_file, input_buf, sizeof(input_buf));
            composition_buf[0] = '\0';
            last_load_click_tick = 0;
            last_load_click_idx = -1;
            input_mode = INPUT_LOAD_AS;
#ifndef __EMSCRIPTEN__
            SDL_StartTextInput();
#endif
        } else if (sub_idx == 3) {
            export_floor_png();
        } else if (sub_idx == 4) {
            sync_active_dungeon_header();
            dmenu_stage = DMENU_MAIN;
            dmenu_sel = 0;
            input_mode = INPUT_DUNGEON_MENU;
        } else if (sub_idx == 5) {
            size_menu_stage = 0;
            size_menu_sel = (map.size == 16) ? 0 : ((map.size == 24) ? 2 : 1);
            input_mode = INPUT_SELECT_SIZE;
        } else if (sub_idx == 6) {
            reset_menu_sel = 0;
            input_mode = INPUT_CONFIRM_RESET;
        } else if (sub_idx == 7) {
#ifdef __EMSCRIPTEN__
            header_adjust_mode = true;
            snprintf(status_msg, sizeof(status_msg),
                     ui_lang == LANG_JA ? "ヘッダー上余白調整: %dpx" : "Header top pad: %dpx",
                     header_top_pad);
#else
            get_save_dir(input_buf, sizeof(input_buf));
            composition_buf[0] = '\0';
            input_mode = INPUT_CHANGE_DIR;
            SDL_StartTextInput();
#endif
        }
    }
    needs_redraw = true;
}

static bool handle_other_menu_click(int mx, int my) {
    update_other_menu_hover(mx, my);
    if (other_menu_hover >= 0 && other_menu_hover < OMENU_COUNT) {
        int sub_cnt = get_other_sub_count(other_menu_hover);
        if (sub_cnt == 0) {
            int mi = other_menu_hover;
            close_other_menu();
            execute_other_menu_action(mi, -1);
            return true;
        }
        if (other_menu_sub_hover >= 0 && other_menu_sub_hover < sub_cnt) {
            int mi = other_menu_hover;
            int si = other_menu_sub_hover;
            close_other_menu();
            execute_other_menu_action(mi, si);
            return true;
        }
        /* サブメニューを持つ親項目をクリックした場合は開いた状態を維持 */
        return true;
    }
    close_other_menu();
    return true;
}

static bool handle_ui_button_click(int mx, int my) {
    for (int i = ui_btn_count - 1; i >= 0; i--) {
        SDL_Rect r = ui_btns[i].rect;
        if (mx >= r.x && mx < r.x + r.w && my >= r.y && my < r.y + r.h) {
            int act = ui_btns[i].action;
            int arg = ui_btns[i].arg;
            switch (act) {
                case UIBTN_MODAL_YES:
                    dispatch_synthetic_key(SDLK_y, 0);
                    break;
                case UIBTN_MODAL_NO:
                    dispatch_synthetic_key(SDLK_n, 0);
                    break;
                case UIBTN_MOUSE_HELP_CLOSE:
                    mouse_help_open = false;
                    break;
#ifdef __EMSCRIPTEN__
                case UIBTN_HDR_MINUS:
                    dispatch_synthetic_key(SDLK_UP, 0);
                    break;
                case UIBTN_HDR_PLUS:
                    dispatch_synthetic_key(SDLK_DOWN, 0);
                    break;
                case UIBTN_HDR_RESET:
                    dispatch_synthetic_key(SDLK_0, 0);
                    break;
                case UIBTN_HDR_DONE:
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
#endif
                case UIBTN_CLIP_SEL_CONFIRM:
                    clip_select_waiting_first = false;
                    clip_dragging = false;
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_CLIP_SEL_RESET:
                    clip_select_waiting_first = true;
                    clip_dragging = false;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "始点セルをクリック／ドラッグしてください"
                                                : "Click or drag the start cell");
                    break;
                case UIBTN_CLIP_CANCEL:
                    clip_select_waiting_first = false;
                    clip_dragging = false;
                    dispatch_synthetic_key(SDLK_ESCAPE, 0);
                    break;
                case UIBTN_CLIP_ROT_CCW:
                    dispatch_synthetic_key(SDLK_l, 0);
                    break;
                case UIBTN_CLIP_ROT_CW:
                    dispatch_synthetic_key(SDLK_r, 0);
                    break;
                case UIBTN_CLIP_PASTE_EXEC:
                    clip_dragging = false;
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_TP_FLOOR_UP:
                    dispatch_synthetic_key(SDLK_PAGEUP, 0);
                    break;
                case UIBTN_TP_FLOOR_DN:
                    dispatch_synthetic_key(SDLK_PAGEDOWN, 0);
                    break;
                case UIBTN_TP_CONFIRM:
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_TP_CANCEL:
                    dispatch_synthetic_key(SDLK_ESCAPE, 0);
                    break;
                case UIBTN_WARP_CANCEL:
                    dispatch_synthetic_key(SDLK_ESCAPE, 0);
                    break;
                case UIBTN_RESET_ITEM:
                    reset_menu_sel = arg;
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_SIZE_ITEM:
                    size_menu_sel = arg;
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_SIZE_CANCEL:
                    size_menu_stage = 0;
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "サイズ変更をキャンセルしました" : "Size change canceled");
                    needs_redraw = true;
                    break;
                case UIBTN_DMENU_ITEM:
                    dmenu_sel = arg;
                    if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
                        if (arg >= 0 && arg < file_list_count) {
                            snprintf(input_buf, sizeof(input_buf), "%s", file_list[arg].base_name);
                        }
                    } else {
                        dispatch_synthetic_key(SDLK_RETURN, 0);
                    }
                    break;
                case UIBTN_DMENU_EXEC_DST:
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_DMENU_BACK:
                    dispatch_synthetic_key(SDLK_ESCAPE, 0);
                    break;
                case UIBTN_LOAD_ITEM:
                    if (arg >= 0 && arg < file_list_count) {
                        Uint32 now = SDL_GetTicks();
                        bool is_dbl = (arg == last_load_click_idx && (now - last_load_click_tick) <= 400);
                        file_list_sel = arg;
                        snprintf(input_buf, sizeof(input_buf), "%s", file_list[arg].base_name);
                        if (is_dbl) {
                            last_load_click_tick = 0;
                            last_load_click_idx = -1;
                            dispatch_synthetic_key(SDLK_RETURN, 0);
                        } else {
                            last_load_click_tick = now;
                            last_load_click_idx = arg;
                        }
                    }
                    break;
                case UIBTN_LOAD_OPEN:
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_LOAD_RENAME:
                    dispatch_synthetic_key(SDLK_F2, 0);
                    break;
                case UIBTN_LOAD_DELETE:
                    dispatch_synthetic_key(SDLK_DELETE, 0);
                    break;
#ifdef __EMSCRIPTEN__
                case UIBTN_LOAD_IME:
                    dispatch_synthetic_key(SDLK_TAB, 0);
                    break;
#endif
                case UIBTN_LOAD_CANCEL:
                    dispatch_synthetic_key(SDLK_ESCAPE, 0);
                    break;
                case UIBTN_TEXT_OK:
                    dispatch_synthetic_key(SDLK_RETURN, 0);
                    break;
                case UIBTN_TEXT_CANCEL:
                    dispatch_synthetic_key(SDLK_ESCAPE, 0);
                    break;
                default:
                    break;
            }
            needs_redraw = true;
            return true;
        }
    }
    return false;
}

static void execute_fp_zone_action(int fpz) {
    if (fpz == FPZ_MOVE_FWD) {
        step_forward(1);
    } else if (fpz == FPZ_MOVE_BACK) {
        if (fp_down_mode == FP_DOWN_STRAFE_BACK) {
            step_forward(-1);
        } else {
            map.dir = (map.dir + 2) % 4;
        }
    } else if (fpz == FPZ_TURN_L) {
        map.dir = (map.dir + 3) % 4;
    } else if (fpz == FPZ_TURN_R) {
        map.dir = (map.dir + 1) % 4;
    } else if (fpz == FPZ_PLACE_FLOOR) {
        set_all_pal_ghost(true);
        apply_floor_action_at(map.cur_floor, map.cx, map.cy, floor_brush_kind, floor_brush_tile);
        if (!floor_brush_pinned &&
            floor_brush_kind != FBRUSH_VISITED &&
            floor_brush_kind != FBRUSH_MOVE) {
            reset_floor_brush_to_default();
        }
    } else if (fpz == FPZ_PLACE_WALL_F || fpz == FPZ_PLACE_WALL_L || fpz == FPZ_PLACE_WALL_R) {
        set_all_pal_ghost(true);
        int target_dir = map.dir;
        if (fpz == FPZ_PLACE_WALL_L) target_dir = (map.dir + 3) % 4;
        else if (fpz == FPZ_PLACE_WALL_R) target_dir = (map.dir + 1) % 4;
        if (wall_brush_type != WALL_NONE) {
            history_push();
            uint8_t cur_w = get_cell_wall(&map.grid[map.cur_floor][map.cy][map.cx], target_dir);
            uint8_t next_w = wall_brush_type;
            bool cycled_brush = false;
            if (cur_w == wall_brush_type) {
                if (wall_brush_type == WALL_DOOR)             { next_w = WALL_SECRET;     cycled_brush = true; }
                else if (wall_brush_type == WALL_SECRET)      { next_w = WALL_DOOR;       cycled_brush = true; }
                else if (wall_brush_type == WALL_ONEWAY_POS)  { next_w = WALL_ONEWAY_NEG; cycled_brush = true; }
                else if (wall_brush_type == WALL_ONEWAY_NEG)  { next_w = WALL_ONEWAY_POS; cycled_brush = true; }
                else if (wall_brush_type == WALL_BARRED_POS)  { next_w = WALL_BARRED_NEG; cycled_brush = true; }
                else if (wall_brush_type == WALL_BARRED_NEG)  { next_w = WALL_BARRED_POS; cycled_brush = true; }
                else if (wall_brush_type == WALL_INVISIBLE)   { next_w = WALL_GRATE;      cycled_brush = true; }
                else if (wall_brush_type == WALL_GRATE)       { next_w = WALL_INVISIBLE;  cycled_brush = true; }
            }
            set_wall_edge(map.cur_floor, map.cx, map.cy, target_dir, next_w);
            if (!wall_brush_pinned) {
                reset_wall_brush_to_default();
            } else if (cycled_brush) {
                wall_brush_type = next_w;
            }
        } else {
            toggle_solid_or_clear_wall(map.cur_floor, map.cx, map.cy, target_dir);
        }
    }
}

static void process_event(SDL_Event *ev_ptr) {
    SDL_Event ev = *ev_ptr;
    bool running = g_running;
    if (is_pomera_mouse_disabled()) {
        static bool pomera_cursor_hidden = false;
        if (!pomera_cursor_hidden) {
            SDL_ShowCursor(SDL_DISABLE);
            pomera_cursor_hidden = true;
        }
        if (ev.type == SDL_MOUSEMOTION ||
            ev.type == SDL_MOUSEBUTTONDOWN ||
            ev.type == SDL_MOUSEBUTTONUP ||
            ev.type == SDL_MOUSEWHEEL) {
            return;
        }
        /* Pomera DM250: Shift+矢印の高速入力時に誤発生する ESC を無視 */
        if (ev.type == SDL_KEYDOWN && (floor_pal_ghost || wall_pal_ghost || move_pad_ghost || info_float_ghost)) {
            set_all_pal_ghost(false);
            needs_redraw = true;
        }
        if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE &&
            ((ev.key.keysym.mod & KMOD_SHIFT) || (SDL_GetModState() & KMOD_SHIFT))) {
            return;
        }
    }
#ifdef __EMSCRIPTEN__
    if (web_ime_active && (ev.type == SDL_KEYDOWN || ev.type == SDL_TEXTINPUT || ev.type == SDL_TEXTEDITING)) {
        return;
    }
#endif
        if (ev.type == SDL_QUIT) {
            running = false;
        }
        if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT && other_menu_open) {
            handle_other_menu_click(ev.button.x, ev.button.y);
            return;
        }
        if (ev.type == SDL_MOUSEBUTTONDOWN && info_menu_open) {
            SDL_Rect mr = get_info_menu_rect();
            if (ev.button.button == SDL_BUTTON_LEFT && point_in_rect(ev.button.x, ev.button.y, mr)) {
                int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
                int idx = (ev.button.y - (mr.y + 4)) / item_h;
                if (idx >= 0 && idx < INFO_MENU_COUNT) {
                    info_panel_hidden_mask ^= (1u << idx);
                    save_layout_config();
                    needs_redraw = true;
                }
                g_running = running;
                return;
            }
            info_menu_open = false;
            info_menu_hover = -1;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (ev.type == SDL_MOUSEBUTTONDOWN && (view3d_float_open || map2d_float_open || headup_float_open || info_float_open)) {
            bool over_pal = false;
            if (floor_palette_open) {
                if (floor_pal_ghost) {
                    if (is_point_over_floor_pal_icons(ev.button.x, ev.button.y)) over_pal = true;
                } else {
                    SDL_Rect fbox;
                    get_floor_pal_rect(&fbox, NULL, NULL, NULL, NULL, NULL, NULL);
                    if (point_in_rect(ev.button.x, ev.button.y, fbox)) over_pal = true;
                }
            }
            if (!over_pal && wall_palette_open) {
                if (wall_pal_ghost) {
                    if (is_point_over_wall_pal_icons(ev.button.x, ev.button.y)) over_pal = true;
                } else {
                    SDL_Rect wbox;
                    get_wall_pal_rect(&wbox, NULL, NULL, NULL, NULL, NULL, NULL);
                    if (point_in_rect(ev.button.x, ev.button.y, wbox)) over_pal = true;
                }
            }
            if (!over_pal && move_pad_open) {
                if (!move_pad_ghost) {
                    SDL_Rect mbox;
                    get_move_pad_rect(&mbox, NULL, NULL, NULL);
                    if (point_in_rect(ev.button.x, ev.button.y, mbox)) over_pal = true;
                }
            }
            if (!over_pal) {
                for (int zi = FWIN_COUNT - 1; zi >= 0; zi--) {
                    int zid = float_z_order[zi];
                    if (zid == FWIN_3D && view3d_float_open) {
                        SDL_Rect box, title, close_r, body;
                        get_view3d_float_rects(&box, &title, &close_r, &body);
                        if (point_in_rect(ev.button.x, ev.button.y, box)) {
                            if (ev.button.button == SDL_BUTTON_LEFT) {
                                if (point_in_rect(ev.button.x, ev.button.y, close_r)) {
                                    view3d_float_open = false;
                                    save_layout_config();
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, view3d_float_resize_rect)) {
                                    bring_float_to_front(FWIN_3D);
                                    view3d_float_resizing = true;
                                    view3d_float_drag_ox = ev.button.x - view3d_float_w;
                                    view3d_float_drag_oy = ev.button.y - view3d_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, view3d_float_resize_l_rect)) {
                                    bring_float_to_front(FWIN_3D);
                                    view3d_float_resizing_left = true;
                                    view3d_float_drag_ox = box.x + box.w;
                                    view3d_float_drag_oy = ev.button.y - view3d_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, title)) {
                                    bring_float_to_front(FWIN_3D);
                                    view3d_float_dragging = true;
                                    view3d_float_drag_ox = ev.button.x - view3d_float_x;
                                    view3d_float_drag_oy = ev.button.y - view3d_float_y;
                                    g_running = running;
                                    return;
                                }
                            }
                            if (point_in_rect(ev.button.x, ev.button.y, body)) bring_float_to_front(FWIN_3D);
                            if (point_in_rect(ev.button.x, ev.button.y, body) && other_menu_open) {
                                other_menu_open = false;
                                other_menu_hover = -1;
                                other_menu_sub_hover = -1;
                                needs_redraw = true;
                            }
                            /* body 内のクリックは本来の3D操作へ通すが、背後の窓は判定しない */
                            break;
                        }
                    } else if (zid == FWIN_INFO && info_float_open) {
                        SDL_Rect box, title, close_r, body;
                        get_info_float_rects(&box, &title, &close_r, &body);
                        if (point_in_rect(ev.button.x, ev.button.y, box)) {
                            bring_float_to_front(FWIN_INFO);
                            if (ev.button.button == SDL_BUTTON_LEFT) {
                                if (point_in_rect(ev.button.x, ev.button.y, close_r)) {
                                    info_float_open = false;
                                    save_layout_config();
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, info_float_resize_rect)) {
                                    info_float_resizing = true;
                                    info_float_drag_ox = ev.button.x - info_float_w;
                                    info_float_drag_oy = ev.button.y - info_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, info_float_resize_l_rect)) {
                                    info_float_resizing_left = true;
                                    info_float_drag_ox = box.x + box.w;
                                    info_float_drag_oy = ev.button.y - info_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, title)) {
                                    info_float_dragging = true;
                                    info_float_drag_ox = ev.button.x - info_float_x;
                                    info_float_drag_oy = ev.button.y - info_float_y;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, body)) {
                                    info_menu_open = !info_menu_open;
                                    info_menu_x = ev.button.x;
                                    info_menu_y = ev.button.y;
                                    info_menu_hover = -1;
                                    needs_redraw = true;
                                    g_running = running;
                                    return;
                                }
                            }
                            g_running = running;
                            return;
                        }
                    } else if (zid == FWIN_HEADUP && headup_float_open) {
                        SDL_Rect box, title, close_r, body;
                        get_headup_float_rects(&box, &title, &close_r, &body);
                        if (point_in_rect(ev.button.x, ev.button.y, box)) {
                            bring_float_to_front(FWIN_HEADUP);
                            if (ev.button.button == SDL_BUTTON_MIDDLE) {
                                if (point_in_rect(ev.button.x, ev.button.y, body) &&
                                    hover_kind == HOVER_CELL &&
                                    hover_x == map.cx && hover_y == map.cy) {
                                    map.dir = (map.dir + 2) % 4;
                                    snprintf(status_msg, sizeof(status_msg),
                                             ui_lang == LANG_JA ? "向き変更: %s (180度回転)" : "Facing: %s (Turn 180)",
                                             ui_lang == LANG_JA ? DIR_NAMES_JA[map.dir] : DIR_NAMES_EN[map.dir]);
                                    needs_redraw = true;
                                    g_running = running;
                                    return;
                                }
                            } else if (ev.button.button == SDL_BUTTON_LEFT) {
                                if (point_in_rect(ev.button.x, ev.button.y, close_r)) {
                                    headup_float_open = false;
                                    save_layout_config();
                                    map2d_headup = false;
                                    needs_redraw = true;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, headup_float_resize_rect)) {
                                    headup_float_resizing = true;
                                    headup_float_drag_ox = ev.button.x - headup_float_w;
                                    headup_float_drag_oy = ev.button.y - headup_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, headup_float_resize_l_rect)) {
                                    headup_float_resizing_left = true;
                                    headup_float_drag_ox = box.x + box.w;
                                    headup_float_drag_oy = ev.button.y - headup_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, title)) {
                                    headup_float_dragging = true;
                                    headup_float_drag_ox = ev.button.x - headup_float_x;
                                    headup_float_drag_oy = ev.button.y - headup_float_y;
                                    g_running = running;
                                    return;
                                }
                            }
                            /* ボディ内のクリックは後続のホバー・オブジェクト設置処理へ流すが、背後の窓は判定しない */
                            break;
                        }
                    } else if (zid == FWIN_2D && map2d_float_open) {
                        SDL_Rect box, title, close_r, body;
                        get_map2d_float_rects(&box, &title, &close_r, &body);
                        if (point_in_rect(ev.button.x, ev.button.y, box)) {
                            if (ev.button.button == SDL_BUTTON_LEFT) {
                                if (point_in_rect(ev.button.x, ev.button.y, close_r)) {
                                    map2d_float_open = false;
                                    save_layout_config();
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, map2d_float_resize_rect)) {
                                    bring_float_to_front(FWIN_2D);
                                    map2d_float_resizing = true;
                                    map2d_float_drag_ox = ev.button.x - map2d_float_w;
                                    map2d_float_drag_oy = ev.button.y - map2d_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, map2d_float_resize_l_rect)) {
                                    bring_float_to_front(FWIN_2D);
                                    map2d_float_resizing_left = true;
                                    map2d_float_drag_ox = box.x + box.w;
                                    map2d_float_drag_oy = ev.button.y - map2d_float_h;
                                    g_running = running;
                                    return;
                                } else if (point_in_rect(ev.button.x, ev.button.y, title)) {
                                    bring_float_to_front(FWIN_2D);
                                    map2d_float_dragging = true;
                                    map2d_float_drag_ox = ev.button.x - map2d_float_x;
                                    map2d_float_drag_oy = ev.button.y - map2d_float_y;
                                    g_running = running;
                                    return;
                                }
                            }
                            if (point_in_rect(ev.button.x, ev.button.y, body)) bring_float_to_front(FWIN_2D);
                            if (point_in_rect(ev.button.x, ev.button.y, body) && other_menu_open) {
                                other_menu_open = false;
                                other_menu_hover = -1;
                                other_menu_sub_hover = -1;
                                needs_redraw = true;
                            }
                            /* body 内のクリックは本来の2Dグリッド操作へ通すが、背後の窓は判定しない */
                            break;
                        }
                    }
                }
            }
        }
        if (ev.type == SDL_MOUSEBUTTONUP && (view3d_float_dragging || view3d_float_resizing || view3d_float_resizing_left || map2d_float_dragging || map2d_float_resizing || map2d_float_resizing_left || headup_float_dragging || headup_float_resizing || headup_float_resizing_left || info_float_dragging || info_float_resizing || info_float_resizing_left)) {
            bool consumed = false;
            if (view3d_float_dragging || view3d_float_resizing || view3d_float_resizing_left ||
                map2d_float_dragging || map2d_float_resizing || map2d_float_resizing_left || headup_float_dragging || headup_float_resizing || headup_float_resizing_left || info_float_dragging || info_float_resizing || info_float_resizing_left) {
                view3d_float_dragging = false;
                save_layout_config();
                view3d_float_resizing = false;
                save_layout_config();
                view3d_float_resizing_left = false;
                save_layout_config();
                map2d_float_dragging = false;
                save_layout_config();
                map2d_float_resizing = false;
                save_layout_config();
                map2d_float_resizing_left = false;
                save_layout_config();
                headup_float_dragging = false;
                headup_float_resizing = false;
                headup_float_resizing_left = false;
                info_float_dragging = false;
                info_float_resizing = false;
                info_float_resizing_left = false;
                save_layout_config();
                fp_press_active = false;
                fp_press_zone = FPZ_NONE;
                save_layout_config();
                save_layout_config();
                needs_redraw = true;
                consumed = true;
            }
            if (view3d_float_open) {
                SDL_Rect box, title, close_r, body;
                get_view3d_float_rects(&box, &title, &close_r, &body);
                if (point_in_rect(ev.button.x, ev.button.y, box)) consumed = true;
            }
            if (map2d_float_open) {
                SDL_Rect box, title, close_r, body;
                get_map2d_float_rects(&box, &title, &close_r, &body);
                if (point_in_rect(ev.button.x, ev.button.y, box)) consumed = true;
            }
            if (consumed) {
                g_running = running;
                return;
            }
        }
        if (ev.type == SDL_MOUSEWHEEL && input_mode == INPUT_NONE && !warp_select_mode) {
            if (ev.wheel.y > 0) {
                if (map.cur_floor > 0) {
                    map.cur_floor--;
                    if (clip_mode == CLIP_SELECT) clip_orig_f = map.cur_floor;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "上の階層へ移動 (B%dF)" : "Moved up (B%dF)",
                             map.cur_floor + 1);
                }
            } else if (ev.wheel.y < 0) {
                if (map.cur_floor + 1 < MAX_FLOORS) {
                    map.cur_floor++;
                    if (clip_mode == CLIP_SELECT) clip_orig_f = map.cur_floor;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "下の階層へ移動 (B%dF)" : "Moved down (B%dF)",
                             map.cur_floor + 1);
                }
            }
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (ev.type == SDL_MOUSEWHEEL && (view3d_float_open || map2d_float_open)) {
            int mx = 0, my = 0;
            SDL_GetMouseState(&mx, &my);
            if (view3d_float_open) {
                SDL_Rect box, title, close_r, body;
                get_view3d_float_rects(&box, &title, &close_r, &body);
                if (point_in_rect(mx, my, box)) {
                    g_running = running;
                    return;
                }
            }
            if (map2d_float_open) {
                SDL_Rect box, title, close_r, body;
                get_map2d_float_rects(&box, &title, &close_r, &body);
                if (point_in_rect(mx, my, box)) {
                    g_running = running;
                    return;
                }
            }
        }
        if (ev.type == SDL_MOUSEMOTION) {
            if (floor_palette_open && !floor_pal_edit_mode &&
                !floor_pal_dragging && !floor_pal_resizing && !floor_pal_resizing_left) {
                if (floor_pal_ghost) {
                    if (is_point_over_floor_pal_icons(ev.motion.x, ev.motion.y)) {
                        floor_pal_ghost = false;
                        needs_redraw = true;
                    }
                } else if (!is_point_over_floor_pal_box(ev.motion.x, ev.motion.y)) {
                    floor_pal_ghost = true;
                    needs_redraw = true;
                }
            }
            if (wall_palette_open && !wall_pal_edit_mode &&
                !wall_pal_dragging && !wall_pal_resizing && !wall_pal_resizing_left) {
                if (wall_pal_ghost) {
                    if (is_point_over_wall_pal_icons(ev.motion.x, ev.motion.y)) {
                        wall_pal_ghost = false;
                        needs_redraw = true;
                    }
                } else if (!is_point_over_wall_pal_box(ev.motion.x, ev.motion.y)) {
                    wall_pal_ghost = true;
                    needs_redraw = true;
                }
            }
            if (move_pad_open &&
                !move_pad_dragging && !move_pad_resizing && !move_pad_resizing_left) {
                if (move_pad_ghost) {
                    if (is_point_over_move_pad_icons(ev.motion.x, ev.motion.y)) {
                        move_pad_ghost = false;
                        needs_redraw = true;
                    }
                } else if (!is_point_over_move_pad_box(ev.motion.x, ev.motion.y)) {
                    move_pad_ghost = true;
                    needs_redraw = true;
                }
            }
            if (info_float_open && !info_menu_open &&
                !info_float_dragging && !info_float_resizing && !info_float_resizing_left) {
                SDL_Rect ibox, ibody;
                get_info_float_rects(&ibox, NULL, NULL, &ibody);
                if (info_float_ghost) {
                    if (point_in_rect(ev.motion.x, ev.motion.y, ibody)) {
                        info_float_ghost = false;
                        needs_redraw = true;
                    }
                } else if (!point_in_rect(ev.motion.x, ev.motion.y, ibox)) {
                    info_float_ghost = true;
                    needs_redraw = true;
                }
            }
            if (view3d_float_resizing_left) {
                int right = view3d_float_drag_ox;
                int nw = right - ev.motion.x;
                if (nw < 120) nw = 120;
                view3d_float_x = right - nw;
                view3d_float_w = nw;
                view3d_float_h = ev.motion.y - view3d_float_drag_oy;
                needs_redraw = true;
                g_running = running;
                return;
            }
            if (map2d_float_resizing_left) {
                int right = map2d_float_drag_ox;
                int nw = right - ev.motion.x;
                int nh = ev.motion.y - map2d_float_drag_oy - 18;
                int side = (nw > nh) ? nw : nh;
                if (side < 220) side = 220;
                map2d_float_x = right - side;
                map2d_float_w = side;
                map2d_float_h = side + 18;
                needs_redraw = true;
                g_running = running;
                return;
            }
            if (floor_pal_resizing_left) {
                int right = pal_resize_start_x;
                int nw = right - ev.motion.x;
                if (nw < 64) nw = 64;
                floor_pal_w = nw;
                floor_pal_h = ev.motion.y - pal_resize_start_y;
                if (floor_pal_h < 80) floor_pal_h = 80;
                SDL_Rect fb;
                get_floor_pal_rect(&fb, NULL, NULL, NULL, NULL, NULL, NULL);
                floor_pal_x = right - fb.w;
                needs_redraw = true;
                return;
            }
            if (wall_pal_resizing_left) {
                int right = pal_resize_start_x;
                int nw = right - ev.motion.x;
                if (nw < 64) nw = 64;
                wall_pal_w = nw;
                wall_pal_h = ev.motion.y - pal_resize_start_y;
                if (wall_pal_h < 80) wall_pal_h = 80;
                SDL_Rect wb;
                get_wall_pal_rect(&wb, NULL, NULL, NULL, NULL, NULL, NULL);
                wall_pal_x = right - wb.w;
                needs_redraw = true;
                return;
            }
            if (move_pad_resizing_left) {
                int dx = move_pad_resize_ox - ev.motion.x;
                int dy = ev.motion.y - move_pad_resize_oy;
                int delta = (dx / 3 > dy) ? (dx / 3) : dy;
                int nsz = move_pad_btn_sz + delta;
                if (nsz < 28) nsz = 28;
                if (nsz > 96) nsz = 96;
                if (nsz != move_pad_btn_sz) {
                    int old_w = 16 + move_pad_btn_sz * 3 + 12;
                    int new_w = 16 + nsz * 3 + 12;
                    move_pad_x += (old_w - new_w);
                    move_pad_btn_sz = nsz;
                    move_pad_resize_ox = ev.motion.x;
                    move_pad_resize_oy = ev.motion.y;
                    needs_redraw = true;
                }
                return;
            }
            if (view3d_float_resizing) {
            view3d_float_w = ev.motion.x - view3d_float_drag_ox;
            view3d_float_h = ev.motion.y - view3d_float_drag_oy;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (view3d_float_dragging) {
            view3d_float_x = ev.motion.x - view3d_float_drag_ox;
            view3d_float_y = ev.motion.y - view3d_float_drag_oy;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (map2d_float_resizing) {
            int nw = ev.motion.x - map2d_float_drag_ox;
            int nh = ev.motion.y - map2d_float_drag_oy - 18;
            int side = (nw > nh) ? nw : nh;
            if (side < 220) side = 220;
            map2d_float_w = side;
            map2d_float_h = side + 18;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (headup_float_resizing_left) {
            int right = headup_float_drag_ox;
            int nw = right - ev.motion.x;
            int nh = ev.motion.y - headup_float_drag_oy - 18;
            int side = (nw > nh) ? nw : nh;
            if (side < 180) side = 180;
            headup_float_x = right - side;
            headup_float_w = side;
            headup_float_h = side + 18;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (headup_float_resizing) {
            int nw = ev.motion.x - headup_float_drag_ox;
            int nh = ev.motion.y - headup_float_drag_oy - 18;
            int side = (nw > nh) ? nw : nh;
            if (side < 180) side = 180;
            headup_float_w = side;
            headup_float_h = side + 18;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (info_menu_open) {
            SDL_Rect mr = get_info_menu_rect();
            if (point_in_rect(ev.motion.x, ev.motion.y, mr)) {
                int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
                int idx = (ev.motion.y - (mr.y + 4)) / item_h;
                info_menu_hover = (idx >= 0 && idx < INFO_MENU_COUNT) ? idx : -1;
            } else {
                info_menu_hover = -1;
            }
            needs_redraw = true;
        }
        if (info_float_resizing_left) {
            int right = info_float_drag_ox;
            int nw = right - ev.motion.x;
            if (nw < 180) nw = 180;
            info_float_x = right - nw;
            info_float_w = nw;
            info_float_h = ev.motion.y - info_float_drag_oy;
            if (info_float_h < 48) info_float_h = 48;
            needs_redraw = true;
            return;
        }
        if (info_float_resizing) {
            info_float_w = ev.motion.x - info_float_drag_ox;
            info_float_h = ev.motion.y - info_float_drag_oy;
            if (info_float_w < 180) info_float_w = 180;
            if (info_float_h < 48) info_float_h = 48;
            needs_redraw = true;
            return;
        }
        if (info_float_dragging) {
            info_float_x = ev.motion.x - info_float_drag_ox;
            info_float_y = ev.motion.y - info_float_drag_oy;
            needs_redraw = true;
            return;
        }
        if (headup_float_dragging) {
            headup_float_x = ev.motion.x - headup_float_drag_ox;
            headup_float_y = ev.motion.y - headup_float_drag_oy;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (map2d_float_dragging) {
            map2d_float_x = ev.motion.x - map2d_float_drag_ox;
            map2d_float_y = ev.motion.y - map2d_float_drag_oy;
            needs_redraw = true;
            g_running = running;
            return;
        }
        if (floor_pal_resizing) {
            floor_pal_w = ev.motion.x - pal_resize_start_x;
            floor_pal_h = ev.motion.y - pal_resize_start_y;
            if (floor_pal_w < 64) floor_pal_w = 64;
            if (floor_pal_h < 80) floor_pal_h = 80;
            needs_redraw = true;
            return;
        }
        if (wall_pal_resizing) {
            wall_pal_w = ev.motion.x - pal_resize_start_x;
            wall_pal_h = ev.motion.y - pal_resize_start_y;
            if (wall_pal_w < 64) wall_pal_w = 64;
            if (wall_pal_h < 80) wall_pal_h = 80;
            needs_redraw = true;
            return;
        }
        if (floor_pal_dragging) {
                floor_pal_x = ev.motion.x - floor_pal_drag_ox;
                floor_pal_y = ev.motion.y - floor_pal_drag_oy;
                needs_redraw = true;
                return;
            } else if (wall_pal_dragging) {
                wall_pal_x = ev.motion.x - wall_pal_drag_ox;
                wall_pal_y = ev.motion.y - wall_pal_drag_oy;
                needs_redraw = true;
                return;
            } else if (move_pad_resizing) {
                int dx = ev.motion.x - move_pad_resize_ox;
                int dy = ev.motion.y - move_pad_resize_oy;
                int delta = (dx / 3 > dy) ? (dx / 3) : dy;
                int nsz = move_pad_btn_sz + delta;
                if (nsz < 28) nsz = 28;
                if (nsz > 96) nsz = 96;
                if (nsz != move_pad_btn_sz) {
                    move_pad_btn_sz = nsz;
                    move_pad_resize_ox = ev.motion.x;
                    move_pad_resize_oy = ev.motion.y;
                    needs_redraw = true;
                }
            } else if (move_pad_dragging) {
                move_pad_x = ev.motion.x - move_pad_drag_ox;
                move_pad_y = ev.motion.y - move_pad_drag_oy;
                needs_redraw = true;
                return;
            } else if (mouse_help_open) {
                return;
            } else if (other_menu_open) {
                update_other_menu_hover(ev.motion.x, ev.motion.y);
            } else if (wall_menu_open) {
                update_wall_menu_hover(ev.motion.x, ev.motion.y);
            } else if (floor_menu_open) {
                update_floor_menu_hover(ev.motion.x, ev.motion.y);
            } else if ((clip_mode == CLIP_SELECT || clip_mode == CLIP_PASTE) && clip_dragging && input_mode == INPUT_NONE) {
                update_hover_from_mouse(ev.motion.x, ev.motion.y);
                if (hover_kind != HOVER_NONE && (map.cx != hover_x || map.cy != hover_y)) {
                    map.cx = hover_x;
                    map.cy = hover_y;
                    needs_redraw = true;
                }
            } else if (tp_mode && input_mode == INPUT_NONE && (ev.motion.state & SDL_BUTTON_LMASK)) {
                update_hover_from_mouse(ev.motion.x, ev.motion.y);
                if (hover_kind != HOVER_NONE && (map.cx != hover_x || map.cy != hover_y)) {
                    map.cx = hover_x;
                    map.cy = hover_y;
                    needs_redraw = true;
                }
            } else {
                if (floor_palette_open) {
                    int nh = hit_floor_palette_item(ev.motion.x, ev.motion.y);
                    if (nh != floor_pal_hover) { floor_pal_hover = nh; needs_redraw = true; }
                }
                if (wall_palette_open) {
                    int nh = hit_wall_palette_item(ev.motion.x, ev.motion.y);
                    if (nh != wall_pal_hover) { wall_pal_hover = nh; needs_redraw = true; }
                }
                if (move_pad_open) {
                    int nh = hit_move_pad_btn(ev.motion.x, ev.motion.y);
                    if (nh != move_pad_hover) { move_pad_hover = nh; needs_redraw = true; }
                }
                int new_fpz = hit_fp_zone(ev.motion.x, ev.motion.y);
                if (new_fpz != fp_hover_zone) {
                    fp_hover_zone = new_fpz;
                    needs_redraw = true;
                }
                bool over_float = false;
                if (floor_palette_open) {
                    if (floor_pal_ghost) {
                        if (is_point_over_floor_pal_icons(ev.motion.x, ev.motion.y)) over_float = true;
                    } else {
                        SDL_Rect fbox;
                        get_floor_pal_rect(&fbox, NULL, NULL, NULL, NULL, NULL, NULL);
                        if (point_in_rect(ev.motion.x, ev.motion.y, fbox)) over_float = true;
                    }
                }
                if (wall_palette_open && !over_float) {
                    if (wall_pal_ghost) {
                        if (is_point_over_wall_pal_icons(ev.motion.x, ev.motion.y)) over_float = true;
                    } else {
                        SDL_Rect wbox;
                        get_wall_pal_rect(&wbox, NULL, NULL, NULL, NULL, NULL, NULL);
                        if (point_in_rect(ev.motion.x, ev.motion.y, wbox)) over_float = true;
                    }
                }
                if (move_pad_open && !over_float) {
                    if (move_pad_ghost) {
                        if (is_point_over_move_pad_icons(ev.motion.x, ev.motion.y)) over_float = true;
                    } else {
                        SDL_Rect mbox;
                        get_move_pad_rect(&mbox, NULL, NULL, NULL);
                        if (point_in_rect(ev.motion.x, ev.motion.y, mbox)) over_float = true;
                    }
                }
                if (view3d_float_open && !over_float) {
                    SDL_Rect box, title, close_r, body;
                    get_view3d_float_rects(&box, &title, &close_r, &body);
                    if (point_in_rect(ev.motion.x, ev.motion.y, box)) over_float = true;
                }
                if (map2d_float_open && !over_float) {
                    SDL_Rect box, title, close_r, body;
                    get_map2d_float_rects(&box, &title, &close_r, &body);
                    if (point_in_rect(ev.motion.x, ev.motion.y, box) &&
                        !point_in_rect(ev.motion.x, ev.motion.y, body)) {
                        over_float = true;
                    }
                }
                if (over_float) {
                    if (hover_kind != HOVER_NONE) {
                        hover_kind = HOVER_NONE;
                        needs_redraw = true;
                    }
                } else {
                    update_hover_from_mouse(ev.motion.x, ev.motion.y);
                }
                if (wall_press_active &&
                    (hover_kind != HOVER_WALL || hover_x != wall_press_x ||
                     hover_y != wall_press_y || hover_dir != wall_press_dir)) {
                    wall_press_active = false;
                }
                if (floor_press_active &&
                    (hover_kind != HOVER_CELL || hover_x != floor_press_x || hover_y != floor_press_y)) {
                    floor_press_active = false;
                }
                if (warp_select_mode && hover_kind == HOVER_CELL) {
                    if (map.cx != hover_x || map.cy != hover_y) {
                        map.cx = hover_x;
                        map.cy = hover_y;
                        needs_redraw = true;
                    }
                }
            }
            g_running = running;
            return;
        } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_RIGHT) {
            if (mouse_help_open || other_menu_open || wall_menu_open || floor_menu_open || input_mode != INPUT_NONE) {
                g_running = running;
                return;
            }
            if (wall_palette_open) {
                int wi = hit_wall_palette_item(ev.button.x, ev.button.y);
                if (wi >= 0) {
                    if (wall_pal_edit_mode) {
                        wi = normalize_wall_pal_idx(wi);
                        if (wi > 0) {
                            wall_pal_hidden_mask ^= (1u << wi);
                            save_pal_visibility_cfg();
                            needs_redraw = true;
                        }
                        g_running = running;
                        return;
                    }
                    uint8_t wt = WALL_PAL_ITEMS[wi];
                    if (wt != WALL_SOLID) {
                        set_wall_brush_mode(wt, false);
                    } else {
                        set_wall_brush_mode(WALL_NONE, false);
                    }
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
            }
            if (floor_palette_open) {
                int fi = hit_floor_palette_item(ev.button.x, ev.button.y);
                if (fi >= 0) {
                    if (floor_pal_edit_mode) {
                        if (fi < FLOOR_PAL_COUNT) {
                            fi = normalize_floor_pal_idx(fi);
                            if (fi > 0) {
                                floor_pal_hidden_mask ^= (1u << fi);
                                save_pal_visibility_cfg();
                                needs_redraw = true;
                            }
                        }
                        g_running = running;
                        return;
                    }
                    FloorPalItem hit = FLOOR_PAL_ITEMS[fi];
                    if (hit.kind != FBRUSH_VISITED) {
                        set_floor_brush_mode(hit.kind, hit.tile, false);
                        needs_redraw = true;
                    }
                    g_running = running;
                    return;
                }
            }
            update_hover_from_mouse(ev.button.x, ev.button.y);
            if (hover_kind == HOVER_CELL && hover_x >= 0 && hover_x < map.size && hover_y >= 0 && hover_y < map.size) {
                if (hover_x == map.cx && hover_y == map.cy) {
                    map.dir = (map.dir + 1) & 3;
                    needs_redraw = true;
                } else {
                    set_all_pal_ghost(true);
                    handle_floor_secondary_action_ex(hover_x, hover_y, ev.button.x, ev.button.y, false);
                }
            } else if (hover_kind == HOVER_WALL && hover_x >= 0 && hover_x < map.size && hover_y >= 0 && hover_y < map.size) {
                set_all_pal_ghost(true);
                handle_wall_secondary_action_ex(hover_x, hover_y, hover_dir, ev.button.x, ev.button.y, false);
            }
            g_running = running;
            return;
        } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
            if (headup_float_open && input_mode == INPUT_NONE &&
                !other_menu_open && !floor_menu_open && !wall_menu_open && !mouse_help_open &&
                last_hu_grid_cell_px > 0) {
                int gpx = last_hu_grid_cell_px * HEADUP_VIEW_SIZE;
                if (ev.button.x >= last_hu_grid_ox && ev.button.x < last_hu_grid_ox + gpx &&
                    ev.button.y >= last_hu_grid_oy && ev.button.y < last_hu_grid_oy + gpx) {
                    map2d_swipe_active = true;
                    map2d_swipe_x = ev.button.x;
                    map2d_swipe_y = ev.button.y;
                }
            }
            if (mouse_help_open) {
                mouse_help_open = false;
                needs_redraw = true;
                return;
            }
            if (other_menu_open) {
                handle_other_menu_click(ev.button.x, ev.button.y);
                return;
            }
            if (move_pad_open && !wall_menu_open && !floor_menu_open &&
                (!move_pad_ghost || is_point_over_move_pad_icons(ev.button.x, ev.button.y))) {
                SDL_Rect mbox, mtitle, mclose;
                get_move_pad_rect(&mbox, &mtitle, &mclose, NULL);
                if (point_in_rect(ev.button.x, ev.button.y, mclose)) {
                    move_pad_open = false;
                    save_layout_config();
                    move_pad_hover = -1;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, move_pad_resize_rect)) {
                    bring_float_to_front(FWIN_MOVE_PAD);
                    move_pad_resizing = true;
                    move_pad_resize_ox = ev.button.x;
                    move_pad_resize_oy = ev.button.y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, move_pad_resize_l_rect)) {
                    bring_float_to_front(FWIN_MOVE_PAD);
                    move_pad_resizing_left = true;
                    move_pad_resize_ox = ev.button.x;
                    move_pad_resize_oy = ev.button.y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, mtitle)) {
                    bring_float_to_front(FWIN_MOVE_PAD);
                    move_pad_dragging = true;
                    move_pad_drag_ox = ev.button.x - move_pad_x;
                    move_pad_drag_oy = ev.button.y - move_pad_y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, mbox)) {
                    bring_float_to_front(FWIN_MOVE_PAD);
                    int bi = hit_move_pad_btn(ev.button.x, ev.button.y);
                    if (bi >= 0) {
                        execute_move_pad_btn(bi);
                    }
                    g_running = running;
                    return;
                }
            }
            if (wall_palette_open && !wall_menu_open && !floor_menu_open &&
                (!wall_pal_ghost || is_point_over_wall_pal_icons(ev.button.x, ev.button.y))) {
                SDL_Rect wbox, wtitle, wclose;
                get_wall_pal_rect(&wbox, &wtitle, &wclose, NULL, NULL, NULL, NULL);
                if (wall_pal_edit_mode && point_in_rect(ev.button.x, ev.button.y, wall_pal_ok_rect)) {
                    bring_float_to_front(FWIN_WALL_PAL);
                    wall_pal_edit_mode = false;
                    save_pal_visibility_cfg();
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, wclose)) {
                    if (wall_pal_edit_mode) {
                        wall_pal_hidden_mask = wall_pal_mask_backup;
                        wall_pal_edit_mode = false;
                    }
                    wall_palette_open = false;
                    save_layout_config();
                    wall_pal_hover = -1;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, wall_pal_cfg_rect)) {
                    bring_float_to_front(FWIN_WALL_PAL);
                    if (!wall_pal_edit_mode) {
                        wall_pal_mask_backup = wall_pal_hidden_mask;
                        wall_pal_edit_mode = true;
                    } else {
                        wall_pal_hidden_mask = wall_pal_mask_backup;
                        wall_pal_edit_mode = false;
                    }
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                {
                    int g = 18;
                    int mid_x = wbox.x + wbox.w / 2;
                    SDL_Rect l_grip = { wbox.x - 2, wbox.y + wbox.h - g + 2, g, g };
                    SDL_Rect r_grip = { wbox.x + wbox.w - g + 2, wbox.y + wbox.h - g + 2, g, g };
                    if (ev.button.x < mid_x && point_in_rect(ev.button.x, ev.button.y, l_grip)) {
                        bring_float_to_front(FWIN_WALL_PAL);
                        wall_pal_resizing = false;
                        save_layout_config();
                        wall_pal_resizing_left = true;
                        pal_resize_start_x = wbox.x + wbox.w;
                        pal_resize_start_y = ev.button.y - wbox.h;
                        g_running = running;
                        return;
                    }
                    if (ev.button.x >= mid_x && point_in_rect(ev.button.x, ev.button.y, r_grip)) {
                        bring_float_to_front(FWIN_WALL_PAL);
                        wall_pal_resizing_left = false;
                        save_layout_config();
                        wall_pal_resizing = true;
                        pal_resize_start_x = ev.button.x - wbox.w;
                        pal_resize_start_y = ev.button.y - wbox.h;
                        g_running = running;
                        return;
                    }
                }
                if (point_in_rect(ev.button.x, ev.button.y, wtitle)) {
                    bring_float_to_front(FWIN_WALL_PAL);
                    wall_pal_dragging = true;
                    wall_pal_drag_ox = ev.button.x - wall_pal_x;
                    wall_pal_drag_oy = ev.button.y - wall_pal_y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, wbox)) {
                    bring_float_to_front(FWIN_WALL_PAL);
                    int wi = hit_wall_palette_item(ev.button.x, ev.button.y);
                    if (wi >= 0) {
                        if (wall_pal_edit_mode) {
                            wi = normalize_wall_pal_idx(wi);
                            if (wi > 0) {
                                wall_pal_hidden_mask ^= (1u << wi);
                                save_pal_visibility_cfg();
                                needs_redraw = true;
                            }
                            g_running = running;
                            return;
                        }
                        uint8_t wt = WALL_PAL_ITEMS[wi];
                        Uint32 now = SDL_GetTicks();
                        if (wt == WALL_SOLID) {
                            set_wall_brush_mode(WALL_NONE, false);
                            last_wpal_click_tick = 0;
                            wpal_press_active = false;
                        } else if (wi == last_wpal_click_idx && (now - last_wpal_click_tick) <= 350) {
                            set_wall_brush_mode(wt, true);
                            last_wpal_click_tick = 0;
                            wpal_press_active = false;
                            wpal_lp_fired = true;
                        } else {
                            set_wall_brush_mode(wt, false);
                            last_wpal_click_tick = now;
                            last_wpal_click_idx = wi;
                            wpal_press_active = true;
                            wpal_lp_fired = false;
                            wpal_press_start = now;
                            wpal_press_idx = wi;
                        }
                        needs_redraw = true;
                    }
                    g_running = running;
                    return;
                }
            }
            if (floor_palette_open && !wall_menu_open && !floor_menu_open &&
                (!floor_pal_ghost || is_point_over_floor_pal_icons(ev.button.x, ev.button.y))) {
                SDL_Rect fbox, ftitle, fclose_r;
                get_floor_pal_rect(&fbox, &ftitle, &fclose_r, NULL, NULL, NULL, NULL);
                if (floor_pal_edit_mode && point_in_rect(ev.button.x, ev.button.y, floor_pal_ok_rect)) {
                    bring_float_to_front(FWIN_FLOOR_PAL);
                    floor_pal_edit_mode = false;
                    save_pal_visibility_cfg();
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, fclose_r)) {
                    if (floor_pal_edit_mode) {
                        floor_pal_hidden_mask = floor_pal_mask_backup;
                        floor_pal_edit_mode = false;
                    }
                    floor_palette_open = false;
                    save_layout_config();
                    floor_pal_hover = -1;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, floor_pal_cfg_rect)) {
                    bring_float_to_front(FWIN_FLOOR_PAL);
                    if (!floor_pal_edit_mode) {
                        floor_pal_mask_backup = floor_pal_hidden_mask;
                        floor_pal_edit_mode = true;
                    } else {
                        floor_pal_hidden_mask = floor_pal_mask_backup;
                        floor_pal_edit_mode = false;
                    }
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                {
                    int g = 18;
                    int mid_x = fbox.x + fbox.w / 2;
                    SDL_Rect l_grip = { fbox.x - 2, fbox.y + fbox.h - g + 2, g, g };
                    SDL_Rect r_grip = { fbox.x + fbox.w - g + 2, fbox.y + fbox.h - g + 2, g, g };
                    if (ev.button.x < mid_x && point_in_rect(ev.button.x, ev.button.y, l_grip)) {
                        bring_float_to_front(FWIN_FLOOR_PAL);
                        floor_pal_resizing = false;
                        save_layout_config();
                        floor_pal_resizing_left = true;
                        pal_resize_start_x = fbox.x + fbox.w;
                        pal_resize_start_y = ev.button.y - fbox.h;
                        g_running = running;
                        return;
                    }
                    if (ev.button.x >= mid_x && point_in_rect(ev.button.x, ev.button.y, r_grip)) {
                        bring_float_to_front(FWIN_FLOOR_PAL);
                        floor_pal_resizing_left = false;
                        save_layout_config();
                        floor_pal_resizing = true;
                        pal_resize_start_x = ev.button.x - fbox.w;
                        pal_resize_start_y = ev.button.y - fbox.h;
                        g_running = running;
                        return;
                    }
                }
                if (point_in_rect(ev.button.x, ev.button.y, ftitle)) {
                    bring_float_to_front(FWIN_FLOOR_PAL);
                    floor_pal_dragging = true;
                    floor_pal_drag_ox = ev.button.x - floor_pal_x;
                    floor_pal_drag_oy = ev.button.y - floor_pal_y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, fbox)) {
                    bring_float_to_front(FWIN_FLOOR_PAL);
                    int fi = hit_floor_palette_item(ev.button.x, ev.button.y);
                    if (fi >= 0) {
                        if (floor_pal_edit_mode) {
                            if (fi < FLOOR_PAL_COUNT) {
                                fi = normalize_floor_pal_idx(fi);
                                if (fi > 0) {
                                    floor_pal_hidden_mask ^= (1u << fi);
                                    save_pal_visibility_cfg();
                                    needs_redraw = true;
                                }
                            }
                            g_running = running;
                            return;
                        }
                        FloorPalItem hit = FLOOR_PAL_ITEMS[fi];
                        Uint32 now = SDL_GetTicks();
                        if (hit.kind == FBRUSH_VISITED) {
                            if (floor_brush_kind == FBRUSH_VISITED || floor_brush_kind == FBRUSH_MOVE) {
                                toggle_autovisit_and_sync_brush();
                            } else {
                                int target_kind = fp_autovisit ? FBRUSH_VISITED : FBRUSH_MOVE;
                                set_floor_brush_mode(target_kind, TILE_NONE, false);
                            }
                            last_fpal_click_tick = 0;
                            fpal_press_active = false;
                        } else if (fi == last_fpal_click_idx && (now - last_fpal_click_tick) <= 350) {
                            set_floor_brush_mode(hit.kind, hit.tile, true);
                            last_fpal_click_tick = 0;
                            fpal_press_active = false;
                            fpal_lp_fired = true;
                        } else {
                            set_floor_brush_mode(hit.kind, hit.tile, false);
                            last_fpal_click_tick = now;
                            last_fpal_click_idx = fi;
                            fpal_press_active = true;
                            fpal_lp_fired = false;
                            fpal_press_start = now;
                            fpal_press_idx = fi;
                        }
                        needs_redraw = true;
                    }
                    g_running = running;
                    return;
                }
            }
            if (wall_menu_open) {
                update_wall_menu_hover(ev.button.x, ev.button.y);
                uint8_t w_tmp = WALL_NONE;
                if (wall_menu_item_to_type(wall_menu_hover, wall_menu_sub_hover, &w_tmp)) {
                    Uint32 now = SDL_GetTicks();
                    int dmx = ev.button.x - last_wmenu_mx;
                    int dmy = ev.button.y - last_wmenu_my;
                    bool is_dbl = (now - last_wmenu_click_tick <= 350) &&
                                  (wall_menu_hover == last_wmenu_main && wall_menu_sub_hover == last_wmenu_sub) &&
                                  (dmx >= -4 && dmx <= 4 && dmy >= -4 && dmy <= 4);
                    if (is_dbl) {
                        last_wmenu_click_tick = 0;
                        commit_wall_menu_selection(wall_menu_hover, wall_menu_sub_hover, true);
                    } else {
                        last_wmenu_click_tick = now;
                        last_wmenu_main = wall_menu_hover;
                        last_wmenu_sub = wall_menu_sub_hover;
                        last_wmenu_mx = ev.button.x;
                        last_wmenu_my = ev.button.y;
                        wmenu_item_press = true;
                        wmenu_item_lp_fired = false;
                        wmenu_item_press_start = now;
                        wmenu_item_main = wall_menu_hover;
                        wmenu_item_sub = wall_menu_sub_hover;
                    }
                } else if (!(wall_menu_hover == WMENU_BARRED || wall_menu_hover == WMENU_ONEWAY)) {
                    close_wall_menu();
                }
                g_running = running;
                return;
            }
            if (floor_menu_open) {
                update_floor_menu_hover(ev.button.x, ev.button.y);
                if (floor_menu_hover == FMENU_MEMO) {
                    int mx = floor_menu_x;
                    int my = floor_menu_y;
                    close_floor_menu();
                    fmenu_last_applied = false;
                    last_floor_click_tick = 0;
                    last_wall_click_tick = 0;
                    floor_press_active = false;
                    floor_longpress_fired = true;
                    wall_press_active = false;
                    wall_longpress_fired = true;
                    if (mx >= 0 && mx < map.size && my >= 0 && my < map.size) {
                        map.cx = mx;
                        map.cy = my;
                        Cell *mc = &map.grid[map.cur_floor][map.cy][map.cx];
                        snprintf(input_buf, MEMO_LEN, "%.127s", mc->memo);
                        composition_buf[0] = '\0';
                        input_mode = INPUT_MEMO;
#ifdef __EMSCRIPTEN__
                        web_open_text_input(ui_lang == LANG_JA ? "メモ入力:" : "Memo:", mc->memo);
#else
                        SDL_StartTextInput();
#endif
                    }
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                int kind_tmp = 0; uint8_t tile_tmp = TILE_NONE;
                if (floor_menu_item_to_action(floor_menu_hover, floor_menu_sub_hover, &kind_tmp, &tile_tmp)) {
                    Uint32 now = SDL_GetTicks();
                    int dmx = ev.button.x - last_fmenu_mx;
                    int dmy = ev.button.y - last_fmenu_my;
                    bool is_dbl = (now - last_fmenu_click_tick <= 350) &&
                                  (floor_menu_hover == last_fmenu_main && floor_menu_sub_hover == last_fmenu_sub) &&
                                  (dmx >= -4 && dmx <= 4 && dmy >= -4 && dmy <= 4);
                    if (is_dbl) {
                        last_fmenu_click_tick = 0;
                        commit_floor_menu_selection(floor_menu_hover, floor_menu_sub_hover, true);
                    } else {
                        last_fmenu_click_tick = now;
                        last_fmenu_main = floor_menu_hover;
                        last_fmenu_sub = floor_menu_sub_hover;
                        last_fmenu_mx = ev.button.x;
                        last_fmenu_my = ev.button.y;
                        fmenu_item_press = true;
                        fmenu_item_lp_fired = false;
                        fmenu_item_press_start = now;
                        fmenu_item_main = floor_menu_hover;
                        fmenu_item_sub = floor_menu_sub_hover;
                    }
                } else if (get_floor_sub_count(floor_menu_hover) == 0) {
                    close_floor_menu();
                }
                g_running = running;
                return;
            }
            if (fmenu_last_applied && input_mode == INPUT_NONE) {
                Uint32 now = SDL_GetTicks();
                int fdx = ev.button.x - fmenu_last_apply_mx;
                int fdy = ev.button.y - fmenu_last_apply_my;
                if (now - fmenu_last_apply_tick <= 350 &&
                    fdx >= -4 && fdx <= 4 && fdy >= -4 && fdy <= 4) {
                    int kind = FBRUSH_VISITED;
                    uint8_t tile = TILE_NONE;
                    if (floor_menu_item_to_action(fmenu_last_apply_main, fmenu_last_apply_sub, &kind, &tile)) {
                        set_floor_brush_pinned(kind, tile);
                    }
                    fmenu_last_applied = false;
                    last_floor_click_tick = 0;
                    last_wall_click_tick = 0;
                    floor_press_active = false;
                    floor_longpress_fired = true;
                    wall_press_active = false;
                    wall_longpress_fired = true;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                fmenu_last_applied = false;
            }
            if (wmenu_last_applied && input_mode == INPUT_NONE) {
                Uint32 now = SDL_GetTicks();
                int wdx = ev.button.x - wmenu_last_apply_mx;
                int wdy = ev.button.y - wmenu_last_apply_my;
                if (now - wmenu_last_apply_tick <= 350 &&
                    wdx >= -4 && wdx <= 4 && wdy >= -4 && wdy <= 4) {
                    uint8_t w = WALL_NONE;
                    if (wall_menu_item_to_type(wmenu_last_apply_main, wmenu_last_apply_sub, &w)) {
                        set_wall_brush_pinned(w);
                    }
                    wmenu_last_applied = false;
                    last_floor_click_tick = 0;
                    last_wall_click_tick = 0;
                    floor_press_active = false;
                    floor_longpress_fired = true;
                    wall_press_active = false;
                    wall_longpress_fired = true;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                wmenu_last_applied = false;
            }
            if (handle_ui_button_click(ev.button.x, ev.button.y)) {
                return;
            }
            if (input_mode != INPUT_NONE) {
                return;
            }
            update_hover_from_mouse(ev.button.x, ev.button.y);
            if (warp_select_mode && input_mode == INPUT_NONE) {
                if (hover_kind != HOVER_NONE) {
                    int dest_x = hover_x;
                    int dest_y = hover_y;
                    map.cx = warp_orig_x;
                    map.cy = warp_orig_y;
                    history_push();
                    map.grid[map.cur_floor][warp_orig_y][warp_orig_x].tile = TILE_WARP;
                    map.warps[map.cur_floor][warp_orig_y][warp_orig_x].active = 1;
                    map.warps[map.cur_floor][warp_orig_y][warp_orig_x].dest_x = (uint8_t)dest_x;
                    map.warps[map.cur_floor][warp_orig_y][warp_orig_x].dest_y = (uint8_t)dest_y;
                    warp_select_mode = false;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ワープ設定: (E%02d, N%02d) -> (E%02d, N%02d)"
                                                : "Warp set: (E%02d, N%02d) -> (E%02d, N%02d)",
                             warp_orig_x, warp_orig_y, dest_x, dest_y);
                    needs_redraw = true;
                }
                g_running = running;
                return;
            }
            if (tp_mode && input_mode == INPUT_NONE) {
                if (hover_kind != HOVER_NONE) {
                    map.cx = hover_x;
                    map.cy = hover_y;
                    needs_redraw = true;
                }
                return;
            }
            if (clip_mode == CLIP_SELECT && input_mode == INPUT_NONE) {
                if (hover_kind != HOVER_NONE) {
                    if (clip_select_waiting_first) {
                        clip_x1 = hover_x;
                        clip_y1 = hover_y;
                        map.cx = hover_x;
                        map.cy = hover_y;
                        clip_select_waiting_first = false;
                        clip_dragging = true;
                    } else {
                        map.cx = hover_x;
                        map.cy = hover_y;
                        clip_dragging = true;
                    }
                    needs_redraw = true;
                }
                return;
            }
            if (clip_mode == CLIP_PASTE && input_mode == INPUT_NONE) {
                if (hover_kind != HOVER_NONE) {
                    map.cx = hover_x;
                    map.cy = hover_y;
                    clip_dragging = true;
                    needs_redraw = true;
                }
                return;
            }
#ifdef __EMSCRIPTEN__
            if (header_adjust_mode) {
                return;
            }
#endif
            if (input_mode == INPUT_NONE && (hover_kind == HOVER_NONE || view3d_float_open)) {
                int fpz = hit_fp_zone(ev.button.x, ev.button.y);
                if (fpz != FPZ_NONE) {
                    set_all_pal_ghost(true);
                    fp_hover_zone = fpz;
                    fp_press_active = true;
                    fp_press_zone = fpz;
                    fp_press_x = ev.button.x;
                    fp_press_y = ev.button.y;
                    g_running = running;
                    return;
                }
                if (hover_kind == HOVER_NONE) {
                    bool in_map2d_float = false;
                    if (map2d_float_open) {
                        SDL_Rect mbox;
                        get_map2d_float_rects(&mbox, NULL, NULL, NULL);
                        in_map2d_float = point_in_rect(ev.button.x, ev.button.y, mbox);
                    }
                    bool in_view3d_float = false;
                    if (view3d_float_open) {
                        SDL_Rect vbox;
                        get_view3d_float_rects(&vbox, NULL, NULL, NULL);
                        in_view3d_float = point_in_rect(ev.button.x, ev.button.y, vbox);
                    }
                    bool in_map2d_margin = false;
                    if (!map2d_float_open && last_grid_cell_px > 0) {
                        int grid_px = map.size * last_grid_cell_px;
                        int pad_l = last_grid_cell_px; /* 左: 座標ラベル幅 */
                        int pad_b = last_grid_cell_px; /* 下: 座標ラベル幅 */
                        int pad_r = 8;                 /* 右: 細い縁のみ */
                        int pad_t = 8;                 /* 上: 細い縁のみ */
                        if (ev.button.x >= last_grid_ox - pad_l &&
                            ev.button.x <  last_grid_ox + grid_px + pad_r &&
                            ev.button.y >= last_grid_oy - pad_t &&
                            ev.button.y <  last_grid_oy + grid_px + pad_b) {
                            in_map2d_margin = true;
                        }
                    }
                    if (!in_map2d_float && !in_view3d_float && !in_map2d_margin) {
                        open_other_menu(ev.button.x, ev.button.y);
                    }
                    return;
                }
            }
            if (hover_kind == HOVER_CELL && input_mode == INPUT_NONE) {
                set_all_pal_ghost(true);
                Uint32 now = SDL_GetTicks();
                int dmx = ev.button.x - last_floor_click_mx;
                int dmy = ev.button.y - last_floor_click_my;
                bool is_dbl = (now - last_floor_click_tick <= 350) &&
                              (hover_x == last_floor_click_x && hover_y == last_floor_click_y) &&
                              (dmx >= -4 && dmx <= 4 && dmy >= -4 && dmy <= 4);
                if (is_dbl) {
                    last_floor_click_tick = 0;
                    if (last_click_modified_floor) {
                        char saved_msg[sizeof(status_msg)];
                        snprintf(saved_msg, sizeof(saved_msg), "%s", status_msg);
                        perform_undo();
                        snprintf(status_msg, sizeof(status_msg), "%s", saved_msg);
                        last_click_modified_floor = false;
                    }
                    floor_press_active = false;
                    floor_longpress_fired = true;
                    handle_floor_secondary_action(hover_x, hover_y, ev.button.x, ev.button.y);
                } else {
                    last_click_modified_floor = false;
                    last_click_modified_wall = false;
                    last_floor_click_tick = now;
                    last_floor_click_x = hover_x;
                    last_floor_click_y = hover_y;
                    last_floor_click_mx = ev.button.x;
                    last_floor_click_my = ev.button.y;
                    floor_press_active = true;
                    floor_longpress_fired = false;
                    floor_press_start = now;
                    floor_press_x = hover_x;
                    floor_press_y = hover_y;
                }
                g_running = running;
                return;
            }
            if (hover_kind == HOVER_WALL && input_mode == INPUT_NONE) {
                set_all_pal_ghost(true);
                Uint32 now = SDL_GetTicks();
                int dmx = ev.button.x - last_wall_click_mx;
                int dmy = ev.button.y - last_wall_click_my;
                bool is_dbl = (now - last_wall_click_tick <= 350) &&
                              (hover_x == last_wall_click_x && hover_y == last_wall_click_y && hover_dir == last_wall_click_dir) &&
                              (dmx >= -4 && dmx <= 4 && dmy >= -4 && dmy <= 4);

                if (is_dbl) {
                    last_wall_click_tick = 0;
                    if (last_click_modified_wall) {
                        char saved_msg[sizeof(status_msg)];
                        snprintf(saved_msg, sizeof(saved_msg), "%s", status_msg);
                        perform_undo();
                        snprintf(status_msg, sizeof(status_msg), "%s", saved_msg);
                        last_click_modified_wall = false;
                    }
                    wall_press_active = false;
                    wall_longpress_fired = true;
                    handle_wall_secondary_action(hover_x, hover_y, hover_dir, ev.button.x, ev.button.y);
                } else {
                    last_click_modified_wall = false;
                    last_click_modified_floor = false;
                    last_wall_click_tick = now;
                    last_wall_click_x = hover_x;
                    last_wall_click_y = hover_y;
                    last_wall_click_dir = hover_dir;
                    last_wall_click_mx = ev.button.x;
                    last_wall_click_my = ev.button.y;

                    wall_press_active = true;
                    wall_longpress_fired = false;
                    wall_press_start = now;
                    wall_press_x = hover_x;
                    wall_press_y = hover_y;
                    wall_press_dir = hover_dir;

                }
            }
            g_running = running;
            return;
        } else if (ev.type == SDL_MOUSEBUTTONUP && ev.button.button == SDL_BUTTON_LEFT) {
            fpal_press_active = false;
            wpal_press_active = false;
            if (map2d_swipe_active) {
                int dx = ev.button.x - map2d_swipe_x;
                int dy = ev.button.y - map2d_swipe_y;
                int adx = (dx < 0) ? -dx : dx;
                int ady = (dy < 0) ? -dy : dy;
                const int drag_thresh = 18;
                map2d_swipe_active = false;
                if (headup_float_open && (adx >= drag_thresh || ady >= drag_thresh)) {
                    wall_press_active = false;
                    if (input_mode == INPUT_NONE) {
                        if (ady >= adx) {
                            step_forward((dy < 0) ? 1 : -1);
                        } else {
                            int strafe_dir = (dx < 0) ? ((map.dir + 3) % 4) : ((map.dir + 1) % 4);
                            step_in_direction(strafe_dir);
                        }
                        needs_redraw = true;
                    }
                    g_running = running;
                    return;
                }
            }
            if (fp_press_active) {
                int dx = ev.button.x - fp_press_x;
                int dy = ev.button.y - fp_press_y;
                int adx = (dx < 0) ? -dx : dx;
                int ady = (dy < 0) ? -dy : dy;
                const int drag_thresh = 28;
                int act_zone = fp_press_zone;
                if (adx >= drag_thresh || ady >= drag_thresh) {
                    if (ady >= adx) {
                        act_zone = (dy < 0) ? FPZ_MOVE_FWD : FPZ_MOVE_BACK;
                    } else {
                        act_zone = (dx < 0) ? FPZ_TURN_L : FPZ_TURN_R;
                    }
                    fp_drag_flash_zone = act_zone;
                    fp_drag_flash_until = SDL_GetTicks() + 300;
                } else {
                    int rel_zone = hit_fp_zone(ev.button.x, ev.button.y);
                    if (rel_zone != FPZ_NONE) act_zone = rel_zone;
                }
                fp_press_active = false;
                fp_press_zone = FPZ_NONE;
                if (input_mode == INPUT_NONE) {
                    execute_fp_zone_action(act_zone);
                    fp_hover_zone = hit_fp_zone(ev.button.x, ev.button.y);
                    needs_redraw = true;
                }
                g_running = running;
                return;
            }
            if (floor_pal_dragging || wall_pal_dragging || move_pad_dragging || move_pad_resizing || move_pad_resizing_left || floor_pal_resizing_left || wall_pal_resizing_left ||
                floor_pal_resizing || wall_pal_resizing ||
                view3d_float_dragging || view3d_float_resizing ||
                map2d_float_dragging || map2d_float_resizing) {
                floor_pal_resizing = false;
                save_layout_config();
            view3d_float_resizing = false;
            save_layout_config();
            view3d_float_dragging = false;
            save_layout_config();
            map2d_float_resizing = false;
            save_layout_config();
            map2d_float_dragging = false;
            save_layout_config();
            wall_pal_resizing = false;
            save_layout_config();
            floor_pal_dragging = false;
            save_layout_config();
                wall_pal_dragging = false;
                save_layout_config();
                move_pad_dragging = false;
                save_layout_config();
                move_pad_resizing = false;
                save_layout_config();
                move_pad_resizing_left = false;
                save_layout_config();
                floor_pal_resizing_left = false;
                save_layout_config();
                wall_pal_resizing_left = false;
                save_layout_config();
                view3d_float_resizing_left = false;
                save_layout_config();
                map2d_float_resizing_left = false;
                save_layout_config();
                needs_redraw = true;
                g_running = running;
                return;
            }
            if (clip_dragging) {
                clip_dragging = false;
                needs_redraw = true;
            }
            if (fmenu_item_press && !fmenu_item_lp_fired) {
                fmenu_last_applied = true;
                fmenu_last_apply_tick = SDL_GetTicks();
                fmenu_last_apply_main = fmenu_item_main;
                fmenu_last_apply_sub = fmenu_item_sub;
                fmenu_last_apply_mx = ev.button.x;
                fmenu_last_apply_my = ev.button.y;
                commit_floor_menu_selection(fmenu_item_main, fmenu_item_sub, false);
            }
            fmenu_item_press = false;
            fmenu_item_lp_fired = false;
            if (wmenu_item_press && !wmenu_item_lp_fired) {
                wmenu_last_applied = true;
                wmenu_last_apply_tick = SDL_GetTicks();
                wmenu_last_apply_main = wmenu_item_main;
                wmenu_last_apply_sub = wmenu_item_sub;
                wmenu_last_apply_mx = ev.button.x;
                wmenu_last_apply_my = ev.button.y;
                commit_wall_menu_selection(wmenu_item_main, wmenu_item_sub, false);
            }
            wmenu_item_press = false;
            wmenu_item_lp_fired = false;
            if (floor_press_active && !floor_longpress_fired) {
                update_hover_from_mouse(ev.button.x, ev.button.y);
                if (hover_kind == HOVER_CELL && input_mode == INPUT_NONE &&
                    hover_x == floor_press_x && hover_y == floor_press_y) {
                    if (hover_x == map.cx && hover_y == map.cy && (floor_brush_kind == FBRUSH_MOVE || floor_brush_kind == FBRUSH_VISITED)) {
                        map.dir = (map.dir + 3) & 3;
                        needs_redraw = true;
                        floor_press_active = false;
                        floor_longpress_fired = false;
                        g_running = running;
                        return;
                    }
                    int prev_undo_pos = undo_pos;
                    apply_floor_action_at(map.cur_floor, hover_x, hover_y, floor_brush_kind, floor_brush_tile);
                    if (!floor_brush_pinned &&
                        floor_brush_kind != FBRUSH_VISITED &&
                        floor_brush_kind != FBRUSH_MOVE) {
                        reset_floor_brush_to_default();
                    }
                    last_click_modified_floor = (undo_pos != prev_undo_pos);
                    last_click_modified_wall = false;
                }
            }
            floor_press_active = false;
            floor_longpress_fired = false;
            if (wall_press_active && !wall_longpress_fired) {
                update_hover_from_mouse(ev.button.x, ev.button.y);
                if (hover_kind == HOVER_WALL && input_mode == INPUT_NONE &&
                    hover_x == wall_press_x && hover_y == wall_press_y && hover_dir == wall_press_dir) {
                    int prev_undo_pos = undo_pos;
                    if (wall_brush_type != WALL_NONE) {
                        history_push();
                        uint8_t cur_w = get_cell_wall(&map.grid[map.cur_floor][hover_y][hover_x], hover_dir);
                        uint8_t next_w = wall_brush_type;
                        bool cycled_brush = false;
                        if (cur_w == wall_brush_type) {
                            if (wall_brush_type == WALL_DOOR)             { next_w = WALL_SECRET;     cycled_brush = true; }
                            else if (wall_brush_type == WALL_SECRET)      { next_w = WALL_DOOR;       cycled_brush = true; }
                            else if (wall_brush_type == WALL_ONEWAY_POS)  { next_w = WALL_ONEWAY_NEG; cycled_brush = true; }
                            else if (wall_brush_type == WALL_ONEWAY_NEG)  { next_w = WALL_ONEWAY_POS; cycled_brush = true; }
                            else if (wall_brush_type == WALL_BARRED_POS)  { next_w = WALL_BARRED_NEG; cycled_brush = true; }
                            else if (wall_brush_type == WALL_BARRED_NEG)  { next_w = WALL_BARRED_POS; cycled_brush = true; }
                            else if (wall_brush_type == WALL_INVISIBLE)   { next_w = WALL_GRATE;      cycled_brush = true; }
                            else if (wall_brush_type == WALL_GRATE)       { next_w = WALL_INVISIBLE;  cycled_brush = true; }
                            else                                          { next_w = wall_brush_type; }
                        }
                        set_wall_edge(map.cur_floor, hover_x, hover_y, hover_dir, next_w);
                        if (!wall_brush_pinned) {
                            reset_wall_brush_to_default();
                        } else if (cycled_brush) {
                            wall_brush_type = next_w;
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "壁パレットを「%s」に切替しました"
                                                        : "Wall palette cycled to: %s",
                                     get_wall_brush_label(next_w));
                        }
                    } else {
                        toggle_solid_or_clear_wall(map.cur_floor, hover_x, hover_y, hover_dir);
                    }
                    last_click_modified_wall = (undo_pos != prev_undo_pos);
                    last_click_modified_floor = false;
                    needs_redraw = true;
                }
            }
            wall_press_active = false;
            wall_longpress_fired = false;
            g_running = running;
            return;
        } else if (mouse_help_open && ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
            mouse_help_open = false;
            needs_redraw = true;
            g_running = running;
            return;
        } else if (other_menu_open && ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
            close_other_menu();
            g_running = running;
            return;
        } else if (floor_menu_open && ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
            close_floor_menu();
            g_running = running;
            return;
        } else if (wall_menu_open && ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
            close_wall_menu();
            g_running = running;
            return;
        } else if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_LEAVE) {
            clear_hover();
            g_running = running;
            return;
        } else if (input_mode == INPUT_CONFIRM_LOCKED) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    map.cx = confirm_lock_x;
                    map.cy = confirm_lock_y;
                    if (fp_autovisit && !map.grid[map.cur_floor][map.cy][map.cx].visited) {
                        history_push();
                        map.grid[map.cur_floor][map.cy][map.cx].visited = 1;
                    }
                    input_mode = INPUT_NONE;
                    if (has_valid_warp_dest(map.cur_floor, map.cx, map.cy)) {
                        const WarpDest *wd = &map.warps[map.cur_floor][map.cy][map.cx];
                        confirm_warp_x = wd->dest_x;
                        confirm_warp_y = wd->dest_y;
                        input_mode = INPUT_CONFIRM_WARP;
                    } else {
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "鍵付き扉を通過しました" : "Passed locked door");
                    }
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "移動をキャンセルしました" : "Canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_WARP) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    if (confirm_warp_x >= 0 && confirm_warp_x < map.size &&
                        confirm_warp_y >= 0 && confirm_warp_y < map.size) {
                        map.cx = confirm_warp_x;
                        map.cy = confirm_warp_y;
                        if (fp_autovisit && !map.grid[map.cur_floor][map.cy][map.cx].visited) {
                            history_push();
                            map.grid[map.cur_floor][map.cy][map.cx].visited = 1;
                        }
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "ワープしました -> (E%02d, N%02d)"
                                                    : "Warped -> (E%02d, N%02d)",
                                 map.cx, map.cy);
                    }
                    input_mode = INPUT_NONE;
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ワープをキャンセルしました" : "Warp canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_TP) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    input_mode = INPUT_NONE;
                    tp_mode = false;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "転送先へ移動しました (B%dF E%02d, N%02d)"
                                                : "Moved to target (B%dF E%02d, N%02d)",
                             map.cur_floor + 1, map.cx, map.cy);
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "移動確認をキャンセルしました" : "Move confirmation canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_RESET) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_UP) {
                    reset_menu_sel = (reset_menu_sel + 5) % 6;
                } else if (k == SDLK_DOWN) {
                    reset_menu_sel = (reset_menu_sel + 1) % 6;
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    if (reset_menu_sel == 0) {
                        input_mode = INPUT_CONFIRM_RESET_CUR_MAP;
                    } else if (reset_menu_sel == 1) {
                        input_mode = INPUT_CONFIRM_RESET_CUR_VISITED;
                    } else if (reset_menu_sel == 2) {
                        input_mode = INPUT_CONFIRM_RESET_MAP;
                    } else if (reset_menu_sel == 3) {
                        input_mode = INPUT_CONFIRM_RESET_VISITED;
                    } else if (reset_menu_sel == 4) {
                        input_mode = INPUT_CONFIRM_RESET_LAYOUT;
                    } else {
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "初期化をキャンセルしました" : "Reset canceled");
                        input_mode = INPUT_NONE;
                    }
                } else if (k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "初期化をキャンセルしました" : "Reset canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_RESET_CUR_MAP) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    int f = map.cur_floor;
                    history_push();
                    memset(map.grid[f], 0, sizeof(map.grid[f]));
                    memset(map.warps[f], 0, sizeof(map.warps[f]));
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "B%dF のマップ情報を削除しました" : "Cleared map on B%dF",
                             f + 1);
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "初期化をキャンセルしました" : "Reset canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_RESET_CUR_VISITED) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    int f = map.cur_floor;
                    history_push();
                    for (int yy = 0; yy < MAX_SIZE; yy++) {
                        for (int xx = 0; xx < MAX_SIZE; xx++) {
                            map.grid[f][yy][xx].visited = 0;
                        }
                    }
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "B%dF の踏破済み情報を削除しました" : "Cleared visited on B%dF",
                             f + 1);
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "初期化をキャンセルしました" : "Reset canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_RESET_MAP) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    int keep_sz = map.size;
                    char keep_name[DUNGEON_NAME_LEN];
                    snprintf(keep_name, sizeof(keep_name), "%s", map.dungeon_name);
                    history_push();
                    init_map(keep_sz);
                    snprintf(map.dungeon_name, DUNGEON_NAME_LEN, "%s", keep_name);
                    sync_active_dungeon_header();
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "全階層のマップ情報を削除しました" : "Cleared all floors map");
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "初期化をキャンセルしました" : "Reset canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_RESET_VISITED) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    history_push();
                    for (int fl = 0; fl < MAX_FLOORS; fl++) {
                        for (int yy = 0; yy < MAX_SIZE; yy++) {
                            for (int xx = 0; xx < MAX_SIZE; xx++) {
                                map.grid[fl][yy][xx].visited = 0;
                            }
                        }
                    }
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "全階層の踏破色を消去しました" : "Cleared all visited colors");
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "初期化をキャンセルしました" : "Reset canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_DELETE_DUNGEON) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    int del_idx = confirm_del_dungeon_idx;
                    if (del_idx >= 0 && del_idx < dungeon_count && dungeon_count > 1) {
                        save_map(current_file);
                        int order[MAX_DUNGEONS];
                        int new_cnt = 0;
                        for (int i = 0; i < dungeon_count; i++) {
                            if (i != del_idx) order[new_cnt++] = i;
                        }
                        int next_act = active_dungeon_idx;
                        if (del_idx < active_dungeon_idx) next_act--;
                        if (next_act >= new_cnt) next_act = new_cnt - 1;
                        if (next_act < 0) next_act = 0;

                        if (rewrite_multi_dungeon_file(current_file, current_file, new_cnt,
                                                       order, next_act, -1, NULL)) {
                            scan_file_dungeon_headers(current_file, dungeon_headers, MAX_DUNGEONS, &active_dungeon_idx);
                            dungeon_count = new_cnt;
                            active_dungeon_idx = next_act;
                            load_single_dungeon_from_file(current_file, active_dungeon_idx, &map);
                            sync_active_dungeon_header();
                            history_clear();
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "ダンジョン #%d を削除しました" : "Deleted dungeon #%d",
                                     del_idx + 1);
                        }
                    }
                    input_mode = INPUT_NONE;
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ダンジョン削除をキャンセルしました" : "Dungeon deletion canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_DELETE_FILE) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    if (remove(confirm_del_file_path) == 0) {
#ifdef __EMSCRIPTEN__
                        EM_ASM({
                            if (typeof FS !== 'undefined' && FS.syncfs) {
                                FS.syncfs(false, function(err) { if (err) console.error('IDBFS delete sync error:', err); });
                            }
                        });
#endif
                        if (strcmp(current_file, confirm_del_file_path) == 0) {
                            map_dirty = true;
                            saved_undo_pos = -1;
                        }
                        scan_saved_files();
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "ファイルを削除しました: %s" : "Deleted file: %s",
                                 confirm_del_file_disp);
                        if (file_list_count > 0) {
                            snprintf(input_buf, sizeof(input_buf), "%s", file_list[file_list_sel].base_name);
                            input_mode = INPUT_LOAD_AS;
#ifndef __EMSCRIPTEN__
                            SDL_StartTextInput();
#endif
                        } else {
                            input_buf[0] = '\0';
                            input_mode = INPUT_NONE;
                        }
                    } else {
                        input_mode = INPUT_LOAD_AS;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "ファイル削除に失敗しました: %s" : "Delete failed: %s",
                                 confirm_del_file_disp);
#ifndef __EMSCRIPTEN__
                        SDL_StartTextInput();
#endif
                    }
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_LOAD_AS;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ファイル削除をキャンセルしました" : "File deletion canceled");
#ifndef __EMSCRIPTEN__
                    SDL_StartTextInput();
#endif
                }
            }
        } else if (input_mode == INPUT_CONFIRM_RESET_LAYOUT) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    floor_palette_open = false;
                    save_layout_config();
                    wall_palette_open = false;
                    save_layout_config();
                    move_pad_open = false;
                    save_layout_config();
                    view3d_float_open = false;
                    save_layout_config();
                    map2d_float_open = false;
                    info_float_open = false;
                    info_menu_open = false;
                    info_panel_hidden_mask = 0;
                    save_layout_config();
                    floor_pal_ghost = false;
                    wall_pal_ghost = false;
                    move_pad_ghost = false;
                    info_float_ghost = false;
                    floor_pal_x = 40;  floor_pal_y = 60;  floor_pal_scale = 1.0f;  floor_pal_hidden_mask = 0;
                    wall_pal_x  = 300; wall_pal_y  = 60;  wall_pal_scale  = 1.0f;  wall_pal_hidden_mask  = 0;
                    move_pad_x  = 560; move_pad_y  = 60;
                    map2d_float_x  = 40;  map2d_float_y  = 60;  map2d_float_w  = 420; map2d_float_h  = 444;
                    view3d_float_x = 480; view3d_float_y = 80;  view3d_float_w = 440; view3d_float_h = 340;
                    info_float_x   = 500; info_float_y   = 60;  info_float_w   = 280; info_float_h   = 420;
                    save_layout_config();
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg), "%s",
                             ui_lang == LANG_JA ? "レイアウトを初期状態に戻しました" : "UI layout reset to default");
                    needs_redraw = true;
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg), "%s",
                             ui_lang == LANG_JA ? "レイアウト初期化をキャンセルしました" : "Layout reset canceled");
                }
            }
        } else if (input_mode == INPUT_CONFIRM_QUIT) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (k == SDLK_y) {
                    running = false;
                } else if (k == SDLK_n || k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "終了をキャンセルしました" : "Quit canceled");
                }
            }
        } else if (input_mode == INPUT_DUNGEON_MENU) {
            if (ev.type == SDL_TEXTINPUT) {
                if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
                    composition_buf[0] = '\0';
                    if (strlen(input_buf) + strlen(ev.text.text) < sizeof(input_buf) - 1) {
                        strcat(input_buf, ev.text.text);
                    }
                }
            } else if (ev.type == SDL_TEXTEDITING) {
                if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
                    snprintf(composition_buf, MEMO_LEN, "%.127s", ev.edit.text);
                }
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (composition_buf[0] != '\0') return;

#ifdef __EMSCRIPTEN__
                int main_cnt = 5;
#else
                int main_cnt = 7;
#endif
                int list_cnt = 0;
                if (dmenu_stage == DMENU_MAIN) list_cnt = main_cnt;
                else if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) list_cnt = file_list_count;
                else if (dmenu_stage == DMENU_REORDER_SRC) list_cnt = dungeon_count - dmenu_reorder_step;
                else list_cnt = dungeon_count;

                if (list_cnt > 0 && (k == SDLK_UP || k == SDLK_DOWN)) {
                    if (k == SDLK_UP) dmenu_sel = (dmenu_sel - 1 + list_cnt) % list_cnt;
                    else              dmenu_sel = (dmenu_sel + 1) % list_cnt;
                    if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
                        snprintf(input_buf, sizeof(input_buf), "%s", file_list[dmenu_sel].base_name);
                    }
                } else if (k == SDLK_BACKSPACE &&
                           (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE)) {
                    utf8_pop_back(input_buf);
                } else if (k == SDLK_ESCAPE) {
                    if (dmenu_stage == DMENU_REORDER_SRC && dmenu_reorder_step > 0) {
                        dmenu_reorder_step--;
                        int prev_orig = dmenu_reorder_list[dmenu_reorder_step];
                        dmenu_reorder_used[prev_orig] = false;
                        dmenu_sel = 0;
                    } else if (dmenu_stage != DMENU_MAIN) {
                        dmenu_stage = DMENU_MAIN;
                        dmenu_sel = 0;
                        SDL_StopTextInput();
                    } else {
                        input_mode = INPUT_NONE;
                        SDL_StopTextInput();
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "キャンセルしました" : "Canceled");
                    }
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    if (dmenu_stage == DMENU_MAIN) {
                        if (dmenu_sel == 0) {
                            /* 別のダンジョンに切り替え */
                            sync_active_dungeon_header();
                            dmenu_stage = DMENU_SWITCH;
                            dmenu_sel = active_dungeon_idx;
                        } else if (dmenu_sel == 1) {
                            /* ダンジョン名変更 */
                            snprintf(input_buf, DUNGEON_NAME_LEN, "%.127s", map.dungeon_name);
                            composition_buf[0] = '\0';
                            input_mode = INPUT_DUNGEON_NAME;
#ifdef __EMSCRIPTEN__
                            web_open_text_input(ui_lang == LANG_JA ? "ダンジョン名:" : "Dungeon Name:", map.dungeon_name);
#else
                            SDL_StartTextInput();
#endif
                        } else if (dmenu_sel == 2) {
                            /* 新規ダンジョン追加 (最大20) */
                            if (dungeon_count >= MAX_DUNGEONS) {
                                input_mode = INPUT_NONE;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "ダンジョンは最大20個までです"
                                                            : "Maximum 20 dungeons per file");
                            } else {
                                save_map(current_file);
                                int new_idx = dungeon_count;
                                int order[MAX_DUNGEONS];
                                for (int i = 0; i < dungeon_count; i++) order[i] = i;
                                order[new_idx] = -1;

                                MapData *new_m = (MapData *)calloc(1, sizeof(MapData));
                                if (new_m) {
                                    snprintf(new_m->dungeon_name, DUNGEON_NAME_LEN, "Dungeon %d", new_idx + 1);
                                    new_m->size = 20;
                                    new_m->dir = DIR_N;

                                    if (rewrite_multi_dungeon_file(current_file, current_file,
                                                                   dungeon_count + 1, order,
                                                                   new_idx, -1, new_m)) {
                                        dungeon_count++;
                                        active_dungeon_idx = new_idx;
                                        map = *new_m;
                                        sync_active_dungeon_header();
                                        history_clear();
                                        snprintf(status_msg, sizeof(status_msg),
                                                 ui_lang == LANG_JA ? "新規ダンジョンを追加しました (#%d/%d)"
                                                                    : "Added new dungeon (#%d/%d)",
                                                 active_dungeon_idx + 1, dungeon_count);
                                    } else {
                                        snprintf(status_msg, sizeof(status_msg),
                                                 ui_lang == LANG_JA ? "新規ダンジョン追加に失敗しました"
                                                                    : "Failed to add dungeon");
                                    }
                                    free(new_m);
                                }
                                input_mode = INPUT_NONE;
                            }
                        } else if (dmenu_sel == 3) {
                            /* ダンジョン削除 */
                            if (dungeon_count <= 1) {
                                input_mode = INPUT_NONE;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "最後の1ダンジョンは削除できません"
                                                            : "Cannot delete the last dungeon");
                            } else {
                                sync_active_dungeon_header();
                                dmenu_stage = DMENU_DELETE;
                                dmenu_sel = active_dungeon_idx;
                            }
                        } else if (dmenu_sel == 4) {
                            /* ダンジョンの順番を入れ替える (1〜最後まで順番に選択) */
                            if (dungeon_count <= 1) {
                                input_mode = INPUT_NONE;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "入れ替える他のダンジョンがありません"
                                                            : "Only 1 dungeon in file");
                            } else {
                                sync_active_dungeon_header();
                                dmenu_reorder_step = 0;
                                for (int i = 0; i < MAX_DUNGEONS; i++) {
                                    dmenu_reorder_list[i] = i;
                                    dmenu_reorder_used[i] = false;
                                }
                                dmenu_stage = DMENU_REORDER_SRC;
                                dmenu_sel = 0;
                            }
                        } else if (dmenu_sel == 5) {
                            /* ダンジョンをコピー (ローカル版のみ) */
                            sync_active_dungeon_header();
                            dmenu_stage = DMENU_COPY_SRC;
                            dmenu_sel = active_dungeon_idx;
                        } else if (dmenu_sel == 6) {
                            /* ダンジョンを移動 (ローカル版のみ) */
                            if (dungeon_count <= 1) {
                                input_mode = INPUT_NONE;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "最後の1ダンジョンは移動できません"
                                                            : "Cannot move the last dungeon");
                            } else {
                                sync_active_dungeon_header();
                                dmenu_stage = DMENU_MOVE_SRC;
                                dmenu_sel = active_dungeon_idx;
                            }
                        }
                    } else if (dmenu_stage == DMENU_SWITCH) {
                        int target = dmenu_sel;
                        if (target != active_dungeon_idx) {
                            save_map(current_file);
                            if (load_single_dungeon_from_file(current_file, target, &map)) {
                                active_dungeon_idx = target;
                                sync_active_dungeon_header();
                                history_clear();
                                int order[MAX_DUNGEONS];
                                for (int i = 0; i < dungeon_count; i++) order[i] = i;
                                rewrite_multi_dungeon_file(current_file, current_file, dungeon_count,
                                                           order, active_dungeon_idx, -1, NULL);
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "切替: #%d %s" : "Switched: #%d %s",
                                         active_dungeon_idx + 1, map.dungeon_name);
                            }
                        }
                        input_mode = INPUT_NONE;
                    } else if (dmenu_stage == DMENU_DELETE) {
                        confirm_del_dungeon_idx = dmenu_sel;
                        input_mode = INPUT_CONFIRM_DELETE_DUNGEON;
                    } else if (dmenu_stage == DMENU_REORDER_SRC) {
                        int picked_orig = -1;
                        int rem_idx = 0;
                        for (int i = 0; i < dungeon_count; i++) {
                            if (dmenu_reorder_used[i]) continue;
                            if (rem_idx == dmenu_sel) {
                                picked_orig = i;
                                break;
                            }
                            rem_idx++;
                        }
                        if (picked_orig >= 0) {
                            dmenu_reorder_list[dmenu_reorder_step] = picked_orig;
                            dmenu_reorder_used[picked_orig] = true;
                            dmenu_reorder_step++;
                            dmenu_sel = 0;

                            if (dmenu_reorder_step >= dungeon_count) {
                                save_map(current_file);
                                int next_act = 0;
                                for (int i = 0; i < dungeon_count; i++) {
                                    if (dmenu_reorder_list[i] == active_dungeon_idx) {
                                        next_act = i;
                                        break;
                                    }
                                }
                                if (rewrite_multi_dungeon_file(current_file, current_file, dungeon_count,
                                                               dmenu_reorder_list, next_act, -1, NULL)) {
                                    scan_file_dungeon_headers(current_file, dungeon_headers, MAX_DUNGEONS, &active_dungeon_idx);
                                    active_dungeon_idx = next_act;
                                    sync_active_dungeon_header();
                                    snprintf(status_msg, sizeof(status_msg),
                                             ui_lang == LANG_JA ? "ダンジョンの並び順を更新しました"
                                                                : "Updated dungeon order");
                                }
                                input_mode = INPUT_NONE;
                            }
                        }
                    } else if (dmenu_stage == DMENU_COPY_SRC || dmenu_stage == DMENU_MOVE_SRC) {
                        dmenu_src_idx = dmenu_sel;
                        scan_saved_files();
                        input_buf[0] = '\0';
                        if (file_list_count > 0) {
                            snprintf(input_buf, sizeof(input_buf), "%s", file_list[0].base_name);
                        }
                        composition_buf[0] = '\0';
                        dmenu_stage = (dmenu_stage == DMENU_COPY_SRC) ? DMENU_COPY_DST_FILE : DMENU_MOVE_DST_FILE;
                        dmenu_sel = 0;
                        SDL_StartTextInput();
                    } else if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
                        bool is_move = (dmenu_stage == DMENU_MOVE_DST_FILE);
                        if (input_buf[0] != '\0') {
                            normalize_filepath(input_buf, dmenu_target_file, sizeof(dmenu_target_file));
                            save_map(current_file);

                            if (is_move && strcmp(current_file, dmenu_target_file) == 0) {
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "エラー: 同じファイルへは移動できません"
                                                            : "Error: Cannot move to same file");
                            } else {
                                DungeonHeader dst_hdrs[MAX_DUNGEONS];
                                int dst_act = 0;
                                int dst_cnt = scan_file_dungeon_headers(dmenu_target_file, dst_hdrs, MAX_DUNGEONS, &dst_act);
                                if (dst_cnt >= MAX_DUNGEONS) {
                                    snprintf(status_msg, sizeof(status_msg),
                                             ui_lang == LANG_JA ? "エラー: 転送先ファイルが上限(20)に達しています"
                                                                : "Error: Target file already has 20 dungeons");
                                } else {
                                    MapData *tmp_map = (MapData *)calloc(1, sizeof(MapData));
                                    if (tmp_map && load_single_dungeon_from_file(current_file, dmenu_src_idx, tmp_map)) {
                                        int dst_order[MAX_DUNGEONS];
                                        for (int i = 0; i < dst_cnt; i++) dst_order[i] = i;
                                        dst_order[dst_cnt] = -1;

                                        bool ok = rewrite_multi_dungeon_file(
                                            dmenu_target_file, dmenu_target_file,
                                            dst_cnt + 1, dst_order,
                                            (dst_cnt == 0) ? 0 : dst_act,
                                            -1, tmp_map);

                                        if (ok && is_move) {
                                            int src_order[MAX_DUNGEONS];
                                            int new_src_cnt = 0;
                                            for (int i = 0; i < dungeon_count; i++) {
                                                if (i != dmenu_src_idx) src_order[new_src_cnt++] = i;
                                            }
                                            int next_act = active_dungeon_idx;
                                            if (dmenu_src_idx < active_dungeon_idx) next_act--;
                                            if (next_act >= new_src_cnt) next_act = new_src_cnt - 1;
                                            if (next_act < 0) next_act = 0;

                                            rewrite_multi_dungeon_file(current_file, current_file, new_src_cnt,
                                                                       src_order, next_act, -1, NULL);
                                            scan_file_dungeon_headers(current_file, dungeon_headers, MAX_DUNGEONS, &active_dungeon_idx);
                                            dungeon_count = new_src_cnt;
                                            active_dungeon_idx = next_act;
                                            load_single_dungeon_from_file(current_file, active_dungeon_idx, &map);
                                            sync_active_dungeon_header();
                                            history_clear();
                                        }

                                        char dst_disp[128];
                                        extract_display_name(dmenu_target_file, dst_disp, sizeof(dst_disp));
                                        if (ok) {
                                            snprintf(status_msg, sizeof(status_msg),
                                                     is_move
                                                         ? (ui_lang == LANG_JA ? "ダンジョンを %s へ移動しました" : "Moved dungeon to %s")
                                                         : (ui_lang == LANG_JA ? "ダンジョンを %s へコピーしました" : "Copied dungeon to %s"),
                                                     dst_disp);
                                        } else {
                                            snprintf(status_msg, sizeof(status_msg),
                                                     ui_lang == LANG_JA ? "ファイル書き込みに失敗しました" : "Write failed");
                                        }
                                    }
                                    free(tmp_map);
                                }
                            }
                        }
                        input_mode = INPUT_NONE;
                        SDL_StopTextInput();
                    }
                }
            }
        } else if (input_mode == INPUT_SELECT_SIZE) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                int cnt = (size_menu_stage == 0) ? 4 : 5;
                if (k == SDLK_UP) {
                    size_menu_sel = (size_menu_sel + cnt - 1) % cnt;
                } else if (k == SDLK_DOWN) {
                    size_menu_sel = (size_menu_sel + 1) % cnt;
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    const int sizes[3] = { 16, 20, 24 };
                    if (size_menu_sel >= 0 && size_menu_sel < 3) {
                        set_map_size(sizes[size_menu_sel]);
                    }
                    size_menu_stage = 0;
                    input_mode = INPUT_NONE;
                    needs_redraw = true;
                } else if (k == SDLK_ESCAPE) {
                    if (false) {
                        input_mode = INPUT_NONE;
                    }
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "サイズ変更をキャンセルしました" : "Size change canceled");
                }
            }
        } else if (input_mode != INPUT_NONE) {
            if (ev.type == SDL_TEXTINPUT) {
                composition_buf[0] = '\0';
                size_t max_len = (input_mode == INPUT_MEMO) ? MEMO_LEN - 1 :
                                 (input_mode == INPUT_DUNGEON_NAME) ? DUNGEON_NAME_LEN - 1 :
                                 sizeof(input_buf) - 1;
                if (strlen(input_buf) + strlen(ev.text.text) < max_len) {
                    strcat(input_buf, ev.text.text);
                }
            } else if (ev.type == SDL_TEXTEDITING) {
                snprintf(composition_buf, MEMO_LEN, "%.127s", ev.edit.text);
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (composition_buf[0] != '\0') return;

                if (input_mode == INPUT_LOAD_AS) {
                    if (file_list_count > 0 && (k == SDLK_UP || k == SDLK_DOWN)) {
                        if (k == SDLK_UP) {
                            file_list_sel = (file_list_sel - 1 + file_list_count) % file_list_count;
                        } else {
                            file_list_sel = (file_list_sel + 1) % file_list_count;
                        }
                        snprintf(input_buf, sizeof(input_buf), "%s", file_list[file_list_sel].base_name);
                        return;
                    } else if (file_list_count > 0 && k == SDLK_DELETE) {
                        snprintf(confirm_del_file_disp, sizeof(confirm_del_file_disp), "%s", file_list[file_list_sel].base_name);
                        normalize_filepath(confirm_del_file_disp, confirm_del_file_path, sizeof(confirm_del_file_path));
                        input_mode = INPUT_CONFIRM_DELETE_FILE;
                        SDL_StopTextInput();
                        return;
                    } else if (file_list_count > 0 && k == SDLK_F2) {
                        snprintf(rename_src_disp, sizeof(rename_src_disp), "%s", file_list[file_list_sel].base_name);
                        normalize_filepath(rename_src_disp, rename_src_path, sizeof(rename_src_path));
                        snprintf(input_buf, sizeof(input_buf), "%s", rename_src_disp);
                        composition_buf[0] = '\0';
                        input_mode = INPUT_RENAME_FILE;
#ifdef __EMSCRIPTEN__
                        web_open_text_input(ui_lang == LANG_JA ? "ファイル名変更:" : "Rename file:", input_buf);
#else
                        SDL_StartTextInput();
#endif
                        return;
                    }
#ifdef __EMSCRIPTEN__
                    else if (k == SDLK_TAB) {
                        web_open_text_input(ui_lang == LANG_JA ? "読込ファイル名:" : "Load file:", input_buf);
                        return;
                    }
#endif
                }

                if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    if (input_mode == INPUT_MEMO) {
                        Cell *c = &map.grid[map.cur_floor][map.cy][map.cx];
                        if (strcmp(c->memo, input_buf) != 0) {
                            history_push();
                            snprintf(c->memo, MEMO_LEN, "%.127s", input_buf);
                        }
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "メモを更新しました" : "Memo updated");
                    } else if (input_mode == INPUT_DUNGEON_NAME) {
                        if (input_buf[0] != '\0' && strcmp(map.dungeon_name, input_buf) != 0) {
                            history_push();
                            snprintf(map.dungeon_name, DUNGEON_NAME_LEN, "%.127s", input_buf);
                            sync_active_dungeon_header();
                        }
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "ダンジョン名を更新しました" : "Dungeon name updated");
                    } else if (input_mode == INPUT_SAVE_AS) {
                        if (input_buf[0] != '\0') {
                            normalize_filepath(input_buf, current_file, sizeof(current_file));
                            save_map(current_file);
                        }
                    } else if (input_mode == INPUT_LOAD_AS) {
                        if (input_buf[0] != '\0') {
                            normalize_filepath(input_buf, current_file, sizeof(current_file));
                            load_map(current_file);
                        }
                    } else if (input_mode == INPUT_RENAME_FILE) {
                        perform_file_rename(input_buf);
                        return;
                    }
#ifndef __EMSCRIPTEN__
                    else if (input_mode == INPUT_CHANGE_DIR) {
                        char expanded[512];
                        expand_dir_path(input_buf, expanded, sizeof(expanded));
                        if (strcmp(expanded, ".") == 0) {
                            custom_save_dir[0] = '\0';
                            save_dir_config();
                            normalize_filepath(DEFAULT_FILENAME, current_file, sizeof(current_file));
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "フォルダをデフォルト (.) に戻しました"
                                                        : "Folder reset to default (.)");
                        } else if (is_valid_directory(expanded)) {
                            snprintf(custom_save_dir, sizeof(custom_save_dir), "%s", expanded);
                            save_dir_config();
                            normalize_filepath(DEFAULT_FILENAME, current_file, sizeof(current_file));
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "フォルダ変更: %s" : "Folder set: %s",
                                     custom_save_dir);
                        } else {
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "エラー: フォルダが存在しません (%s)"
                                                        : "Error: Directory not found (%s)",
                                     expanded);
                        }
                    }
#endif
                    input_mode = INPUT_NONE;
                    SDL_StopTextInput();
                } else if (k == SDLK_ESCAPE) {
                    if (input_mode == INPUT_RENAME_FILE) {
                        input_mode = INPUT_LOAD_AS;
                        snprintf(input_buf, sizeof(input_buf), "%s", rename_src_disp);
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "ファイル名変更をキャンセルしました" : "Rename canceled");
                    } else {
                        input_mode = INPUT_NONE;
                        SDL_StopTextInput();
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "キャンセルしました" : "Canceled");
                    }
                } else if (k == SDLK_BACKSPACE) {
                    utf8_pop_back(input_buf);
                }
            }
#ifdef __EMSCRIPTEN__
        } else if (header_adjust_mode) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                if (is_modifier_key(k)) return;
                if (k == SDLK_UP) {
                    header_top_pad -= 4;
                    if (header_top_pad < -60) header_top_pad = -60;
                    apply_web_header_pad();
                    save_web_prefs();
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ヘッダー上余白: %dpx (↑↓:調整 / 0:リセット / Enter,Esc,h:完了)"
                                                : "Header top pad: %dpx (Up/Dn:Adj / 0:Reset / Enter,Esc,h:Done)",
                             header_top_pad);
                } else if (k == SDLK_DOWN) {
                    header_top_pad += 4;
                    if (header_top_pad > 160) header_top_pad = 160;
                    apply_web_header_pad();
                    save_web_prefs();
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ヘッダー上余白: %dpx (↑↓:調整 / 0:リセット / Enter,Esc,h:完了)"
                                                : "Header top pad: %dpx (Up/Dn:Adj / 0:Reset / Enter,Esc,h:Done)",
                             header_top_pad);
                } else if (k == SDLK_0 || k == SDLK_KP_0 || k == SDLK_r) {
                    header_top_pad = 0;
                    apply_web_header_pad();
                    save_web_prefs();
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ヘッダー上余白をリセットしました (0px)"
                                                : "Header top pad reset (0px)");
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_ESCAPE || k == SDLK_h) {
                    header_adjust_mode = false;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ヘッダー上余白を確定しました (%dpx)"
                                                : "Header top pad saved (%dpx)",
                             header_top_pad);
                }
            }
#endif
        } else if (clip_mode != CLIP_NONE) {
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                Uint16 mod = ev.key.keysym.mod;
                bool shift = (mod & KMOD_SHIFT) != 0;
                bool ctrl = (mod & KMOD_CTRL) != 0;
                int sz = map.size;

                if (is_modifier_key(k)) return;

                if (k == SDLK_UP) {
                    map.cy = (map.cy + 1) % sz;
                } else if (k == SDLK_DOWN) {
                    map.cy = (map.cy - 1 + sz) % sz;
                } else if (k == SDLK_LEFT) {
                    map.cx = (map.cx - 1 + sz) % sz;
                } else if (k == SDLK_RIGHT) {
                    map.cx = (map.cx + 1) % sz;
                } else if (clip_mode == CLIP_SELECT) {
                    if (k == SDLK_COMMA || k == SDLK_LESS || k == SDLK_PAGEUP || k == SDLK_RIGHTBRACKET) {
                        if (map.cur_floor > 0) {
                            map.cur_floor--;
                            clip_orig_f = map.cur_floor;
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "階層移動: B%dF (範囲選択中)" : "Floor: B%dF (Selecting)",
                                     map.cur_floor + 1);
                        }
                    } else if (k == SDLK_PERIOD || k == SDLK_GREATER || k == SDLK_PAGEDOWN || k == SDLK_LEFTBRACKET) {
                        if (map.cur_floor + 1 < MAX_FLOORS) {
                            map.cur_floor++;
                            clip_orig_f = map.cur_floor;
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "階層移動: B%dF (範囲選択中)" : "Floor: B%dF (Selecting)",
                                     map.cur_floor + 1);
                        }
                    } else if (ctrl && (k == SDLK_c || k == SDLK_x)) {
                        clip_is_cut = (k == SDLK_x);
                        capture_clip_rect(map.cur_floor, clip_x1, clip_y1, map.cx, map.cy);
                        map.cx = clip_x1;
                        map.cy = clip_y1;
                        clip_mode = CLIP_PASTE;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "%s (%dx%d): 矢印で位置 / l,r:90度回転 / Enter:貼付 / Esc:取消"
                                                    : "%s (%dx%d): Arrows:Move / l,r:Rotate / Enter:Paste / Esc:Cancel",
                                 clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"),
                                 clip_w, clip_h);
                    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                        if (clip_select_waiting_first) {
                            clip_x1 = map.cx;
                            clip_y1 = map.cy;
                            clip_select_waiting_first = false;
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "%s範囲選択: 矢印で終点移動 / Enter:確定 / Esc:取消"
                                                        : "%s select: Arrows to resize / Enter:OK / Esc:Cancel",
                                     clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"));
                            return;
                        }
                        capture_clip_rect(map.cur_floor, clip_x1, clip_y1, map.cx, map.cy);
                        map.cx = clip_x1;
                        map.cy = clip_y1;
                        clip_mode = CLIP_PASTE;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "%s (%dx%d): 矢印で位置 / l,r:90度回転 / Enter:貼付 / Esc:取消"
                                                    : "%s (%dx%d): Arrows:Move / l,r:Rotate / Enter:Paste / Esc:Cancel",
                                 clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"),
                                 clip_w, clip_h);
                    } else if (k == SDLK_ESCAPE) {
                        clip_mode = CLIP_NONE;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "範囲選択をキャンセルしました" : "Selection canceled");
                    }
                } else if (clip_mode == CLIP_PASTE) {
                    if (k == SDLK_COMMA || k == SDLK_LESS || k == SDLK_PAGEUP || k == SDLK_RIGHTBRACKET) {
                        if (map.cur_floor > 0) map.cur_floor--;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "階層移動: B%dF (貼付待ち)" : "Floor: B%dF (Paste ready)",
                                 map.cur_floor + 1);
                    } else if (k == SDLK_PERIOD || k == SDLK_GREATER || k == SDLK_PAGEDOWN || k == SDLK_LEFTBRACKET) {
                        if (map.cur_floor + 1 < MAX_FLOORS) map.cur_floor++;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "階層移動: B%dF (貼付待ち)" : "Floor: B%dF (Paste ready)",
                                 map.cur_floor + 1);
                    } else if (!shift && !ctrl && k == SDLK_r) {
                        clip_rot = (clip_rot + 1) % 4;
                        int rw = 0, rh = 0;
                        get_clip_rotated_dims(&rw, &rh);
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "時計回り90度回転 (%dx%d) / Enter:貼付 / Esc:取消"
                                                    : "Rotated CW 90 deg (%dx%d) / Enter:Paste / Esc:Cancel",
                                 rw, rh);
                    } else if (!shift && !ctrl && k == SDLK_l) {
                        clip_rot = (clip_rot + 3) % 4;
                        int rw = 0, rh = 0;
                        get_clip_rotated_dims(&rw, &rh);
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "反時計回り90度回転 (%dx%d) / Enter:貼付 / Esc:取消"
                                                    : "Rotated CCW 90 deg (%dx%d) / Enter:Paste / Esc:Cancel",
                                 rw, rh);
                    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                        int rw = 0, rh = 0;
                        get_clip_rotated_dims(&rw, &rh);
                        apply_clip_paste(map.cur_floor, map.cx, map.cy);
                        clip_mode = CLIP_NONE;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "%s貼り付け完了 (%dx%d)" : "%s pasted (%dx%d)",
                                 clip_is_cut ? (ui_lang == LANG_JA ? "移動" : "Move") : (ui_lang == LANG_JA ? "複製" : "Copy"),
                                 rw, rh);
                    } else if (k == SDLK_ESCAPE) {
                        clip_mode = CLIP_NONE;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "貼り付けをキャンセルしました" : "Paste canceled");
                    }
                }
            }
        } else if (warp_select_mode) {
            /* ワープ先座標選択モード (同一階層限定・俯瞰操作系・階層移動ロック) */
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                Uint16 mod = ev.key.keysym.mod;
                bool shift = (mod & KMOD_SHIFT) != 0;
                int sz = map.size;

                if (is_modifier_key(k)) return;

                if (k == SDLK_UP) {
                    map.cy = (map.cy + 1) % sz;
                } else if (k == SDLK_DOWN) {
                    map.cy = (map.cy - 1 + sz) % sz;
                } else if (k == SDLK_LEFT) {
                    map.cx = (map.cx - 1 + sz) % sz;
                } else if (k == SDLK_RIGHT) {
                    map.cx = (map.cx + 1) % sz;
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    int dest_x = map.cx;
                    int dest_y = map.cy;
                    map.cx = warp_orig_x;
                    map.cy = warp_orig_y;
                    history_push();
                    map.grid[map.cur_floor][warp_orig_y][warp_orig_x].tile = TILE_WARP;
                    map.warps[map.cur_floor][warp_orig_y][warp_orig_x].active = 1;
                    map.warps[map.cur_floor][warp_orig_y][warp_orig_x].dest_x = (uint8_t)dest_x;
                    map.warps[map.cur_floor][warp_orig_y][warp_orig_x].dest_y = (uint8_t)dest_y;
                    warp_select_mode = false;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ワープ設定: (E%02d, N%02d) -> (E%02d, N%02d)"
                                                : "Warp set: (E%02d, N%02d) -> (E%02d, N%02d)",
                             warp_orig_x, warp_orig_y, dest_x, dest_y);
                } else if (!shift && (k == SDLK_ESCAPE || k == SDLK_w)) {
                    map.cx = warp_orig_x;
                    map.cy = warp_orig_y;
                    warp_select_mode = false;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "ワープ設定をキャンセルしました" : "Warp setup canceled");
                }
            }
        } else if (tp_mode) {
            /* テレポーテーション計測モード (編集系キーはロック) */
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode k = ev.key.keysym.sym;
                Uint16 mod = ev.key.keysym.mod;
                bool shift = (mod & KMOD_SHIFT) != 0;
                int sz = map.size;

                if (is_modifier_key(k)) return;

                if (k == SDLK_COMMA || k == SDLK_LESS || k == SDLK_PAGEUP) {
                    if (map.cur_floor > 0) map.cur_floor--;
                } else if (k == SDLK_PERIOD || k == SDLK_GREATER || k == SDLK_PAGEDOWN) {
                    if (map.cur_floor + 1 < MAX_FLOORS) map.cur_floor++;
                } else if (k == SDLK_UP) {
                    map.cy = (map.cy + 1) % sz;
                } else if (k == SDLK_DOWN) {
                    map.cy = (map.cy - 1 + sz) % sz;
                } else if (k == SDLK_LEFT) {
                    map.cx = (map.cx - 1 + sz) % sz;
                } else if (k == SDLK_RIGHT) {
                    map.cx = (map.cx + 1) % sz;
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    input_mode = INPUT_CONFIRM_TP;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "転送先 (B%dF E%02d, N%02d) へ移動しますか？ (y/n)"
                                                : "Move to (B%dF E%02d, N%02d)? (y/n)",
                             map.cur_floor + 1, map.cx, map.cy);
                } else if (!shift && (k == SDLK_ESCAPE || k == SDLK_t)) {
                    map.cur_floor = tp_orig_f;
                    map.cx = tp_orig_x;
                    map.cy = tp_orig_y;
                    tp_mode = false;
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "テレポート計測をキャンセルしました" : "Teleport canceled");
                }
            }
        } else if (ev.type == SDL_TEXTINPUT) {
            /* Android等の環境で SDL_KEYDOWN のキーコードが不定になり TEXTINPUT のみ送出される場合への対応 */
            if (composition_buf[0] == '\0') {
                Uint32 now = SDL_GetTicks();
                if (now - last_turn_key_tick > 120) {
                    const char *t = ev.text.text;
                    if (strcmp(t, "/") == 0) {
                        handle_slash_strafe_or_turn(-1);
                    } else if (strcmp(t, "\\") == 0 || strcmp(t, "\xC2\xA5") == 0) {
                        handle_slash_strafe_or_turn(1);
                    }
                }
            }
        } else if (ev.type == SDL_KEYDOWN) {
            SDL_Keycode k = ev.key.keysym.sym;
            SDL_Scancode sc = ev.key.keysym.scancode;
            Uint16 mod = ev.key.keysym.mod;
            bool shift = (mod & KMOD_SHIFT) != 0;
            bool ctrl  = (mod & KMOD_CTRL) != 0;
            int sz = map.size;
            Cell *c = &map.grid[map.cur_floor][map.cy][map.cx];

            if (is_modifier_key(k)) return;

            if (is_slash_turn_left_key(k, sc, mod)) {
                handle_slash_strafe_or_turn(-1);
                g_running = running;
                return;
            }
            if (is_backslash_turn_right_key(k, sc, mod)) {
                handle_slash_strafe_or_turn(1);
                g_running = running;
                return;
            }

            if (ctrl) {
                pending_wall = PENDING_NONE;
                if (k == SDLK_s) {
                    if (shift) {
                        extract_display_name(current_file, input_buf, sizeof(input_buf));
                        composition_buf[0] = '\0';
                        input_mode = INPUT_SAVE_AS;
#ifdef __EMSCRIPTEN__
                        web_open_text_input(ui_lang == LANG_JA ? "別名保存:" : "Save As:", input_buf);
#else
                        SDL_StartTextInput();
#endif
                    } else {
                        save_map(current_file);
                    }
                } else if (k == SDLK_l) {
                    scan_saved_files();
                    extract_display_name(current_file, input_buf, sizeof(input_buf));
                    composition_buf[0] = '\0';
                    input_mode = INPUT_LOAD_AS;
#ifndef __EMSCRIPTEN__
                    SDL_StartTextInput();
#endif
                } else if (k == SDLK_p) {
                    export_floor_png();
                } else if (k == SDLK_z) {
                    perform_undo();
                } else if (k == SDLK_y) {
                    perform_redo();
                } else if (k == SDLK_c || k == SDLK_x) {
                    if (!tp_mode && !warp_select_mode) {
                        clip_mode = CLIP_SELECT;
                        clip_is_cut = (k == SDLK_x);
                        clip_orig_f = map.cur_floor;
                        clip_x1 = map.cx;
                        clip_y1 = map.cy;
                        clip_select_waiting_first = true;
                        clip_dragging = false;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "%s範囲選択: 矢印/クリックで始点移動 / Enter:始点確定 / Esc:取消"
                                                    : "%s select: Move start / Enter:Confirm start / Esc:Cancel",
                                 clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"));
                    }
                } else if (k == SDLK_v) {
                    if (!shift && !tp_mode && !warp_select_mode) {
                        if (clip_w > 0 && clip_h > 0) {
                            clip_rot = 0;
                            clip_mode = CLIP_PASTE;
                            int rw = 0, rh = 0;
                            get_clip_rotated_dims(&rw, &rh);
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "%s (%dx%d): 矢印で位置 / l,r:90度回転 / Enter:貼付 / Esc:取消"
                                                        : "%s (%dx%d): Arrows:Move / l,r:Rotate / Enter:Paste / Esc:Cancel",
                                     clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"),
                                     rw, rh);
                        } else {
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "貼り付けデータがありません" : "Clipboard is empty");
                        }
                    }
                } else if (!shift &&
                           (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT)) {
                    if (view_mode == MODE_FIRSTPERSON) {
                        if (k == SDLK_UP) {
                            step_forward(1);
                        } else if (k == SDLK_DOWN) {
                            bool do_turn180 = (fp_down_mode != FP_DOWN_TURN_ONLY);
                            if (do_turn180) {
                                map.dir = (map.dir + 2) % 4;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "後ろを向きました (%s)" : "Turned around (%s)",
                                         ui_lang == LANG_JA ? DIR_NAMES_JA[map.dir] : DIR_NAMES_EN[map.dir]);
                            } else {
                                step_forward(-1);
                            }
                        } else if (k == SDLK_LEFT) {
                            step_in_direction((map.dir + 3) % 4);
                        } else if (k == SDLK_RIGHT) {
                            step_in_direction((map.dir + 1) % 4);
                        }
                    } else {
                        /* 俯瞰モード: 向き(map.dir)を変えずに位置のみ移動 */
                        if (k == SDLK_UP) {
                            map.cy = (map.cy + 1) % sz;
                        } else if (k == SDLK_DOWN) {
                            map.cy = (map.cy - 1 + sz) % sz;
                        } else if (k == SDLK_LEFT) {
                            map.cx = (map.cx - 1 + sz) % sz;
                        } else if (k == SDLK_RIGHT) {
                            map.cx = (map.cx + 1) % sz;
                        }
                    }
                }
            } else if (!shift && k == SDLK_d) {
                toggle_pending_wall(PENDING_DOOR);
            } else if (!shift && k == SDLK_b) {
                toggle_pending_wall(PENDING_BARRED);
            } else if (!shift && k == SDLK_l) {
                toggle_pending_wall(PENDING_LOCKED);
            } else if (!shift && k == SDLK_o) {
                toggle_pending_wall(PENDING_ONEWAY);
            } else if (!shift && k == SDLK_i) {
                toggle_pending_wall(PENDING_GRATE);
            } else if (!shift && k == SDLK_c) {
                toggle_pending_wall(PENDING_CONVEYOR);
            } else {
                bool is_arrow = (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT);
                if (!is_arrow && k != SDLK_ESCAPE && pending_wall != PENDING_NONE) {
                    pending_wall = PENDING_NONE;
                }

                switch (k) {
                    case SDLK_ESCAPE:
                        {
                            if (pending_wall != PENDING_NONE) {
                                pending_wall = PENDING_NONE;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "配置待機を解除しました" : "Placement canceled");
                            } else {
                                input_mode = INPUT_CONFIRM_QUIT;
                            }
                        }
                        break;
                    case SDLK_3:
                    case SDLK_KP_3:
                        fp_show_help = !fp_show_help;
#ifdef __EMSCRIPTEN__
                        save_web_prefs();
#else
                        save_dir_config();
#endif
                        break;
                    case SDLK_RETURN:
                    case SDLK_KP_ENTER:
                        snprintf(input_buf, MEMO_LEN, "%.127s", c->memo);
                        composition_buf[0] = '\0';
                        input_mode = INPUT_MEMO;
#ifdef __EMSCRIPTEN__
                        web_open_text_input(ui_lang == LANG_JA ? "メモ入力:" : "Memo:", c->memo);
#else
                        SDL_StartTextInput();
#endif
                        break;
                        case SDLK_t:
                        if (!shift) {
                            tp_mode = true;
                            tp_orig_f = map.cur_floor;
                            tp_orig_x = map.cx;
                            tp_orig_y = map.cy;
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "テレポート計測中 (Enter:移動確認 / Esc,t:取消)"
                                                        : "Teleport calc (Enter:Move / Esc,t:Cancel)");
                        }
                        break;
                    case SDLK_n:
                        if (view_mode == MODE_FIRSTPERSON) {
                            fp_noclip = !fp_noclip;
                            snprintf(status_msg, sizeof(status_msg),
                                     fp_noclip
                                         ? (ui_lang == LANG_JA ? "壁すり抜け: ON" : "Wall NoClip: ON")
                                         : (ui_lang == LANG_JA ? "壁すり抜け: OFF (壁判定あり)" : "Wall NoClip: OFF"));
                        }
                        break;
#if !defined(__arm__) && !defined(__aarch64__) && !defined(POMERA_BUILD)
                    case SDLK_u:
                            map2d_headup = !map2d_headup;
                            headup_float_open = map2d_headup;
                            if (headup_float_open) {
                                ensure_float_visible_on_open(FWIN_HEADUP);
                                bring_float_to_front(FWIN_HEADUP);
                            }
                            snprintf(status_msg, sizeof(status_msg), "%s",
                                headup_float_open
                                ? (ui_lang == LANG_JA ? "ﾍｯﾄﾞｱｯﾌﾟｳｨﾝﾄﾞｳ: ON" : "Head-up window: ON")
                                : (ui_lang == LANG_JA ? "ﾍｯﾄﾞｱｯﾌﾟｳｨﾝﾄﾞｳ: OFF" : "Head-up window: OFF"));
                            needs_redraw = true;
                        break;
#endif
                    case SDLK_v:
                        if (!shift && view_mode == MODE_FIRSTPERSON) {
                            fp_autovisit = !fp_autovisit;
                            snprintf(status_msg, sizeof(status_msg),
                                     fp_autovisit
                                         ? (ui_lang == LANG_JA ? "自動踏破塗り: ON" : "Auto-Visited: ON")
                                         : (ui_lang == LANG_JA ? "自動踏破塗り: OFF" : "Auto-Visited: OFF"));
                        }
                        break;
                    case SDLK_UP: {
                        int target_dir = (view_mode == MODE_FIRSTPERSON) ? map.dir : DIR_N;
                        if (pending_wall != PENDING_NONE) {
                            apply_pending_wall(map.cur_floor, map.cx, map.cy, target_dir, pending_wall);
                            pending_wall = PENDING_NONE;
                        } else if (shift) {
                            toggle_solid_or_clear_wall(map.cur_floor, map.cx, map.cy, target_dir);
                        } else if (view_mode == MODE_FIRSTPERSON) {
                            step_forward(1);
                        } else {
                            map.cy = (map.cy + 1) % sz;
                            map.dir = DIR_N;
                        }
                        break;
                    }
                    case SDLK_x:
                        if (!ctrl && !shift) {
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
                        break;
                    case SDLK_DOWN: {
                        int target_dir = (view_mode == MODE_FIRSTPERSON) ? (map.dir + 2) % 4 : DIR_S;
                        if (pending_wall != PENDING_NONE) {
                            apply_pending_wall(map.cur_floor, map.cx, map.cy, target_dir, pending_wall);
                            pending_wall = PENDING_NONE;
                        } else if (shift) {
                            toggle_solid_or_clear_wall(map.cur_floor, map.cx, map.cy, target_dir);
                        } else if (view_mode == MODE_FIRSTPERSON) {
                            if (fp_down_mode == FP_DOWN_STRAFE_BACK) {
                                step_forward(-1);
                            } else {
                                map.dir = (map.dir + 2) % 4;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "後ろを向きました (%s)" : "Turned around (%s)",
                                         ui_lang == LANG_JA ? DIR_NAMES_JA[map.dir] : DIR_NAMES_EN[map.dir]);
                            }
                        } else {
                            map.cy = (map.cy - 1 + sz) % sz;
                            map.dir = DIR_S;
                        }
                        break;
                    }
                    case SDLK_LEFT: {
                        int target_dir = (view_mode == MODE_FIRSTPERSON) ? (map.dir + 3) % 4 : DIR_W;
                        if (pending_wall != PENDING_NONE) {
                            apply_pending_wall(map.cur_floor, map.cx, map.cy, target_dir, pending_wall);
                            pending_wall = PENDING_NONE;
                        } else if (shift) {
                            toggle_solid_or_clear_wall(map.cur_floor, map.cx, map.cy, target_dir);
                        } else if (view_mode == MODE_FIRSTPERSON) {
                            map.dir = (map.dir + 3) % 4;
                        } else {
                            map.cx = (map.cx - 1 + sz) % sz;
                            map.dir = DIR_W;
                        }
                        break;
                    }
                    case SDLK_RIGHT: {
                        int target_dir = (view_mode == MODE_FIRSTPERSON) ? (map.dir + 1) % 4 : DIR_E;
                        if (pending_wall != PENDING_NONE) {
                            apply_pending_wall(map.cur_floor, map.cx, map.cy, target_dir, pending_wall);
                            pending_wall = PENDING_NONE;
                        } else if (shift) {
                            toggle_solid_or_clear_wall(map.cur_floor, map.cx, map.cy, target_dir);
                        } else if (view_mode == MODE_FIRSTPERSON) {
                            map.dir = (map.dir + 1) % 4;
                        } else {
                            map.cx = (map.cx + 1) % sz;
                            map.dir = DIR_E;
                        }
                        break;
                    }
                    case SDLK_1:
                    case SDLK_KP_1:
                        if (!shift) {
                            ui_lang = (ui_lang == LANG_JA) ? LANG_EN : LANG_JA;
#ifdef __EMSCRIPTEN__
                            save_web_prefs();
#else
                            save_dir_config();
#endif
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "表示言語: 日本語" : "Language: English");
                        }
                        break;
                    case SDLK_2:
                    case SDLK_KP_2:
                        sync_active_dungeon_header();
                        dmenu_stage = DMENU_MAIN;
                        dmenu_sel = 0;
                        input_mode = INPUT_DUNGEON_MENU;
                        break;
                    case SDLK_9:
                    case SDLK_KP_9:
                        size_menu_stage = 0;
                        size_menu_sel = (map.size == 16) ? 0 : ((map.size == 24) ? 2 : 1);
                        input_mode = INPUT_SELECT_SIZE;
                        break;
                    case SDLK_4:
                    case SDLK_KP_4:
                        extract_display_name(current_file, input_buf, sizeof(input_buf));
                        composition_buf[0] = '\0';
                        input_mode = INPUT_SAVE_AS;
#ifdef __EMSCRIPTEN__
                        web_open_text_input(ui_lang == LANG_JA ? "別名保存:" : "Save As:", input_buf);
#else
                        SDL_StartTextInput();
#endif
                        break;
                    case SDLK_5:
                    case SDLK_KP_5:
                        save_map(current_file);
                        break;
                    case SDLK_6:
                    case SDLK_KP_6:
                        scan_saved_files();
                        extract_display_name(current_file, input_buf, sizeof(input_buf));
                        composition_buf[0] = '\0';
                        input_mode = INPUT_LOAD_AS;
#ifndef __EMSCRIPTEN__
                        SDL_StartTextInput();
#endif
                        break;
#ifdef __EMSCRIPTEN__
                    case SDLK_h:
                        header_adjust_mode = true;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "ヘッダー上余白調整: %dpx (↑↓:増減 / 0:リセット / Enter,Esc,h:完了)"
                                                    : "Adjust header top pad: %dpx (Up/Dn / 0:Reset / Enter,Esc,h:Done)",
                                 header_top_pad);
                        break;
#else
                    case SDLK_g:
                        if (!shift) {
                            get_save_dir(input_buf, sizeof(input_buf));
                            composition_buf[0] = '\0';
                            input_mode = INPUT_CHANGE_DIR;
                            SDL_StartTextInput();
                        }
                        break;
#endif
                    case SDLK_7:
                    case SDLK_KP_7:
                        ui_theme = (ui_theme + 1) % THEME_MAX;
#ifdef __EMSCRIPTEN__
                        save_web_prefs();
#else
                        save_dir_config();
#endif
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "テーマ変更: %s" : "Theme: %s",
                                 ui_lang == LANG_JA ? THEMES[ui_theme].name_ja : THEMES[ui_theme].name_en);
                        break;
                    case SDLK_8:
                    case SDLK_KP_8:
                        reset_menu_sel = 0;
                        input_mode = INPUT_CONFIRM_RESET;
                        break;
                    case SDLK_TAB:
                        view_mode = (view_mode == MODE_OVERVIEW) ? MODE_FIRSTPERSON : MODE_OVERVIEW;
            if (view_mode == MODE_OVERVIEW) map2d_headup = false;
                        fp_show_help = (view_mode == MODE_OVERVIEW);
                        snprintf(status_msg, sizeof(status_msg),
                                 view_mode == MODE_FIRSTPERSON
                                     ? (ui_lang == LANG_JA ? "主観モードへ切替" : "Switched to 1st-Person mode")
                                     : (ui_lang == LANG_JA ? "俯瞰モードへ切替" : "Switched to Overview mode"));
                        break;
                    case SDLK_0:
                    case SDLK_KP_0:
                        fullscreen_stage = (fullscreen_stage == 0) ? 1 : 0;
#ifdef __EMSCRIPTEN__
                        {
                            int cur_w = EM_ASM_INT({ return Math.floor(window.innerWidth || document.documentElement.clientWidth || 0); });
                            int cur_h = EM_ASM_INT({ return Math.floor(window.innerHeight || document.documentElement.clientHeight || 0); });
                            if (g_win && cur_w > 0 && cur_h > 0) {
                                SDL_SetWindowSize(g_win, cur_w, cur_h);
                            }
                        }
#endif
                        SDL_SetWindowFullscreen(g_win, fullscreen_stage ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
#ifdef __EMSCRIPTEN__
                        EM_ASM({
                            if (typeof kgmResetOrientationAndSync === 'function') {
                                kgmResetOrientationAndSync();
                            }
                        });
#endif
                        update_fullscreen_cursor(g_win, fullscreen_stage > 0);
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA
                                     ? (fullscreen_stage == 0 ? "通常表示へ切替" : "全画面表示へ切替")
                                     : (fullscreen_stage == 0 ? "Normal window mode" : "Fullscreen mode"));
                        break;
                    case SDLK_SPACE:
                        history_push();
                        c->visited = c->visited ? 0 : 1;
                        break;
                    case SDLK_COMMA:
                    case SDLK_LESS:
                    case SDLK_PAGEUP:
                        if (map.cur_floor > 0) {
                            map.cur_floor--;
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "上の階層へ移動 (B%dF)" : "Moved up (B%dF)", map.cur_floor + 1);
                        }
                        break;
                    case SDLK_PERIOD:
                    case SDLK_GREATER:
                    case SDLK_PAGEDOWN:
                        if (map.cur_floor + 1 < MAX_FLOORS) {
                            map.cur_floor++;
                            snprintf(status_msg, sizeof(status_msg),
                                     ui_lang == LANG_JA ? "下の階層へ移動 (B%dF)" : "Moved down (B%dF)", map.cur_floor + 1);
                        }
                        break;
                    case SDLK_f: {
                        static const uint8_t seq_f[3] = { TILE_STAIR_UP, TILE_STAIR_DN, TILE_ELEVATOR };
                        cycle_floor_tiles(seq_f, 3);
                        break;
                    }
                    case SDLK_p: {
                        static const uint8_t seq_p[2] = { TILE_PIT, TILE_CHUTE };
                        cycle_floor_tiles(seq_p, 2);
                        break;
                    }
                    case SDLK_e: {
                        static const uint8_t seq_e[2] = { TILE_ENEMY, TILE_EVENT };
                        cycle_floor_tiles(seq_e, 2);
                        break;
                    }
                    case SDLK_w:
                        if (!shift) {
                            if (c->tile == TILE_WARP) {
                                set_floor_tile_direct(TILE_NONE);
                            } else {
                                warp_select_mode = true;
                                warp_orig_x = map.cx;
                                warp_orig_y = map.cy;
                                snprintf(status_msg, sizeof(status_msg),
                                         ui_lang == LANG_JA ? "ワープ先を選択してください (Enter:確定 / Esc,w:取消)"
                                                            : "Select warp target (Enter:OK / Esc,w:Cancel)");
                            }
                        }
                        break;
                    case SDLK_z:
                        if (!shift) toggle_floor_tile(TILE_DARK);
                        break;
                    case SDLK_r:
                        if (!shift) toggle_floor_tile(TILE_ROCK);
                        break;
                    case SDLK_a:
                        toggle_floor_tile(TILE_ANTIMAGIC);
                        break;
                    case SDLK_s:
                        if (!shift) {
                            const uint8_t seq[] = { TILE_SPINNER, TILE_SWITCH };
                            cycle_floor_tiles(seq, 2);
                        }
                        break;
                    case SDLK_m:
                        toggle_floor_tile(TILE_MSG);
                        break;
                    case SDLK_BACKSPACE:
                        clear_floor_only(map.cur_floor, map.cx, map.cy);
                        break;
                    case SDLK_DELETE:
                        clear_cell_and_walls(map.cur_floor, map.cx, map.cy);
                        break;
                }
            }
        }
    g_running = running;
}

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE
void on_web_fullscreen_entered(void) {
    fullscreen_stage = 1;
    if (g_win) {
        int cur_w = EM_ASM_INT({ return Math.floor(window.innerWidth || document.documentElement.clientWidth || 0); });
        int cur_h = EM_ASM_INT({ return Math.floor(window.innerHeight || document.documentElement.clientHeight || 0); });
        if (cur_w > 0 && cur_h > 0) {
            SDL_SetWindowSize(g_win, cur_w, cur_h);
        }
        update_fullscreen_cursor(g_win, true);
    }
    needs_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
void on_web_fullscreen_exited(void) {
    fullscreen_stage = 0;
    load_web_prefs();
    if (g_win) update_fullscreen_cursor(g_win, false);
    needs_redraw = true;
}


/* コピー・カット・貼り付け操作中の一時ウィンドウ退避・復元 */
static bool clip_saved_floats_valid = false;
static bool clip_saved_map2d_float = false;
static bool clip_saved_headup_float = false;
static bool clip_saved_view3d_float = false;
static bool clip_saved_info_float = false;
static bool clip_saved_floor_pal = false;
static bool clip_saved_wall_pal = false;
static bool clip_saved_move_pad = false;
static int clip_saved_view_mode = MODE_OVERVIEW;

static void sync_clip_float_windows(void) {
    if (clip_mode != CLIP_NONE || tp_mode) {
        if (!clip_saved_floats_valid) {
            clip_saved_floats_valid = true;
            clip_saved_view_mode = view_mode;
            view_mode = MODE_OVERVIEW;
            clip_saved_map2d_float = map2d_float_open;
            clip_saved_headup_float = headup_float_open;
            clip_saved_view3d_float = view3d_float_open;
            clip_saved_info_float = info_float_open;
            clip_saved_floor_pal = floor_palette_open;
            clip_saved_wall_pal = wall_palette_open;
            clip_saved_move_pad = move_pad_open;

            map2d_float_open = false;
            save_layout_config();
            headup_float_open = false;
            save_layout_config();
            info_float_open = false;
            save_layout_config();
            view3d_float_open = false;
            save_layout_config();
            floor_palette_open = false;
            save_layout_config();
            wall_palette_open = false;
            save_layout_config();
            move_pad_open = false;
            save_layout_config();
            needs_redraw = true;
        }
    } else if (clip_saved_floats_valid) {
        map2d_float_open = clip_saved_map2d_float;
        headup_float_open = clip_saved_headup_float;
        view3d_float_open = clip_saved_view3d_float;
        info_float_open = clip_saved_info_float;
        floor_palette_open = clip_saved_floor_pal;
        wall_palette_open = clip_saved_wall_pal;
        move_pad_open = clip_saved_move_pad;
        view_mode = clip_saved_view_mode;
        clip_saved_floats_valid = false;
        needs_redraw = true;
    }
}

static void main_loop_step(void) {
    sync_clip_float_windows();
    SDL_Event ev;
    bool had_event = false;
    while (SDL_PollEvent(&ev)) {
        had_event = true;
        process_event(&ev);
    }
    if (!g_running) {
        if (!g_exiting_web) {
            g_exiting_web = true;
            save_map(current_file);
            const ThemePalette *th = cur_theme();
            char c_bg[16], c_acc[16], c_txt[16], c_sub[16];
            snprintf(c_bg,  sizeof(c_bg),  "#%02x%02x%02x", th->bg.r, th->bg.g, th->bg.b);
            snprintf(c_acc, sizeof(c_acc), "#%02x%02x%02x", th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b);
            snprintf(c_txt, sizeof(c_txt), "#%02x%02x%02x", th->text_main.r, th->text_main.g, th->text_main.b);
            snprintf(c_sub, sizeof(c_sub), "#%02x%02x%02x", th->text_sub.r, th->text_sub.g, th->text_sub.b);
            EM_ASM({
                var lang = $0;
                var bg = UTF8ToString($1);
                var acc = UTF8ToString($2);
                var txt = UTF8ToString($3);
                var sub = UTF8ToString($4);
                var show = function() {
                    if (typeof kgmShowExitScreen === 'function') {
                        kgmShowExitScreen(lang, bg, acc, txt, sub);
                    }
                };
                if (typeof FS !== 'undefined' && FS.syncfs) {
                    FS.syncfs(false, function(err) {
                        if (err) console.error('IDBFS exit save error:', err);
                        show();
                    });
                } else {
                    show();
                }
            }, ui_lang, c_bg, c_acc, c_txt, c_sub);
            emscripten_cancel_main_loop();
        }
        return;
    }
    if (wall_press_active && !wall_longpress_fired && !wall_menu_open) {
        if (SDL_GetTicks() - wall_press_start >= 450) {
            int mx = 0, my = 0;
            SDL_GetMouseState(&mx, &my);
            wall_longpress_fired = true;
            wall_press_active = false;
            handle_wall_secondary_action(wall_press_x, wall_press_y, wall_press_dir, mx, my);
        }
    }
    if (floor_press_active && !floor_longpress_fired && !floor_menu_open) {
        if (SDL_GetTicks() - floor_press_start >= 450) {
            int mx = 0, my = 0;
            SDL_GetMouseState(&mx, &my);
            floor_longpress_fired = true;
            floor_press_active = false;
            handle_floor_secondary_action(floor_press_x, floor_press_y, mx, my);
        }
    }
    if (fmenu_item_press && !fmenu_item_lp_fired && floor_menu_open) {
        if (SDL_GetTicks() - fmenu_item_press_start >= 450) {
            fmenu_item_lp_fired = true;
            fmenu_item_press = false;
            commit_floor_menu_selection(fmenu_item_main, fmenu_item_sub, true);
        }
    }
    if (wmenu_item_press && !wmenu_item_lp_fired && wall_menu_open) {
        if (SDL_GetTicks() - wmenu_item_press_start >= 450) {
            wmenu_item_lp_fired = true;
            wmenu_item_press = false;
            commit_wall_menu_selection(wmenu_item_main, wmenu_item_sub, true);
        }
    }
    if (had_event || needs_redraw) {
        needs_redraw = false;
        render(g_ren);
    }
}
#endif

int main(int argc, char *argv[]) {
    SDL_SetHint(SDL_HINT_IME_SHOW_UI, "1");

    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    if (TTF_Init() < 0) return 1;

    undo_stack = (MapData *)calloc(MAX_HISTORY, sizeof(MapData));

    Uint32 win_flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
    g_win = SDL_CreateWindow(APP_TITLE,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, DEFAULT_WIN_W, DEFAULT_WIN_H, win_flags);
    g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_SOFTWARE);

    update_fonts_for_size(DEFAULT_WIN_W, DEFAULT_WIN_H, false);
    if (!font_sm) {
        fprintf(stderr, "Font not found. Place a TTF font as font.ttf\n");
        return 1;
    }

    init_map(20);
#ifdef __EMSCRIPTEN__
    load_web_prefs();
    if (argc > 1) {
        normalize_filepath(argv[1], current_file, sizeof(current_file));
    } else {
        normalize_filepath(DEFAULT_FILENAME, current_file, sizeof(current_file));
    }
#else
    load_dir_config();
    load_layout_config();
    if (argc > 1) {
        normalize_filepath(argv[1], current_file, sizeof(current_file));
    } else {
        bool loaded_prev = false;
        if (last_used_file[0] != '\0') {
            FILE *tfp = fopen(last_used_file, "r");
            if (tfp) {
                fclose(tfp);
                snprintf(current_file, sizeof(current_file), "%s", last_used_file);
                loaded_prev = true;
            }
        }
        if (!loaded_prev) {
            normalize_filepath(DEFAULT_FILENAME, current_file, sizeof(current_file));
        }
    }
    load_map(current_file);
#endif

    SDL_StopTextInput();

#ifdef __EMSCRIPTEN__
    needs_redraw = true;
    emscripten_set_main_loop(main_loop_step, 0, 1);
#else
    while (g_running) {
        render(g_ren);
        SDL_Event ev;
        if (SDL_WaitEventTimeout(&ev, 50)) {
            process_event(&ev);
        }
        if (fp_drag_flash_zone != FPZ_NONE) {
            needs_redraw = true;
        }
        if (fpal_press_active && !fpal_lp_fired && (SDL_GetTicks() - fpal_press_start) >= 450) {
            if (fpal_press_idx >= 0 && fpal_press_idx < FLOOR_PAL_COUNT) {
                FloorPalItem hit = FLOOR_PAL_ITEMS[fpal_press_idx];
                if (hit.kind != FBRUSH_VISITED) {
                    set_floor_brush_mode(hit.kind, hit.tile, true);
                    needs_redraw = true;
                }
            }
            fpal_lp_fired = true;
            fpal_press_active = false;
        }
        if (wpal_press_active && !wpal_lp_fired && (SDL_GetTicks() - wpal_press_start) >= 450) {
            if (wpal_press_idx >= 0 && wpal_press_idx < WALL_PAL_COUNT) {
                uint8_t wt = WALL_PAL_ITEMS[wpal_press_idx];
                if (wt != WALL_SOLID) {
                    set_wall_brush_mode(wt, true);
                    needs_redraw = true;
                }
            }
            wpal_lp_fired = true;
            wpal_press_active = false;
        }
    if (floor_press_active && !floor_longpress_fired && !floor_menu_open) {
        if (SDL_GetTicks() - floor_press_start >= 450) {
            int mx = 0, my = 0;
            SDL_GetMouseState(&mx, &my);
            floor_longpress_fired = true;
            floor_press_active = false;
            handle_floor_secondary_action(floor_press_x, floor_press_y, mx, my);
        }
    }
    if (fmenu_item_press && !fmenu_item_lp_fired && floor_menu_open) {
        if (SDL_GetTicks() - fmenu_item_press_start >= 450) {
            fmenu_item_lp_fired = true;
            fmenu_item_press = false;
            commit_floor_menu_selection(fmenu_item_main, fmenu_item_sub, true);
        }
    }
    if (wmenu_item_press && !wmenu_item_lp_fired && wall_menu_open) {
        if (SDL_GetTicks() - wmenu_item_press_start >= 450) {
            wmenu_item_lp_fired = true;
            wmenu_item_press = false;
            commit_wall_menu_selection(wmenu_item_main, wmenu_item_sub, true);
        }
    }
        if (wall_press_active && !wall_longpress_fired && !wall_menu_open) {
            if (SDL_GetTicks() - wall_press_start >= 450) {
                int mx = 0, my = 0;
                SDL_GetMouseState(&mx, &my);
                wall_longpress_fired = true;
                wall_press_active = false;
                handle_wall_secondary_action(wall_press_x, wall_press_y, wall_press_dir, mx, my);
            }
        }
    }
    clear_tile_tex_cache();
    free_shrunk_font_cache();
    free(undo_stack);
    if (font_xs) TTF_CloseFont(font_xs);
    if (font_sm) TTF_CloseFont(font_sm);
    if (font_md) TTF_CloseFont(font_md);
    SDL_DestroyRenderer(g_ren);
    SDL_DestroyWindow(g_win);
    save_layout_config();
    TTF_Quit();
    SDL_Quit();
#endif
    return 0;
}


