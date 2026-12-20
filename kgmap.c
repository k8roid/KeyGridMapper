#if __has_include(<SDL2/SDL.h>)
  #include <SDL2/SDL.h>
  #include <SDL2/SDL_ttf.h>
#else
  #include "SDL.h"
  #include "SDL_ttf.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <ctype.h>

#ifdef __EMSCRIPTEN__
  #include <emscripten.h>
  #include <emscripten/html5.h>
#endif

#ifndef EMSCRIPTEN_KEEPALIVE
  #define EMSCRIPTEN_KEEPALIVE
#endif

#ifdef _WIN32
  #include <windows.h>
#else
  #include <dirent.h>
  #include <unistd.h>
#endif

#define APP_TITLE "KeyGridMapper"
#define DEFAULT_FILENAME "default.kgm"
#define FILE_MAGIC "KEYGRIDMAPPER_TXT"

#define MAX_SIZE 24
#define MAX_FLOORS 20
#define MEMO_LEN 128
#define DUNGEON_NAME_LEN 128
#define MAX_HISTORY 64
#define MAX_FILE_LIST 128
#define DEFAULT_WIN_W 1024
#define DEFAULT_WIN_H 600

/* 言語設定 */
enum { LANG_EN = 0, LANG_JA = 1 };

/* 視点モード */
enum { MODE_OVERVIEW = 0, MODE_FIRSTPERSON = 1 };

/* カラーテーマ種別 (7キーで循環切替) */
enum {
    THEME_DARK = 0,
    THEME_LIGHT,
    THEME_SEPIA,
    THEME_GREEN_CRT,
    THEME_HIGH_CONTRAST,
    THEME_MAX
};

/* プレイヤー向き (時計回り: 0=北, 1=東, 2=南, 3=西) */
enum {
    DIR_N = 0,
    DIR_E = 1,
    DIR_S = 2,
    DIR_W = 3
};

/* テキスト入力・確認モード種別 */
enum {
    INPUT_NONE = 0,
    INPUT_MEMO,
    INPUT_DUNGEON_NAME,
    INPUT_SAVE_AS,
    INPUT_LOAD_AS,
    INPUT_CONFIRM_RESET,
    INPUT_CONFIRM_RESET_CUR_MAP,
    INPUT_CONFIRM_RESET_CUR_VISITED,
    INPUT_CONFIRM_RESET_MAP,
    INPUT_CONFIRM_RESET_VISITED,
    INPUT_CONFIRM_QUIT,
    INPUT_SELECT_SIZE,
    INPUT_CONFIRM_WARP,
    INPUT_CONFIRM_TP,
    INPUT_CONFIRM_LOCKED,
    INPUT_DUNGEON_MENU,
    INPUT_CHANGE_DIR,
    INPUT_CONFIRM_DELETE_DUNGEON,
    INPUT_CONFIRM_DELETE_FILE,
    INPUT_RENAME_FILE
};

/* 壁種別:
 * 0=なし, 1=通常壁, 2=扉, 3=隠し扉,
 * 4=一方通行A(北/東へ通過可), 5=一方通行B(南/西へ通過可), 6=鉄格子
 */
enum {
    WALL_NONE = 0,
    WALL_SOLID,
    WALL_DOOR,
    WALL_SECRET,
    WALL_ONEWAY_POS,
    WALL_ONEWAY_NEG,
    WALL_GRATE,
    WALL_BARRED_POS,
    WALL_BARRED_NEG,
    WALL_LOCKED,
    WALL_MAX
};

/* 2タッチ配置待機中の種別 */
enum {
    PENDING_NONE = 0,
    PENDING_DOOR,       /* d -> 矢印 (扉 / 隠し扉循環) */
    PENDING_ONEWAY,     /* o -> 矢印 (一方通行 / 反転) */
    PENDING_GRATE,      /* i -> 矢印 */
    PENDING_CONVEYOR,   /* c -> 矢印 (コンベア) */
    PENDING_BARRED,     /* b -> 矢印 (閂扉) */
    PENDING_LOCKED,     /* l -> 矢印 (鍵付き扉) */
    PENDING_MAX
};

/* 床・イベント種別 (既存ID 0..11 は互換性維持) */
enum {
    TILE_NONE = 0,
    TILE_STAIR_UP,   /* f: 上り階段 */
    TILE_STAIR_DN,   /* f: 下り階段 */
    TILE_ELEVATOR,   /* f: エレベーター */
    TILE_WARP,       /* w: ワープ */
    TILE_DARK,       /* z: ダークゾーン */
    TILE_SPINNER,    /* s: 回転床 */
    TILE_PIT,        /* p: ピット */
    TILE_ANTIMAGIC,  /* a: 魔法禁止 */
    TILE_SWITCH,     /* s: スイッチ */
    TILE_EVENT,      /* e: イベント */
    TILE_MSG,        /* m: メッセージ床 */
    TILE_CHUTE,      /* p: シュート */
    TILE_ENEMY,      /* e: 玄室 */
    TILE_CONV_N,     /* c + ↑: コンベア(北) */
    TILE_CONV_E,     /* c + →: コンベア(東) */
    TILE_CONV_S,     /* c + ↓: コンベア(南) */
    TILE_CONV_W,     /* c + ←: コンベア(西) */
    TILE_ROCK,       /* r: 石 (Rock) */
    TILE_MAX
};

typedef struct {
    uint8_t n, s, w, e;
    uint8_t tile;
    uint8_t visited;    /* 0=未踏破, 1=踏破済み (Spaceキーで背景色切替) */
    char memo[MEMO_LEN];
} Cell;

/* ワープ先座標 (Cell・memoから独立した領域に保持) */
typedef struct {
    uint8_t active;
    uint8_t dest_x;
    uint8_t dest_y;
} WarpDest;

typedef struct {
    char dungeon_name[DUNGEON_NAME_LEN];
    int size;           /* 16, 20, 24 */
    int cur_floor;      /* 0..MAX_FLOORS-1 */
    int cx, cy;         /* 左下原点 (0..size-1) */
    int dir;            /* 0=N, 1=E, 2=S, 3=W */
    Cell grid[MAX_FLOORS][MAX_SIZE][MAX_SIZE];
    WarpDest warps[MAX_FLOORS][MAX_SIZE][MAX_SIZE];
} MapData;

typedef struct {
    char base_name[128];
    char dungeon_name[DUNGEON_NAME_LEN];
} FileListItem;

typedef struct {
    Uint8 r, g, b;
} RgbColor;

typedef struct {
    const char *name_ja;
    const char *name_en;
    SDL_Color bg;
    SDL_Color grid_line;
    SDL_Color cell_visited;
    SDL_Color cell_dark;
    SDL_Color box_bg;
    SDL_Color box_border;
    SDL_Color list_sel_bg;
    SDL_Color text_main;
    SDL_Color text_sub;
    SDL_Color text_dim;
    SDL_Color accent_cyan;
    SDL_Color accent_yellow;
    SDL_Color accent_green;
    SDL_Color accent_orange;
    SDL_Color accent_red;
    SDL_Color wall_solid;
    SDL_Color wall_door;
    SDL_Color wall_secret;
    SDL_Color wall_oneway;
    SDL_Color wall_grate;
    SDL_Color fp_sky_far;
    SDL_Color fp_sky_near;
    SDL_Color fp_floor_far;
    SDL_Color fp_floor_near;
    SDL_Color fp_wall_base;
    SDL_Color fp_wall_edge;
    SDL_Color fp_wall_seam;
} ThemePalette;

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

static MapData map;
static MapData *undo_stack = NULL;
static int undo_count = 0;
static int undo_pos = 0;

static TTF_Font *font_xs = NULL;
static TTF_Font *font_sm = NULL;
static TTF_Font *font_md = NULL;
static int loaded_font_base = 0;

static int ui_lang = LANG_JA;
static int ui_theme = THEME_DARK;
static int view_mode = MODE_OVERVIEW;       /* Tabで俯瞰/主観切替 */
static bool fp_show_help = true;           /* 主観モード中に3で操作キー表示トグル */
static bool fp_noclip = false;              /* 主観モード中にnで壁すり抜けトグル */
static bool fp_autovisit = false;           /* 主観モード中にvで自動踏破トグル */
enum {
    FP_DOWN_STRAFE_BACK = 0, /* 前方を向いたまま後退 */
    FP_DOWN_TURN_BACK   = 1, /* 後ろを振り返って後退 */
    FP_DOWN_TURN_ONLY   = 2, /* その場で後ろを向く（反転） */
    FP_DOWN_MODE_COUNT  = 3
};
static int fp_down_mode = FP_DOWN_STRAFE_BACK; /* xで↓動作を3種循環切替 */
static int pending_wall = PENDING_NONE;     /* 特殊壁・コンベアの2タッチ待機状態 */
static bool tp_mode = false;                /* tキー: テレポーテーション計測モード */
static int tp_orig_f = 0;
static int tp_orig_x = 0;
static int tp_orig_y = 0;
static bool warp_select_mode = false;       /* wキー: 同一階層ワープ先選択モード */
static int warp_orig_x = 0;
static int warp_orig_y = 0;
static int confirm_warp_x = 0;
static int confirm_warp_y = 0;
static int confirm_lock_x = 0;
static int confirm_lock_y = 0;
static int confirm_del_dungeon_idx = 0;
static char confirm_del_file_path[512] = "";
static char confirm_del_file_disp[128] = "";
static char rename_src_path[512] = "";
static char rename_src_disp[128] = "";
static bool map_dirty = false;
static int saved_undo_pos = 0;
static bool needs_redraw = true;

#ifdef __EMSCRIPTEN__
static bool g_exiting_web = false;
static bool web_ime_active = false;
#endif

/* 矩形コピー・カット・ペースト用ステート */
enum { CLIP_NONE = 0, CLIP_SELECT = 1, CLIP_PASTE = 2 };
static int clip_mode = CLIP_NONE;
static bool clip_is_cut = false;
static int clip_orig_f = 0;
static int clip_x1 = 0, clip_y1 = 0;
static int clip_w = 0, clip_h = 0;
static int clip_rot = 0; /* 0:0度, 1:時計回り90度, 2:180度, 3:反時計回り90度 */
static Cell clip_cells[24][24];
static WarpDest clip_warps[24][24];

static int wrap_coord(int v, int sz) {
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

static void get_clip_rotated_dims(int *rw, int *rh) {
    if (clip_rot % 2 == 0) {
        *rw = clip_w;
        *rh = clip_h;
    } else {
        *rw = clip_h;
        *rh = clip_w;
    }
}

static void get_clip_rotated_cell(int rdx, int rdy, Cell *out_c, WarpDest *out_w) {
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

static void history_push(void);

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
static char current_file[512] = DEFAULT_FILENAME;
static char status_msg[256] = "Ready";
static int input_mode = INPUT_NONE;

/* マウスホバー判定用ステート (2Dグリッドのみ) */
enum { HOVER_NONE = 0, HOVER_CELL = 1, HOVER_WALL = 2 };
static int hover_kind = HOVER_NONE;
static int hover_x = -1, hover_y = -1;
static int hover_dir = DIR_N;
static int last_grid_ox = 0, last_grid_oy = 0, last_grid_cell_px = 0;

/* 3Dビュー直接操作用ステート */
enum {
    FPZ_NONE = 0,
    FPZ_MOVE_FWD,
    FPZ_MOVE_BACK,
    FPZ_TURN_L,
    FPZ_TURN_R,
    FPZ_PLACE_FLOOR,
    FPZ_PLACE_WALL_F,
    FPZ_PLACE_WALL_L,
    FPZ_PLACE_WALL_R
};
static SDL_Rect last_fp_rect = { 0, 0, 0, 0 };
static SDL_Rect last_fp_frame0 = { 0, 0, 0, 0 };
static SDL_Rect last_fp_frame1 = { 0, 0, 0, 0 };
static bool last_fp_visible = false;
static int fp_hover_zone = FPZ_NONE;
static bool fp_press_active = false;
static int fp_press_zone = FPZ_NONE;
static int fp_press_x = 0, fp_press_y = 0;
static int fp_drag_flash_zone = FPZ_NONE;
static Uint32 fp_drag_flash_until = 0;

static void execute_fp_zone_action(int fpz);
static bool other_menu_open = false;
static bool mouse_help_open = false;
enum {
    MPAD_NOCLIP = 0,
    MPAD_AUTOVISIT,
    MPAD_DOWN_MODE,
    MPAD_COUNT
};
/* render_first_person_view 内のオーバーレイ描画用エイリアス */
enum {
    MPAD_FWD = 100,
    MPAD_BACK = 101,
    MPAD_TURN_L = 102,
    MPAD_TURN_R = 103,
    MPAD_TURN_180 = 104,
    MPAD_STRAFE_L = 105,
    MPAD_STRAFE_R = 106,
    MPAD_STRAFE_B = 107
};
static void draw_move_pad_icon(SDL_Renderer *ren, int id, SDL_Rect r, SDL_Color col);

static int hit_fp_zone(int mx, int my) {
    if (!last_fp_visible || last_fp_rect.w <= 0 || last_fp_rect.h <= 0) return FPZ_NONE;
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
enum {
    WMENU_DOOR = 0,
    WMENU_LOCKED,
    WMENU_SECRET,
    WMENU_GRATE,
    WMENU_BARRED,
    WMENU_ONEWAY,
    WMENU_COUNT
};
static bool wall_menu_open = false;
static int wall_menu_x = 0, wall_menu_y = 0, wall_menu_dir = DIR_N;
static int wall_menu_px = 0, wall_menu_py = 0;
static int wall_menu_hover = -1;
static int wall_menu_sub_hover = -1; /* 0:POS(北/東), 1:NEG(南/西) */

static bool wall_press_active = false;
static bool wall_longpress_fired = false;
static Uint32 wall_press_start = 0;
static int wall_press_x = -1, wall_press_y = -1, wall_press_dir = DIR_N;

/* 壁固定ブラシ & 壁メニュー項目の長押し/ダブルクリック判定用 */
static uint8_t wall_brush_type = WALL_NONE; /* WALL_NONE: 通常壁ON / 各種壁OFF */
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
enum {
    FMENU_CLEAR = 0,
    FMENU_ENEMY,
    FMENU_EVENT,
    FMENU_FLOOR,
    FMENU_TRAP,
    FMENU_SPECIAL,
    FMENU_CONVEYOR,
    FMENU_OTHER,
    FMENU_MEMO,
    FMENU_COUNT
};
enum {
    FBRUSH_VISITED = 0,
    FBRUSH_CLEAR,
    FBRUSH_CLEAR_ALL,
    FBRUSH_CLEAR_VISITED,
    FBRUSH_MEMO,
    FBRUSH_MOVE,
    FBRUSH_TILE
};
static int floor_brush_kind = FBRUSH_VISITED;
static uint8_t floor_brush_tile = TILE_NONE;
static bool floor_brush_pinned = false;
static bool wall_brush_pinned = false;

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

static bool floor_menu_open = false;
static int floor_menu_x = 0, floor_menu_y = 0;
static int floor_menu_px = 0, floor_menu_py = 0;
static int floor_menu_hover = -1;
static int floor_menu_sub_hover = -1;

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

static int get_floor_sub_count(int main_idx) {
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

static SDL_Renderer *g_ren;
static void clear_warp_dest(int f, int x, int y);
void clear_floor_only(int f, int x, int y);
void clear_cell_and_walls(int f, int x, int y);
static const char *get_floor_brush_label(int kind, uint8_t tile);

static char input_buf[256] = "";
static char composition_buf[MEMO_LEN] = "";
#ifdef __EMSCRIPTEN__
static void web_open_text_input(const char *label, const char *initial);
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
        if (cell->tile == tile) {
            if (tile == TILE_STAIR_UP)      { next_t = TILE_STAIR_DN; cycled_brush = true; }
            else if (tile == TILE_STAIR_DN) { next_t = TILE_ELEVATOR; cycled_brush = true; }
            else if (tile == TILE_ELEVATOR) { next_t = TILE_STAIR_UP; cycled_brush = true; }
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

static SDL_Rect get_floor_menu_rect(void) {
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

static SDL_Rect get_floor_submenu_rect(int main_idx) {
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

static void handle_floor_secondary_action(int gx, int gy, int px, int py) {
    (void)px;
    (void)py;
    clear_floor_only(map.cur_floor, gx, gy);
    needs_redraw = true;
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

static const char *TILE_NAMES_JA[];
static const char *TILE_NAMES_EN[];

static const char *get_floor_brush_label(int kind, uint8_t tile) {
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

static SDL_Renderer *g_ren;
static void set_wall_edge(int f, int x, int y, int abs_dir, uint8_t new_val);
static uint8_t get_cell_wall(const Cell *c, int abs_dir);

static SDL_Rect get_wall_menu_rect(void) {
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

static SDL_Rect get_wall_submenu_rect(int main_idx) {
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

static const char *get_wall_brush_label(uint8_t wtype) {
    switch (wtype) {
        case WALL_DOOR:       return (ui_lang == LANG_JA) ? "扉" : "Door";
        case WALL_LOCKED:     return (ui_lang == LANG_JA) ? "鍵付き扉" : "Locked Door";
        case WALL_SECRET:     return (ui_lang == LANG_JA) ? "隠し扉" : "Secret Door";
        case WALL_GRATE:      return (ui_lang == LANG_JA) ? "鉄格子" : "Grate";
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

static void handle_wall_secondary_action(int gx, int gy, int dir, int px, int py) {
    (void)px;
    (void)py;
    if (get_cell_wall(&map.grid[map.cur_floor][gy][gx], dir) != WALL_NONE) {
        history_push();
        set_wall_edge(map.cur_floor, gx, gy, dir, WALL_NONE);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "壁を削除しました" : "Wall deleted");
        needs_redraw = true;
    }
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
    if (last_grid_cell_px <= 0 || input_mode != INPUT_NONE) {
        clear_hover();
        return;
    }
    int sz = map.size;
    int cell_px = last_grid_cell_px;
    int grid_px = sz * cell_px;
    int rx = mx - last_grid_ox;
    int ry = my - last_grid_oy;

    if (rx < 0 || ry < 0 || rx >= grid_px || ry >= grid_px) {
        clear_hover();
        return;
    }

    int gx = rx / cell_px;
    int gy = sz - 1 - (ry / cell_px);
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


static int fullscreen_stage = 0; /* 0:通常, 1:全画面 */
#ifdef __EMSCRIPTEN__
static bool header_adjust_mode = false; /* hキー: ヘッダー上部余白調整モード */
static int header_top_pad = 0;          /* ヘッダー追加上部余白 (px: -60〜160) */

static void save_web_prefs(void) {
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

static void load_web_last_file(void) {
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

static void load_web_prefs(void) {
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
    if (loaded_down_mode >= 0 && loaded_down_mode < FP_DOWN_MODE_COUNT) {
        fp_down_mode = loaded_down_mode;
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

static FileListItem file_list[MAX_FILE_LIST];
static int file_list_count = 0;
static int file_list_sel = 0;
static int reset_menu_sel = 0;
static int size_menu_sel = 0;

#define MAX_DUNGEONS 20

typedef struct {
    char name[DUNGEON_NAME_LEN];
    int size;
    int cur_floor;
} DungeonHeader;

static DungeonHeader dungeon_headers[MAX_DUNGEONS];
static int dungeon_count = 1;
static int active_dungeon_idx = 0;

/* 2キー サブメニュー・操作用ステート */
enum {
    DMENU_MAIN = 0,
    DMENU_SWITCH,
    DMENU_DELETE,
    DMENU_REORDER_SRC,
    DMENU_REORDER_DST,
    DMENU_COPY_SRC,
    DMENU_COPY_DST_FILE,
    DMENU_MOVE_SRC,
    DMENU_MOVE_DST_FILE
};
static int dmenu_stage = DMENU_MAIN;
static int dmenu_sel = 0;
static int dmenu_src_idx = 0;
static int dmenu_reorder_step = 0;
static int dmenu_reorder_list[MAX_DUNGEONS];
static bool dmenu_reorder_used[MAX_DUNGEONS];
static char dmenu_target_file[512] = "";


static const char *DIR_CHARS = "NESW";
static const char *DIR_NAMES_JA[] = { "北 (N)", "東 (E)", "南 (S)", "西 (W)" };
static const char *DIR_NAMES_EN[] = { "North (N)", "East (E)", "South (S)", "West (W)" };

static const char *PENDING_NAMES_EN[] = {
    "None",
    "Door / Secret (d)",
    "One-Way (o)",
    "Grate (i)",
    "Conveyor (c)",
    "Barred Door (b)",
    "Locked Door (l)"
};

static const char *PENDING_NAMES_JA[] = {
    "なし",
    "扉 / 隠し扉 (d)",
    "一方通行 (o)",
    "鉄格子 (i)",
    "コンベア (c)",
    "閂扉 (b)",
    "鍵付き扉 (l)"
};

static const char *TILE_NAMES_EN[] = {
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

static const char *TILE_NAMES_JA[] = {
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

static const ThemePalette *cur_theme(void) {
    return &THEMES[ui_theme % THEME_MAX];
}

/* ループマップ上の最短相対移動量を算出 */
static int calc_shortest_delta(int from, int to, int sz) {
    int d = (to - from) % sz;
    if (d < 0) d += sz;
    if (d > sz / 2) d -= sz;
    return d;
}

static int get_conveyor_dir(uint8_t tile) {
    if (tile == TILE_CONV_N) return DIR_N;
    if (tile == TILE_CONV_E) return DIR_E;
    if (tile == TILE_CONV_S) return DIR_S;
    if (tile == TILE_CONV_W) return DIR_W;
    return -1;
}

static bool has_valid_warp_dest(int f, int x, int y) {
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
#define TILE_SPR_16 35
#define TILE_SPR_20 28
#define TILE_SPR_24 23
#define TILE_SPR_MAX 40

typedef struct {
    bool active;
    uint8_t px16[TILE_SPR_16][TILE_SPR_16]; /* 0:透明, 1..216:Webセーフカラー */
    uint8_t px20[TILE_SPR_20][TILE_SPR_20];
    uint8_t px24[TILE_SPR_24][TILE_SPR_24];
} TileIconDef;

static inline RgbColor websafe_color(uint8_t idx) {
    if (idx == 0 || idx > 216) {
        RgbColor z = {0, 0, 0};
        return z;
    }
    int k = (int)idx - 1;
    RgbColor c = {
        (uint8_t)((k / 36) * 51),
        (uint8_t)(((k / 6) % 6) * 51),
        (uint8_t)((k % 6) * 51)
    };
    return c;
}

#include "tile_icons.h"

static const TileIconDef *get_tile_icon(uint8_t tile) {
    if (tile >= TILE_MAX || !TILE_ICONS[tile].active) return NULL;
    return &TILE_ICONS[tile];
}

static uint8_t sample_icon_pixel(const TileIconDef *icon, int spr_n, int rot, int r, int c) {
    int rr = r, cc = c;
    if (rot == 1) {
        rr = spr_n - 1 - c;
        cc = r;
    } else if (rot == 2) {
        rr = spr_n - 1 - r;
        cc = spr_n - 1 - c;
    } else if (rot == 3) {
        rr = c;
        cc = spr_n - 1 - r;
    }
    if (spr_n == TILE_SPR_16) return icon->px16[rr][cc];
    if (spr_n == TILE_SPR_20) return icon->px20[rr][cc];
    return icon->px24[rr][cc];
}

static void build_scale_lut(int src_n, int dst_n, int *pos_out, int *len_out) {
    if (dst_n == src_n) {
        for (int i = 0; i < src_n; i++) {
            pos_out[i] = i;
            len_out[i] = 1;
        }
        return;
    }
    for (int i = 0; i < src_n; i++) {
        int p0 = (i * dst_n) / src_n;
        int p1 = ((i + 1) * dst_n) / src_n;
        pos_out[i] = p0;
        len_out[i] = p1 - p0;
    }
}

static SDL_Renderer *g_ren;
static SDL_Texture *tile_tex_cache[TILE_MAX][4];
static int tile_tex_cache_px = 0;

static void clear_tile_tex_cache(void) {
    for (int t = 0; t < TILE_MAX; t++) {
        for (int rot = 0; rot < 4; rot++) {
            if (tile_tex_cache[t][rot]) {
                SDL_DestroyTexture(tile_tex_cache[t][rot]);
                tile_tex_cache[t][rot] = NULL;
            }
        }
    }
    tile_tex_cache_px = 0;
}

static void draw_tile_sprite_direct(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile) {
    const TileIconDef *icon = get_tile_icon(tile);
    if (!icon) return;

    int rot = get_conveyor_dir(tile);
    if (rot < 0) rot = 0;

    int inner = cell_px - 1;
    if (inner < 6) inner = 6;

    int src_n = TILE_SPR_24;
    if (inner >= 32) {
        src_n = TILE_SPR_16;
    } else if (inner >= 26) {
        src_n = TILE_SPR_20;
    }

    int px_lut[TILE_SPR_MAX], pw_lut[TILE_SPR_MAX];
    int py_lut[TILE_SPR_MAX], ph_lut[TILE_SPR_MAX];
    build_scale_lut(src_n, inner, px_lut, pw_lut);
    build_scale_lut(src_n, inner, py_lut, ph_lut);

    int ox = cell_x + 1;
    int oy = cell_y + 1;

    for (int r = 0; r < src_n; r++) {
        if (ph_lut[r] <= 0) continue;
        for (int c = 0; c < src_n; c++) {
            if (pw_lut[c] <= 0) continue;
            uint8_t idx = sample_icon_pixel(icon, src_n, rot, r, c);
            if (idx == 0 || idx > 216) continue;
            RgbColor col = websafe_color(idx);
            SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
            SDL_Rect pr = { ox + px_lut[c], oy + py_lut[r], pw_lut[c], ph_lut[r] };
            SDL_RenderFillRect(ren, &pr);
        }
    }
}

static void draw_tile_sprite(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile) {
    const TileIconDef *icon = get_tile_icon(tile);
    if (!icon) return;
    if (ren != g_ren) {
        draw_tile_sprite_direct(ren, cell_x, cell_y, cell_px, tile);
        return;
    }

    int rot = get_conveyor_dir(tile);
    if (rot < 0) rot = 0;

    int inner = cell_px - 1;
    if (inner < 6) inner = 6;

    if (tile_tex_cache_px != inner) {
        clear_tile_tex_cache();
        tile_tex_cache_px = inner;
    }

    SDL_Texture *tex = tile_tex_cache[tile][rot];
    if (!tex) {
        int src_n = TILE_SPR_24;
        if (inner >= 32) src_n = TILE_SPR_16;
        else if (inner >= 26) src_n = TILE_SPR_20;

        int px_lut[TILE_SPR_MAX], pw_lut[TILE_SPR_MAX];
        int py_lut[TILE_SPR_MAX], ph_lut[TILE_SPR_MAX];
        build_scale_lut(src_n, inner, px_lut, pw_lut);
        build_scale_lut(src_n, inner, py_lut, ph_lut);

        Uint32 fmt =
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
            SDL_PIXELFORMAT_RGBA8888;
#else
            SDL_PIXELFORMAT_ABGR8888;
#endif
        SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, inner, inner, 32, fmt);
        if (surf) {
            SDL_FillRect(surf, NULL, SDL_MapRGBA(surf->format, 0, 0, 0, 0));
            for (int r = 0; r < src_n; r++) {
                if (ph_lut[r] <= 0) continue;
                for (int c = 0; c < src_n; c++) {
                    if (pw_lut[c] <= 0) continue;
                    uint8_t idx = sample_icon_pixel(icon, src_n, rot, r, c);
                    if (idx == 0 || idx > 216) continue;
                    RgbColor col = websafe_color(idx);
                    SDL_Rect pr = { px_lut[c], py_lut[r], pw_lut[c], ph_lut[r] };
                    SDL_FillRect(surf, &pr, SDL_MapRGBA(surf->format, col.r, col.g, col.b, 255));
                }
            }
            tex = SDL_CreateTextureFromSurface(ren, surf);
            SDL_FreeSurface(surf);
            if (tex) {
                SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
                tile_tex_cache[tile][rot] = tex;
            }
        }
    }

    if (tex) {
        SDL_Rect dst = { cell_x + 1, cell_y + 1, inner, inner };
        SDL_RenderCopy(ren, tex, NULL, &dst);
    } else {
        draw_tile_sprite_direct(ren, cell_x, cell_y, cell_px, tile);
    }
}

static void draw_tile_sprite_alpha(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile, Uint8 alpha) {
    if (tile <= TILE_NONE || tile >= TILE_MAX) return;
    int rot = get_conveyor_dir(tile);
    if (rot < 0) rot = 0;
    int inner = cell_px - 1;
    if (inner < 6) inner = 6;
    if (tile_tex_cache_px != inner || !tile_tex_cache[tile][rot]) {
        /* キャッシュ未生成の場合に生成させるため一度通常描画ではなくテクスチャ生成経路を通す */
        SDL_Texture *dummy = tile_tex_cache[tile][rot];
        if (!dummy && ren == g_ren) {
            draw_tile_sprite(ren, cell_x, cell_y, cell_px, tile);
            return;
        }
    }
    SDL_Texture *tex = tile_tex_cache[tile][rot];
    if (tex) {
        SDL_SetTextureAlphaMod(tex, alpha);
        SDL_Rect dst = { cell_x + 1, cell_y + 1, inner, inner };
        SDL_RenderCopy(ren, tex, NULL, &dst);
        SDL_SetTextureAlphaMod(tex, 255);
    }
}

static TTF_Font *open_best_font(int ptsize) {
#ifdef __EMSCRIPTEN__
    return TTF_OpenFont("font.ttf", ptsize);
#else
    /* 1. 実行ファイルと同じディレクトリの font.ttf を最優先 */
    char *base_path = SDL_GetBasePath();
    if (base_path) {
        char local_path[1024];
        snprintf(local_path, sizeof(local_path), "%sfont.ttf", base_path);
        SDL_free(base_path);
        TTF_Font *f = TTF_OpenFont(local_path, ptsize);
        if (f) return f;
    }
    /* 2. カレントディレクトリの font.ttf */
    {
        TTF_Font *f = TTF_OpenFont("font.ttf", ptsize);
        if (f) return f;
    }
    /* 3. フォールバック用システムフォント */
    const char *candidates[] = {
#ifdef _WIN32
        "C:\\Windows\\Fonts\\meiryo.ttc",
        "C:\\Windows\\Fonts\\msgothic.ttc",
#else
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/fonts-japanese-gothic.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
#endif
        NULL
    };
    for (int i = 0; candidates[i] != NULL; i++) {
        TTF_Font *f = TTF_OpenFont(candidates[i], ptsize);
        if (f) return f;
    }
    return NULL;
#endif
}

static void update_fonts_for_size(int win_w, int win_h, bool portrait) {
    int base = win_h / 42;
    if (portrait) {
        int w_base = win_w / 30;
        if (w_base < base) base = w_base;
    }
    if (base < 10) base = 10;
    if (base > 28) base = 28;
    if (base == loaded_font_base && font_xs && font_sm && font_md) return;

    if (font_xs) TTF_CloseFont(font_xs);
    if (font_sm) TTF_CloseFont(font_sm);
    if (font_md) TTF_CloseFont(font_md);

    font_xs = open_best_font((base * 11) / 14);
    font_sm = open_best_font(base);
    font_md = open_best_font((base * 18) / 14);
    loaded_font_base = base;
}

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
static void mark_clean(void) {
    map_dirty = false;
    saved_undo_pos = undo_pos;
}

static void history_clear(void) {
    undo_count = 0;
    undo_pos = 0;
    saved_undo_pos = 0;
    map_dirty = false;
}

static void history_push(void) {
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

static void extract_display_name(const char *filepath, char *out, size_t out_sz) {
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

#ifndef __EMSCRIPTEN__
static char custom_save_dir[512] = "";

static void get_dir_config_path(char *out, size_t out_sz) {
    char *base_path = SDL_GetBasePath();
    if (base_path) {
        snprintf(out, out_sz, "%skgmap_dir.cfg", base_path);
        SDL_free(base_path);
    } else {
        snprintf(out, out_sz, "kgmap_dir.cfg");
    }
}

static bool is_valid_directory(const char *path) {
    if (!path || !path[0]) return false;
    if (strcmp(path, ".") == 0) return true;
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(path);
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) != 0);
#else
    DIR *dp = opendir(path);
    if (dp) {
        closedir(dp);
        return true;
    }
    return false;
#endif
}

static void expand_dir_path(const char *raw, char *out, size_t out_sz) {
    if (!raw || !raw[0]) {
        snprintf(out, out_sz, ".");
        return;
    }
    if (raw[0] == '~' && (raw[1] == '/' || raw[1] == '\\' || raw[1] == '\0')) {
        const char *home = getenv("HOME");
#ifdef _WIN32
        if (!home || !home[0]) home = getenv("USERPROFILE");
#endif
        if (home && home[0]) {
            snprintf(out, out_sz, "%s%s", home, raw + 1);
        } else {
            snprintf(out, out_sz, "%s", raw);
        }
    } else {
        snprintf(out, out_sz, "%s", raw);
    }
    size_t len = strlen(out);
    while (len > 1 && (out[len - 1] == '/' || out[len - 1] == '\\')) {
#ifdef _WIN32
        if (len == 3 && out[1] == ':') break;
#endif
        out[--len] = '\0';
    }
}

static char last_used_file[512] = "";

static void save_dir_config(void) {
    char cfg_path[1024];
    get_dir_config_path(cfg_path, sizeof(cfg_path));
    FILE *fp = fopen(cfg_path, "w");
    if (!fp) return;
    fprintf(fp, "%s\n", (custom_save_dir[0] != '\0') ? custom_save_dir : ".");
    fprintf(fp, "%s\n", last_used_file);
    fprintf(fp, "THEME=%d\n", ui_theme);
    fprintf(fp, "LANG=%d\n", ui_lang);
    fprintf(fp, "FP_DOWN_MODE=%d\n", fp_down_mode);
    fprintf(fp, "FP_3D_VIEW=%d\n", !fp_show_help ? 1 : 0);
    fclose(fp);
}

static void record_last_used_file(const char *filepath) {
    if (!filepath || !filepath[0]) return;
    snprintf(last_used_file, sizeof(last_used_file), "%s", filepath);
    save_dir_config();
}

static void load_dir_config(void) {
    custom_save_dir[0] = '\0';
    last_used_file[0] = '\0';
    char cfg_path[1024];
    get_dir_config_path(cfg_path, sizeof(cfg_path));
    FILE *fp = fopen(cfg_path, "r");
    if (!fp) return;
    char line[512];
    int line_idx = 0;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        int v = 0;
        if (sscanf(line, "THEME=%d", &v) == 1) {
            if (v >= 0 && v < THEME_MAX) ui_theme = v;
        } else if (sscanf(line, "LANG=%d", &v) == 1) {
            if (v == LANG_EN || v == LANG_JA) ui_lang = v;
        } else if (sscanf(line, "FP_DOWN_MODE=%d", &v) == 1) {
            if (v >= 0 && v < FP_DOWN_MODE_COUNT) fp_down_mode = v;
        } else if (sscanf(line, "FP_DOWN_TURNS=%d", &v) == 1) {
            fp_down_mode = (v != 0) ? FP_DOWN_TURN_ONLY : FP_DOWN_STRAFE_BACK;
        } else if (sscanf(line, "FP_3D_VIEW=%d", &v) == 1) {
            fp_show_help = (v == 0);
        } else if (line_idx == 0) {
            char expanded[512];
            expand_dir_path(line, expanded, sizeof(expanded));
            if (expanded[0] != '\0' && strcmp(expanded, ".") != 0) {
                if (is_valid_directory(expanded)) {
                    snprintf(custom_save_dir, sizeof(custom_save_dir), "%s", expanded);
                }
            }
        } else if (line_idx == 1) {
            if (line[0] != '\0') {
                snprintf(last_used_file, sizeof(last_used_file), "%s", line);
            }
        }
        line_idx++;
    }
    fclose(fp);
}
#endif

static void get_save_dir(char *out_dir, size_t out_sz) {
#ifdef __EMSCRIPTEN__
    snprintf(out_dir, out_sz, "/save");
#else
    if (custom_save_dir[0] != '\0' && is_valid_directory(custom_save_dir)) {
        snprintf(out_dir, out_sz, "%s", custom_save_dir);
    } else {
        snprintf(out_dir, out_sz, ".");
    }
#endif
}

static void normalize_filepath(const char *raw_name, char *out, size_t out_sz) {
    char name[256];
    snprintf(name, sizeof(name), "%s", raw_name);

    const char *slash = strrchr(name, '/');
    const char *bslash = strrchr(name, '\\');
    const char *base = slash > bslash ? slash + 1 : (bslash ? bslash + 1 : name);
    if (base[0] != '\0' && strchr(base, '.') == NULL) {
        size_t len = strlen(name);
        if (len + 4 < sizeof(name)) strcat(name, ".kgm");
    }

#ifdef __EMSCRIPTEN__
    if (name[0] != '/') {
        snprintf(out, out_sz, "/save/%s", name);
        return;
    }
#else
    bool has_path = (strchr(name, '/') != NULL || strchr(name, '\\') != NULL ||
                     (isalpha((unsigned char)name[0]) && name[1] == ':'));
    if (!has_path) {
        char sdir[512];
        get_save_dir(sdir, sizeof(sdir));
        if (strcmp(sdir, ".") != 0) {
#ifdef _WIN32
            snprintf(out, out_sz, "%.250s\\%.250s", sdir, name);
#else
            snprintf(out, out_sz, "%.250s/%.250s", sdir, name);
#endif
            return;
        }
    }
#endif
    snprintf(out, out_sz, "%s", name);
}

static void peek_dungeon_name(const char *filepath, char *out_name, size_t out_sz) {
    out_name[0] = '\0';
    FILE *fp = fopen(filepath, "r");
    if (!fp) return;
    char line[512];
    char first_name[DUNGEON_NAME_LEN] = "";
    int d_cnt = 0;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "DUNGEON ", 8) == 0) {
            d_cnt++;
        } else if (strncmp(line, "NAME ", 5) == 0 && first_name[0] == '\0') {
            snprintf(first_name, sizeof(first_name), "%.127s", line + 5);
        } else if (line[0] == 'C' && line[1] == ' ' && d_cnt <= 1) {
            break;
        }
    }
    fclose(fp);
    if (first_name[0] != '\0') {
        if (d_cnt > 1) {
            snprintf(out_name, out_sz, "%s (+%d)", first_name, d_cnt - 1);
        } else {
            snprintf(out_name, out_sz, "%s", first_name);
        }
    }
}

static int cmp_file_item(const void *a, const void *b) {
    const FileListItem *fa = (const FileListItem *)a;
    const FileListItem *fb = (const FileListItem *)b;
    return strcmp(fa->base_name, fb->base_name);
}

static void scan_saved_files(void) {
    file_list_count = 0;
    file_list_sel = 0;

    char dir_path[512];
    get_save_dir(dir_path, sizeof(dir_path));

#ifdef _WIN32
    char pattern[600];
    snprintf(pattern, sizeof(pattern), "%s\\*.kgm", dir_path);
    WIN32_FIND_DATAA ffd;
    HANDLE hFind = FindFirstFileA(pattern, &ffd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                if (file_list_count < MAX_FILE_LIST) {
                    FileListItem *it = &file_list[file_list_count++];
                    extract_display_name(ffd.cFileName, it->base_name, sizeof(it->base_name));
                    char fullp[1024];
                    snprintf(fullp, sizeof(fullp), "%s\\%s", dir_path, ffd.cFileName);
                    peek_dungeon_name(fullp, it->dungeon_name, sizeof(it->dungeon_name));
                }
            }
        } while (FindNextFileA(hFind, &ffd));
        FindClose(hFind);
    }
#else
    DIR *dp = opendir(dir_path);
    if (dp) {
        struct dirent *ent;
        while ((ent = readdir(dp)) != NULL) {
            size_t len = strlen(ent->d_name);
            if (len >= 5 &&
                tolower((unsigned char)ent->d_name[len - 4]) == '.' &&
                tolower((unsigned char)ent->d_name[len - 3]) == 'k' &&
                tolower((unsigned char)ent->d_name[len - 2]) == 'g' &&
                tolower((unsigned char)ent->d_name[len - 1]) == 'm') {
                if (file_list_count < MAX_FILE_LIST) {
                    FileListItem *it = &file_list[file_list_count++];
                    extract_display_name(ent->d_name, it->base_name, sizeof(it->base_name));
                    char fullp[1024];
                    size_t dlen = strlen(dir_path);
                    if (dlen > 0 && dir_path[dlen - 1] == '/') {
                        snprintf(fullp, sizeof(fullp), "%s%s", dir_path, ent->d_name);
                    } else {
                        snprintf(fullp, sizeof(fullp), "%s/%s", dir_path, ent->d_name);
                    }
                    peek_dungeon_name(fullp, it->dungeon_name, sizeof(it->dungeon_name));
                }
            }
        }
        closedir(dp);
    }
#endif

    if (file_list_count > 1) {
        qsort(file_list, file_list_count, sizeof(FileListItem), cmp_file_item);
    }

    char cur_disp[128];
    extract_display_name(current_file, cur_disp, sizeof(cur_disp));
    for (int i = 0; i < file_list_count; i++) {
        if (strcmp(file_list[i].base_name, cur_disp) == 0) {
            file_list_sel = i;
            break;
        }
    }
}

void init_map(int size) {
    memset(&map, 0, sizeof(MapData));
    snprintf(map.dungeon_name, DUNGEON_NAME_LEN, "Untitled Dungeon");
    map.size = size;
    map.cur_floor = 0;
    map.cx = 0;
    map.cy = 0;
    map.dir = DIR_N;
}

static void reset_dungeon_headers_single(void) {
    dungeon_count = 1;
    active_dungeon_idx = 0;
    snprintf(dungeon_headers[0].name, DUNGEON_NAME_LEN, "%s", map.dungeon_name);
    dungeon_headers[0].size = map.size;
    dungeon_headers[0].cur_floor = map.cur_floor;
}

static void sync_active_dungeon_header(void) {
    if (dungeon_count < 1) dungeon_count = 1;
    if (active_dungeon_idx < 0) active_dungeon_idx = 0;
    if (active_dungeon_idx >= dungeon_count) active_dungeon_idx = dungeon_count - 1;
    snprintf(dungeon_headers[active_dungeon_idx].name, DUNGEON_NAME_LEN, "%s", map.dungeon_name);
    dungeon_headers[active_dungeon_idx].size = map.size;
    dungeon_headers[active_dungeon_idx].cur_floor = map.cur_floor;
}

static void write_single_map_body(FILE *fp, const MapData *m) {
    fprintf(fp, "NAME %s\n", m->dungeon_name);
    fprintf(fp, "SIZE %d\n", m->size);
    fprintf(fp, "FLOOR %d\n", m->cur_floor);
    fprintf(fp, "CURSOR %d %d %d\n", m->cx, m->cy, m->dir);

    for (int f = 0; f < MAX_FLOORS; f++) {
        for (int y = 0; y < MAX_SIZE; y++) {
            for (int x = 0; x < MAX_SIZE; x++) {
                const Cell *c = &m->grid[f][y][x];
                if (c->n || c->s || c->w || c->e || c->tile || c->visited || c->memo[0]) {
                    fprintf(fp, "C %d %d %d %u %u %u %u %u %u %s\n",
                            f, x, y, c->n, c->s, c->w, c->e, c->tile, c->visited, c->memo);
                }
            }
        }
    }
    for (int f = 0; f < MAX_FLOORS; f++) {
        for (int y = 0; y < MAX_SIZE; y++) {
            for (int x = 0; x < MAX_SIZE; x++) {
                const WarpDest *wd = &m->warps[f][y][x];
                if (wd->active && m->grid[f][y][x].tile == TILE_WARP) {
                    fprintf(fp, "WARP %d %d %d %u %u\n",
                            f, x, y, wd->dest_x, wd->dest_y);
                }
            }
        }
    }
}

static void parse_map_line(MapData *m, int fmt_ver, const char *line) {
    int a, b, c_val, dx, dy;
    unsigned int n, s, w, e, t, v;
    if (strncmp(line, "NAME ", 5) == 0) {
        snprintf(m->dungeon_name, DUNGEON_NAME_LEN, "%.127s", line + 5);
    } else if (sscanf(line, "SIZE %d", &a) == 1) {
        if (a == 16 || a == 20 || a == 24) m->size = a;
    } else if (sscanf(line, "FLOOR %d", &a) == 1) {
        if (a >= 0 && a < MAX_FLOORS) m->cur_floor = a;
    } else if (strncmp(line, "CURSOR ", 7) == 0) {
        int d_val = DIR_N;
        int cnt = sscanf(line + 7, "%d %d %d", &a, &b, &d_val);
        if (cnt >= 2) {
            m->cx = a;
            m->cy = b;
            if (cnt == 3 && d_val >= 0 && d_val < 4) m->dir = d_val;
        }
    } else if (strncmp(line, "WARP ", 5) == 0) {
        if (sscanf(line + 5, "%d %d %d %d %d", &a, &b, &c_val, &dx, &dy) == 5) {
            if (a >= 0 && a < MAX_FLOORS &&
                b >= 0 && b < MAX_SIZE && c_val >= 0 && c_val < MAX_SIZE &&
                dx >= 0 && dx < MAX_SIZE && dy >= 0 && dy < MAX_SIZE) {
                m->warps[a][c_val][b].active = 1;
                m->warps[a][c_val][b].dest_x = (uint8_t)dx;
                m->warps[a][c_val][b].dest_y = (uint8_t)dy;
            }
        }
    } else if (line[0] == 'C' && line[1] == ' ') {
        int pos = 0;
        if (fmt_ver >= 2) {
            if (sscanf(line, "C %d %d %d %u %u %u %u %u %u%n",
                       &a, &b, &c_val, &n, &s, &w, &e, &t, &v, &pos) == 9) {
                if (a >= 0 && a < MAX_FLOORS && b >= 0 && b < MAX_SIZE && c_val >= 0 && c_val < MAX_SIZE) {
                    Cell *cell = &m->grid[a][c_val][b];
                    cell->n = (uint8_t)n;
                    cell->s = (uint8_t)s;
                    cell->w = (uint8_t)w;
                    cell->e = (uint8_t)e;
                    cell->tile = (uint8_t)(t < (unsigned int)TILE_MAX ? t : (unsigned int)TILE_NONE);
                    cell->visited = (uint8_t)(v ? 1 : 0);
                    if (line[pos] == ' ') {
                        snprintf(cell->memo, MEMO_LEN, "%.127s", line + pos + 1);
                    }
                }
            }
        } else {
            if (sscanf(line, "C %d %d %d %u %u %u %u %u%n",
                       &a, &b, &c_val, &n, &s, &w, &e, &t, &pos) == 8) {
                if (a >= 0 && a < MAX_FLOORS && b >= 0 && b < MAX_SIZE && c_val >= 0 && c_val < MAX_SIZE) {
                    Cell *cell = &m->grid[a][c_val][b];
                    cell->n = (uint8_t)n;
                    cell->s = (uint8_t)s;
                    cell->w = (uint8_t)w;
                    cell->e = (uint8_t)e;
                    if (t == 1) {
                        cell->visited = 1;
                        cell->tile = TILE_NONE;
                    } else if (t > 1 && (t - 1) < (unsigned int)TILE_MAX) {
                        cell->tile = (uint8_t)(t - 1);
                    }
                    if (line[pos] == ' ') {
                        snprintf(cell->memo, MEMO_LEN, "%.127s", line + pos + 1);
                    }
                }
            }
        }
    }
}

/* ファイル内の全ダンジョンヘッダ一覧のみを軽量取得（マップ本体は読み込まない） */
static int scan_file_dungeon_headers(const char *filename, DungeonHeader *out_hdrs, int max_hdrs, int *out_active) {
    if (out_active) *out_active = 0;
    FILE *fp = fopen(filename, "r");
    if (!fp) return 0;

    char line[512];
    size_t magic_len = strlen(FILE_MAGIC);
    if (!fgets(line, sizeof(line), fp) || strncmp(line, FILE_MAGIC, magic_len) != 0) {
        fclose(fp);
        return 0;
    }
    int fmt_ver = 1;
    sscanf(line + magic_len, "%d", &fmt_ver);

    if (fmt_ver < 5) {
        snprintf(out_hdrs[0].name, DUNGEON_NAME_LEN, "Untitled Dungeon");
        out_hdrs[0].size = 20;
        out_hdrs[0].cur_floor = 0;
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = '\0';
            int a = 0;
            if (strncmp(line, "NAME ", 5) == 0) {
                snprintf(out_hdrs[0].name, DUNGEON_NAME_LEN, "%.127s", line + 5);
            } else if (sscanf(line, "SIZE %d", &a) == 1) {
                if (a == 16 || a == 20 || a == 24) out_hdrs[0].size = a;
            } else if (sscanf(line, "FLOOR %d", &a) == 1) {
                if (a >= 0 && a < MAX_FLOORS) out_hdrs[0].cur_floor = a;
            }
        }
        fclose(fp);
        return 1;
    }

    int count = 0;
    int cur_idx = -1;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        int d_idx = 0, a = 0;
        if (sscanf(line, "ACTIVE %d", &a) == 1) {
            if (out_active) *out_active = a;
        } else if (sscanf(line, "DUNGEON %d", &d_idx) == 1) {
            if (count < max_hdrs) {
                cur_idx = count++;
                snprintf(out_hdrs[cur_idx].name, DUNGEON_NAME_LEN, "Dungeon %d", cur_idx + 1);
                out_hdrs[cur_idx].size = 20;
                out_hdrs[cur_idx].cur_floor = 0;
            } else {
                cur_idx = -1;
            }
        } else if (cur_idx >= 0) {
            if (strncmp(line, "NAME ", 5) == 0) {
                snprintf(out_hdrs[cur_idx].name, DUNGEON_NAME_LEN, "%.127s", line + 5);
            } else if (sscanf(line, "SIZE %d", &a) == 1) {
                if (a == 16 || a == 20 || a == 24) out_hdrs[cur_idx].size = a;
            } else if (sscanf(line, "FLOOR %d", &a) == 1) {
                if (a >= 0 && a < MAX_FLOORS) out_hdrs[cur_idx].cur_floor = a;
            }
        }
    }
    fclose(fp);
    return count;
}

/* ファイル内の特定インデックスの1ダンジョンだけを out_map に読み込む */
static bool load_single_dungeon_from_file(const char *filename, int target_idx, MapData *out_map) {
    FILE *fp = fopen(filename, "r");
    if (!fp) return false;

    char line[512];
    size_t magic_len = strlen(FILE_MAGIC);
    if (!fgets(line, sizeof(line), fp) || strncmp(line, FILE_MAGIC, magic_len) != 0) {
        fclose(fp);
        return false;
    }
    int fmt_ver = 1;
    sscanf(line + magic_len, "%d", &fmt_ver);

    memset(out_map, 0, sizeof(MapData));
    snprintf(out_map->dungeon_name, DUNGEON_NAME_LEN, "Untitled Dungeon");
    out_map->size = 20;
    out_map->cur_floor = 0;
    out_map->cx = 0;
    out_map->cy = 0;
    out_map->dir = DIR_N;

    if (fmt_ver < 5) {
        if (target_idx != 0) {
            fclose(fp);
            return false;
        }
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = '\0';
            parse_map_line(out_map, fmt_ver, line);
        }
        fclose(fp);
        if (out_map->size != 16 && out_map->size != 20 && out_map->size != 24) out_map->size = 20;
        if (out_map->cur_floor < 0 || out_map->cur_floor >= MAX_FLOORS) out_map->cur_floor = 0;
        if (out_map->cx < 0 || out_map->cx >= out_map->size) out_map->cx = 0;
        if (out_map->cy < 0 || out_map->cy >= out_map->size) out_map->cy = 0;
        if (out_map->dir < 0 || out_map->dir >= 4) out_map->dir = DIR_N;
        return true;
    }

    int cur_idx = -1;
    bool found = false;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        int d_idx = 0;
        if (sscanf(line, "DUNGEON %d", &d_idx) == 1) {
            cur_idx = d_idx;
            if (cur_idx == target_idx) found = true;
            else if (found) break;
        } else if (cur_idx == target_idx) {
            parse_map_line(out_map, fmt_ver, line);
        }
    }
    fclose(fp);
    if (out_map->size != 16 && out_map->size != 20 && out_map->size != 24) out_map->size = 20;
    if (out_map->cur_floor < 0 || out_map->cur_floor >= MAX_FLOORS) out_map->cur_floor = 0;
    if (out_map->cx < 0 || out_map->cx >= out_map->size) out_map->cx = 0;
    if (out_map->cy < 0 || out_map->cy >= out_map->size) out_map->cy = 0;
    if (out_map->dir < 0 || out_map->dir >= 4) out_map->dir = DIR_N;
    return found;
}

/* ファイルのテキスト行をダンジョン単位でストリームコピーしつつ、対象スロットの保存・追加・削除・並替を行う */
static bool rewrite_multi_dungeon_file(const char *src_filename, const char *dst_filename,
                                       int new_count, const int *order_map, int new_active_idx,
                                       int override_slot, const MapData *override_data) {
    char tmp_path[600];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", dst_filename);
    FILE *out = fopen(tmp_path, "w");
    if (!out) return false;

    fprintf(out, "%s 5\n", FILE_MAGIC);
    fprintf(out, "ACTIVE %d\n", new_active_idx);

    FILE *in = fopen(src_filename, "r");
    int src_ver = 1;
    if (in) {
        char first[512];
        size_t magic_len = strlen(FILE_MAGIC);
        if (fgets(first, sizeof(first), in) && strncmp(first, FILE_MAGIC, magic_len) == 0) {
            sscanf(first + magic_len, "%d", &src_ver);
        } else {
            fclose(in);
            in = NULL;
        }
    }

    for (int out_slot = 0; out_slot < new_count; out_slot++) {
        fprintf(out, "DUNGEON %d\n", out_slot);
        int src_slot = order_map[out_slot];
        if (src_slot == override_slot && override_data != NULL) {
            write_single_map_body(out, override_data);
            continue;
        }
        if (!in || src_slot < 0) {
            MapData *empty_m = (MapData *)calloc(1, sizeof(MapData));
            if (empty_m) {
                snprintf(empty_m->dungeon_name, DUNGEON_NAME_LEN, "Dungeon %d", out_slot + 1);
                empty_m->size = 20;
                empty_m->dir = DIR_N;
                write_single_map_body(out, empty_m);
                free(empty_m);
            }
            continue;
        }

        rewind(in);
        char line[512];
        fgets(line, sizeof(line), in); /* header */
        if (src_ver < 5) {
            if (src_slot == 0) {
                while (fgets(line, sizeof(line), in)) {
                    line[strcspn(line, "\r\n")] = '\0';
                    if (line[0] != '\0') fprintf(out, "%s\n", line);
                }
            }
        } else {
            int cur_d = -1;
            while (fgets(line, sizeof(line), in)) {
                line[strcspn(line, "\r\n")] = '\0';
                int d_idx = 0;
                if (sscanf(line, "DUNGEON %d", &d_idx) == 1) {
                    cur_d = d_idx;
                    if (cur_d > src_slot) break;
                } else if (cur_d == src_slot) {
                    if (strncmp(line, "ACTIVE ", 7) != 0 && line[0] != '\0') {
                        fprintf(out, "%s\n", line);
                    }
                }
            }
        }
    }

    if (in) fclose(in);
    fclose(out);

#ifdef _WIN32
    if (!MoveFileExA(tmp_path, dst_filename, MOVEFILE_REPLACE_EXISTING)) {
        remove(tmp_path);
        return false;
    }
#else
    if (rename(tmp_path, dst_filename) != 0) {
        remove(tmp_path);
        return false;
    }
#endif
#ifdef __EMSCRIPTEN__
    if (!g_exiting_web) {
        EM_ASM({
            if (typeof FS !== 'undefined' && FS.syncfs) {
                FS.syncfs(false, function(err) { if (err) console.error('IDBFS save error:', err); });
            }
        });
    }
#endif
    return true;
}

void save_map(const char *filename) {
    char disp[128];
    extract_display_name(filename, disp, sizeof(disp));
    sync_active_dungeon_header();

    int order[MAX_DUNGEONS];
    for (int i = 0; i < dungeon_count; i++) order[i] = i;

    if (!rewrite_multi_dungeon_file(filename, filename, dungeon_count, order,
                                    active_dungeon_idx, active_dungeon_idx, &map)) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "保存失敗: %s" : "Save failed: %s", disp);
        return;
    }
    mark_clean();
#ifdef __EMSCRIPTEN__
    save_web_prefs();
#else
    record_last_used_file(filename);
#endif
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "保存完了: %s (#%d/%d)" : "Saved: %s (#%d/%d)",
             disp, active_dungeon_idx + 1, dungeon_count);
}


#ifdef __EMSCRIPTEN__
EM_JS(void, web_trigger_binary_export, (const char *path_ptr, const char *filename_ptr, const char *mime_ptr), {
    var path = UTF8ToString(path_ptr);
    var fname = UTF8ToString(filename_ptr);
    var mime = UTF8ToString(mime_ptr);
    try {
        var data = FS.readFile(path);
        var blob = new Blob([data], { type: mime });
        var url = URL.createObjectURL(blob);
        var a = document.createElement('a');
        a.href = url;
        a.download = fname;
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
    } catch (e) {
        console.error('Export failed:', e);
    }
});

static void export_current_kgm(void) {
    save_map(current_file);
    char disp[128];
    extract_display_name(current_file, disp, sizeof(disp));
    char dl_name[140];
    snprintf(dl_name, sizeof(dl_name), "%s.kgm", disp);
    web_trigger_binary_export(current_file, dl_name, "text/plain;charset=utf-8");
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "エクスポートしました: %s" : "Exported: %s", dl_name);
}

void load_map(const char *filename);
static void export_floor_png(void);
static void perform_file_rename(const char *new_raw);

EMSCRIPTEN_KEEPALIVE
void on_web_import_complete(const char *virtual_path) {
    if (!virtual_path || !virtual_path[0]) return;
    snprintf(current_file, sizeof(current_file), "%s", virtual_path);
    load_map(current_file);
    EM_ASM({
        if (typeof FS !== 'undefined' && FS.syncfs) {
            FS.syncfs(false, function(err) { if (err) console.error('IDBFS save error:', err); });
        }
    });
    needs_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
void on_web_export_request(void) {
    export_current_kgm();
    needs_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
void on_web_export_png_request(void) {
    export_floor_png();
    needs_redraw = true;
}

static void web_open_text_input(const char *label, const char *initial) {
    web_ime_active = true;
    snprintf(input_buf, sizeof(input_buf), "%s",
             ui_lang == LANG_JA ? "(上部入力欄で入力中)" : "(Typing in top bar)");
    EM_ASM({
        if (typeof kgmOpenImeInput === 'function') {
            kgmOpenImeInput(UTF8ToString($0), UTF8ToString($1));
        }
    }, label, initial ? initial : "");
    needs_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
void on_web_text_submit(const char *text) {
    const char *src_str = text ? text : "";
    web_ime_active = false;
    if (input_mode == INPUT_MEMO) {
        Cell *c = &map.grid[map.cur_floor][map.cy][map.cx];
        char next_memo[MEMO_LEN];
        snprintf(next_memo, MEMO_LEN, "%.127s", src_str);
        if (strcmp(c->memo, next_memo) != 0) {
            history_push();
            snprintf(c->memo, MEMO_LEN, "%.127s", next_memo);
        }
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "メモを更新しました" : "Memo updated");
        input_mode = INPUT_NONE;
    } else if (input_mode == INPUT_DUNGEON_NAME) {
        if (src_str[0] != '\0') {
            char next_name[DUNGEON_NAME_LEN];
            snprintf(next_name, DUNGEON_NAME_LEN, "%.127s", src_str);
            if (strcmp(map.dungeon_name, next_name) != 0) {
                history_push();
                snprintf(map.dungeon_name, DUNGEON_NAME_LEN, "%.127s", next_name);
                sync_active_dungeon_header();
            }
        }
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "ダンジョン名を更新しました" : "Dungeon name updated");
        input_mode = INPUT_NONE;
    } else if (input_mode == INPUT_SAVE_AS) {
        if (src_str[0] != '\0') {
            normalize_filepath(src_str, current_file, sizeof(current_file));
            save_map(current_file);
        }
        input_mode = INPUT_NONE;
    } else if (input_mode == INPUT_LOAD_AS) {
        if (src_str[0] != '\0') {
            normalize_filepath(src_str, current_file, sizeof(current_file));
            load_map(current_file);
        }
        input_mode = INPUT_NONE;
    } else if (input_mode == INPUT_RENAME_FILE) {
        perform_file_rename(src_str);
        needs_redraw = true;
        return;
    } else {
        input_mode = INPUT_NONE;
    }
    input_buf[0] = '\0';
    composition_buf[0] = '\0';
    needs_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
void on_web_text_cancel(void) {
    web_ime_active = false;
    if (input_mode == INPUT_RENAME_FILE) {
        input_mode = INPUT_LOAD_AS;
        if (file_list_count > 0 && file_list_sel < file_list_count) {
            snprintf(input_buf, sizeof(input_buf), "%s", file_list[file_list_sel].base_name);
        } else {
            input_buf[0] = '\0';
        }
    } else if (input_mode == INPUT_LOAD_AS) {
        scan_saved_files();
    } else {
        input_mode = INPUT_NONE;
        input_buf[0] = '\0';
    }
    composition_buf[0] = '\0';
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "キャンセルしました" : "Canceled");
    needs_redraw = true;
}

EMSCRIPTEN_KEEPALIVE
void on_web_idbfs_ready(void) {
    load_web_prefs();
    load_web_last_file();
    load_map(current_file);
    needs_redraw = true;
}
#endif

void load_map(const char *filename) {
    char disp[128];
    extract_display_name(filename, disp, sizeof(disp));

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        init_map(20);
        reset_dungeon_headers_single();
        history_clear();
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "新規作成: %s" : "New file: %s", disp);
        return;
    }
    char line[512];
    size_t magic_len = strlen(FILE_MAGIC);
    if (!fgets(line, sizeof(line), fp) || strncmp(line, FILE_MAGIC, magic_len) != 0) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "形式エラー: %s" : "Invalid format: %s", disp);
        fclose(fp);
        return;
    }
    fclose(fp);

    int saved_active = 0;
    int cnt = scan_file_dungeon_headers(filename, dungeon_headers, MAX_DUNGEONS, &saved_active);
    if (cnt <= 0) {
        init_map(20);
        reset_dungeon_headers_single();
        history_clear();
        return;
    }
    dungeon_count = cnt;
    if (saved_active < 0 || saved_active >= dungeon_count) saved_active = 0;
    active_dungeon_idx = saved_active;

    if (!load_single_dungeon_from_file(filename, active_dungeon_idx, &map)) {
        init_map(20);
    }
    sync_active_dungeon_header();
    history_clear();
#ifdef __EMSCRIPTEN__
    save_web_prefs();
#else
    record_last_used_file(filename);
#endif
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "読込完了: %s (#%d/%d)" : "Loaded: %s (#%d/%d)",
             disp, active_dungeon_idx + 1, dungeon_count);
}

static void perform_file_rename(const char *new_raw) {
    if (!new_raw || !new_raw[0]) {
        input_mode = INPUT_LOAD_AS;
        if (file_list_count > 0 && file_list_sel < file_list_count) {
            snprintf(input_buf, sizeof(input_buf), "%s", file_list[file_list_sel].base_name);
        }
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "キャンセルしました" : "Canceled");
        return;
    }

    char new_path[512];
    normalize_filepath(new_raw, new_path, sizeof(new_path));
    if (strcmp(new_path, rename_src_path) == 0) {
        input_mode = INPUT_LOAD_AS;
        snprintf(input_buf, sizeof(input_buf), "%s", rename_src_disp);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "ファイル名は変更されませんでした" : "Filename unchanged");
        return;
    }

    FILE *chk = fopen(new_path, "r");
    if (chk) {
        fclose(chk);
        input_mode = INPUT_LOAD_AS;
        snprintf(input_buf, sizeof(input_buf), "%s", rename_src_disp);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "エラー: 同名ファイルが既に存在します" : "Error: File already exists");
        return;
    }

    if (rename(rename_src_path, new_path) == 0) {
        char new_disp[128];
        extract_display_name(new_path, new_disp, sizeof(new_disp));
        if (strcmp(current_file, rename_src_path) == 0) {
            snprintf(current_file, sizeof(current_file), "%s", new_path);
#ifdef __EMSCRIPTEN__
            save_web_prefs();
#else
            record_last_used_file(current_file);
#endif
        }
#ifdef __EMSCRIPTEN__
        EM_ASM({
            if (typeof FS !== 'undefined' && FS.syncfs) {
                FS.syncfs(false, function(err) { if (err) console.error('IDBFS rename sync error:', err); });
            }
        });
#endif
        scan_saved_files();
        for (int i = 0; i < file_list_count; i++) {
            if (strcmp(file_list[i].base_name, new_disp) == 0) {
                file_list_sel = i;
                break;
            }
        }
        snprintf(input_buf, sizeof(input_buf), "%s", new_disp);
        input_mode = INPUT_LOAD_AS;
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "ファイル名を変更しました: %s" : "Renamed file: %s", new_disp);
    } else {
        input_mode = INPUT_LOAD_AS;
        snprintf(input_buf, sizeof(input_buf), "%s", rename_src_disp);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "ファイル名の変更に失敗しました" : "Rename failed");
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

static uint8_t get_cell_wall(const Cell *c, int abs_dir) {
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
        target = WALL_GRATE;
        placed_ja = "鉄格子";
        placed_en = "Grate";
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

#define SHRUNK_FONT_MIN_PT 8
#define SHRUNK_FONT_MAX_PT 32
static TTF_Font *shrunk_font_cache[SHRUNK_FONT_MAX_PT + 1] = { NULL };

static void free_shrunk_font_cache(void) {
    for (int pt = SHRUNK_FONT_MIN_PT; pt <= SHRUNK_FONT_MAX_PT; pt++) {
        if (shrunk_font_cache[pt]) {
            TTF_CloseFont(shrunk_font_cache[pt]);
            shrunk_font_cache[pt] = NULL;
        }
    }
}

static TTF_Font *get_shrunk_font_cached(int ptsize) {
    if (ptsize < SHRUNK_FONT_MIN_PT) ptsize = SHRUNK_FONT_MIN_PT;
    if (ptsize > SHRUNK_FONT_MAX_PT) ptsize = SHRUNK_FONT_MAX_PT;
    if (!shrunk_font_cache[ptsize]) {
        shrunk_font_cache[ptsize] = open_best_font(ptsize);
    }
    return shrunk_font_cache[ptsize];
}

void draw_text(SDL_Renderer *ren, TTF_Font *f, const char *str, int x, int y, SDL_Color col) {
    if (!f || !str || !str[0]) return;
    int out_w = 0, out_h = 0;
    SDL_GetRendererOutputSize(ren, &out_w, &out_h);
    int max_w = (out_w > x + 12) ? (out_w - x - 6) : 0;

    TTF_Font *use_f = f;
    int txt_w = 0, txt_h = 0;
    if (max_w > 0 && TTF_SizeUTF8(f, str, &txt_w, &txt_h) == 0 && txt_w > max_w) {
        int orig_pt = TTF_FontHeight(f);
        if (orig_pt > 8) {
            int target_pt = (orig_pt * max_w) / txt_w;
            if (target_pt >= orig_pt) target_pt = orig_pt - 1;
            if (target_pt < 8) target_pt = 8;
            while (target_pt >= 8) {
                TTF_Font *cand = get_shrunk_font_cached(target_pt);
                if (!cand) break;
                int cw = 0, ch = 0;
                if (TTF_SizeUTF8(cand, str, &cw, &ch) == 0 && cw <= max_w) {
                    use_f = cand;
                    break;
                }
                if (target_pt == 8) {
                    use_f = cand;
                    break;
                }
                target_pt--;
            }
        }
    }

    SDL_Surface *surf = TTF_RenderUTF8_Blended(use_f, str, col);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    if (tex) {
        SDL_Rect dst = {x, y, surf->w, surf->h};
        SDL_RenderCopy(ren, tex, NULL, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

static void draw_text_centered(SDL_Renderer *ren, TTF_Font *f, const char *str,
                               int bx, int by, int bw, int bh, SDL_Color col) {
    if (!f || !str || !str[0]) return;
    TTF_Font *use_f = f;
    int max_w = (bw > 16) ? (bw - 8) : 0;
    int txt_w = 0, txt_h = 0;
    if (max_w > 0 && TTF_SizeUTF8(f, str, &txt_w, &txt_h) == 0 && txt_w > max_w) {
        int orig_pt = TTF_FontHeight(f);
        if (orig_pt > SHRUNK_FONT_MIN_PT) {
            int target_pt = (orig_pt * max_w) / txt_w;
            if (target_pt >= orig_pt) target_pt = orig_pt - 1;
            if (target_pt < SHRUNK_FONT_MIN_PT) target_pt = SHRUNK_FONT_MIN_PT;
            while (target_pt >= SHRUNK_FONT_MIN_PT) {
                TTF_Font *cand = get_shrunk_font_cached(target_pt);
                if (!cand) break;
                int cw = 0, ch = 0;
                if (TTF_SizeUTF8(cand, str, &cw, &ch) == 0 && cw <= max_w) {
                    use_f = cand;
                    break;
                }
                if (target_pt == SHRUNK_FONT_MIN_PT) {
                    use_f = cand;
                    break;
                }
                target_pt--;
            }
        }
    }
    SDL_Surface *surf = TTF_RenderUTF8_Blended(use_f, str, col);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    if (!tex) {
        SDL_FreeSurface(surf);
        return;
    }

    int tx = bx + (bw - surf->w) / 2;
    int ty = by + (bh - surf->h) / 2;

    if (str[1] == '\0' && (unsigned char)str[0] < 128) {
        int minx = 0, maxx = 0, miny = 0, maxy = 0, adv = 0;
        if (TTF_GlyphMetrics(use_f, (Uint16)(unsigned char)str[0],
                             &minx, &maxx, &miny, &maxy, &adv) == 0) {
            int ink_w = maxx - minx;
            int ink_left = (minx > 0) ? minx : 0;
            if (ink_w > 0) {
                tx = bx + (bw - ink_w) / 2 - ink_left;
            }
        }
    }

    SDL_Rect dst = {tx, ty, surf->w, surf->h};
    SDL_RenderCopy(ren, tex, NULL, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

static void draw_help_lines(SDL_Renderer *ren, const char **help, int sx, int *sy_ptr,
                            int help_bottom_limit, int panel_w, int line_sm,
                            SDL_Color hdr_col, SDL_Color key_col, SDL_Color desc_col) {
    if (!help || !help[0]) return;
    int sy = *sy_ptr;
    int n_lines = 0;
    while (help[n_lines]) n_lines++;

    int sm_step = TTF_FontLineSkip(font_sm) + 2;
    int gap_sm = loaded_font_base / 2;
    if (gap_sm < 4) gap_sm = 4;

    int max_hdr_w = 0, max_key_w = 0, max_desc_w = 0;
    TTF_SizeUTF8(font_sm, help[0], &max_hdr_w, NULL);

    for (int i = 1; help[i]; i++) {
        const char *colon = strchr(help[i], ':');
        if (colon) {
            int klen = (int)(colon - help[i]);
            while (klen > 0 && help[i][klen - 1] == ' ') klen--;
            char kbuf[128];
            if (klen >= (int)sizeof(kbuf)) klen = (int)sizeof(kbuf) - 1;
            memcpy(kbuf, help[i], klen);
            kbuf[klen] = '\0';

            int kw = 0, dw = 0;
            TTF_SizeUTF8(font_sm, kbuf, &kw, NULL);
            TTF_SizeUTF8(font_sm, colon, &dw, NULL);
            if (kw > max_key_w) max_key_w = kw;
            if (dw > max_desc_w) max_desc_w = dw;
        } else {
            int lw = 0;
            TTF_SizeUTF8(font_sm, help[i], &lw, NULL);
            if (lw > max_hdr_w) max_hdr_w = lw;
        }
    }

    int total_sm_w = max_key_w + gap_sm + max_desc_w;
    if (max_hdr_w > total_sm_w) total_sm_w = max_hdr_w;

    bool use_sm = (sy + n_lines * sm_step <= help_bottom_limit) && (total_sm_w <= panel_w - 4);
    TTF_Font *h_font = use_sm ? font_sm : font_xs;
    int h_step = use_sm ? sm_step : line_sm;
    int gap = use_sm ? gap_sm : (gap_sm * 11) / 14;
    if (gap < 3) gap = 3;

    int col_key_w = 0;
    for (int i = 1; help[i]; i++) {
        const char *colon = strchr(help[i], ':');
        if (colon) {
            int klen = (int)(colon - help[i]);
            while (klen > 0 && help[i][klen - 1] == ' ') klen--;
            char kbuf[128];
            if (klen >= (int)sizeof(kbuf)) klen = (int)sizeof(kbuf) - 1;
            memcpy(kbuf, help[i], klen);
            kbuf[klen] = '\0';

            int kw = 0;
            TTF_SizeUTF8(h_font, kbuf, &kw, NULL);
            if (kw > col_key_w) col_key_w = kw;
        }
    }
    int desc_x = sx + col_key_w + gap;

    for (int i = 0; help[i]; i++) {
        if (sy + h_step > help_bottom_limit) break;
        if (i == 0) {
            draw_text(ren, h_font, help[i], sx, sy, hdr_col);
        } else {
            const char *colon = strchr(help[i], ':');
            if (colon) {
                int klen = (int)(colon - help[i]);
                while (klen > 0 && help[i][klen - 1] == ' ') klen--;
                char kbuf[128];
                if (klen >= (int)sizeof(kbuf)) klen = (int)sizeof(kbuf) - 1;
                memcpy(kbuf, help[i], klen);
                kbuf[klen] = '\0';

                draw_text(ren, h_font, kbuf, sx, sy, key_col);
                draw_text(ren, h_font, colon, desc_x, sy, desc_col);
            } else {
                draw_text(ren, h_font, help[i], sx, sy, desc_col);
            }
        }
        sy += h_step;
    }
    *sy_ptr = sy;
}

static void draw_equilateral_triangle(SDL_Renderer *ren, int mx, int my, char dir, int r) {
    if (r < 3) r = 3;
    /* 重心(mx, my)基準で外接円半径 r の正三角形を描画 (底辺と高さの比 2:sqrt(3)) */
    int h_front = r;
    int h_back = (r + 1) / 2;
    int half_base = (r * 866 + 500) / 1000;
    if (half_base < 2) half_base = 2;

    if (dir == 'U') {
        int y_tip = my - h_front;
        int y_base = my + h_back;
        int span = y_base - y_tip;
        if (span < 1) span = 1;
        for (int y = y_tip; y <= y_base; y++) {
            int hw = (half_base * (y - y_tip)) / span;
            SDL_RenderDrawLine(ren, mx - hw, y, mx + hw, y);
        }
    } else if (dir == 'D') {
        int y_tip = my + h_front;
        int y_base = my - h_back;
        int span = y_tip - y_base;
        if (span < 1) span = 1;
        for (int y = y_base; y <= y_tip; y++) {
            int hw = (half_base * (y_tip - y)) / span;
            SDL_RenderDrawLine(ren, mx - hw, y, mx + hw, y);
        }
    } else if (dir == 'R') {
        int x_tip = mx + h_front;
        int x_base = mx - h_back;
        int span = x_tip - x_base;
        if (span < 1) span = 1;
        for (int x = x_base; x <= x_tip; x++) {
            int hh = (half_base * (x_tip - x)) / span;
            SDL_RenderDrawLine(ren, x, my - hh, x, my + hh);
        }
    } else if (dir == 'L') {
        int x_tip = mx - h_front;
        int x_base = mx + h_back;
        int span = x_base - x_tip;
        if (span < 1) span = 1;
        for (int x = x_tip; x <= x_base; x++) {
            int hh = (half_base * (x - x_tip)) / span;
            SDL_RenderDrawLine(ren, x, my - hh, x, my + hh);
        }
    }
}

static void draw_arrow_triangle(SDL_Renderer *ren, int mx, int my, char dir, int sz) {
    if (dir == 'U') {
        for (int i = 0; i <= sz; i++) {
            SDL_RenderDrawLine(ren, mx - i, my - sz / 2 + i, mx + i, my - sz / 2 + i);
        }
    } else if (dir == 'D') {
        for (int i = 0; i <= sz; i++) {
            SDL_RenderDrawLine(ren, mx - i, my + sz / 2 - i, mx + i, my + sz / 2 - i);
        }
    } else if (dir == 'R') {
        for (int i = 0; i <= sz; i++) {
            SDL_RenderDrawLine(ren, mx + sz / 2 - i, my - i, mx + sz / 2 - i, my + i);
        }
    } else if (dir == 'L') {
        for (int i = 0; i <= sz; i++) {
            SDL_RenderDrawLine(ren, mx - sz / 2 + i, my - i, mx - sz / 2 + i, my + i);
        }
    }
}

/* 2Dグリッド上のワープ先強調表示と、1回90度折れ曲がる半透明青矢印の描画 */
static void draw_warp_link_2d(SDL_Renderer *ren, int ox, int oy, int cell_px,
                              int src_x, int src_y, int dst_x, int dst_y) {
    int sz = map.size;
    int sx0 = ox + src_x * cell_px + cell_px / 2;
    int sy0 = oy + (sz - 1 - src_y) * cell_px + cell_px / 2;
    int dpx = ox + dst_x * cell_px;
    int dpy = oy + (sz - 1 - dst_y) * cell_px;
    int dx0 = dpx + cell_px / 2;
    int dy0 = dpy + cell_px / 2;

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    /* ワープ先セルの半透明青ハイライト */
    SDL_SetRenderDrawColor(ren, 50, 160, 255, 72);
    SDL_Rect dst_fill = { dpx + 2, dpy + 2, cell_px - 4, cell_px - 4 };
    SDL_RenderFillRect(ren, &dst_fill);

    SDL_SetRenderDrawColor(ren, 75, 195, 255, 215);
    SDL_Rect dst_r1 = { dpx + 2, dpy + 2, cell_px - 4, cell_px - 4 };
    SDL_Rect dst_r2 = { dpx + 3, dpy + 3, cell_px - 6, cell_px - 6 };
    SDL_RenderDrawRect(ren, &dst_r1);
    SDL_RenderDrawRect(ren, &dst_r2);

    if (src_x == dst_x && src_y == dst_y) {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        return;
    }

    int thick = cell_px / 8;
    if (thick < 3) thick = 3;
    int half_t = thick / 2;

    int head_sz = cell_px / 4;
    if (head_sz < 5) head_sz = 5;

    /* 1回90度曲がるL字ライン: (sx0, sy0) -> (dx0, sy0) -> (dx0, dy0) */
    int corner_x = dx0;
    int corner_y = sy0;

    char arr_dir = 'U';
    int end_x = dx0;
    int end_y = dy0;

    if (dy0 != sy0) {
        arr_dir = (dy0 < sy0) ? 'U' : 'D';
        end_y = (dy0 < sy0) ? (dy0 + head_sz / 2) : (dy0 - head_sz / 2);
    } else {
        arr_dir = (dx0 > sx0) ? 'R' : 'L';
        end_x = (dx0 > sx0) ? (dx0 - head_sz / 2) : (dx0 + head_sz / 2);
    }

    SDL_SetRenderDrawColor(ren, 55, 175, 255, 175);

    /* 水平区間 (sx0 -> corner_x) */
    int hx_target = (dy0 == sy0) ? end_x : corner_x;
    if (hx_target != sx0) {
        int hx0 = (sx0 < hx_target) ? sx0 : hx_target;
        int hx1 = (sx0 < hx_target) ? hx_target : sx0;
        SDL_Rect hrect = { hx0 - half_t, sy0 - half_t, (hx1 - hx0) + thick, thick };
        SDL_RenderFillRect(ren, &hrect);
    }

    /* 垂直区間 (corner_y -> end_y) */
    if (dy0 != sy0) {
        int vy0 = (corner_y < end_y) ? corner_y : end_y;
        int vy1 = (corner_y < end_y) ? end_y : corner_y;
        SDL_Rect vrect = { corner_x - half_t, vy0 - half_t, thick, (vy1 - vy0) + thick };
        SDL_RenderFillRect(ren, &vrect);
    }

    /* 終点矢印ヘッド */
    SDL_SetRenderDrawColor(ren, 85, 205, 255, 220);
    draw_arrow_triangle(ren, dx0, dy0, arr_dir, head_sz);

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

void draw_wall_segment(SDL_Renderer *ren, int x1, int y1, int x2, int y2, uint8_t type, bool horiz, int cell_px) {
    if (type == WALL_NONE) return;
    const ThemePalette *th = cur_theme();
    int mx = (x1 + x2) / 2;
    int my = (y1 + y2) / 2;
    int half = cell_px / 6;
    if (half < 3) half = 3;

    if (type == WALL_SOLID) {
        SDL_SetRenderDrawColor(ren, th->wall_solid.r, th->wall_solid.g, th->wall_solid.b, 255);
        SDL_RenderDrawLine(ren, x1, y1, x2, y2);
        if (horiz) SDL_RenderDrawLine(ren, x1, y1 + 1, x2, y2 + 1);
        else       SDL_RenderDrawLine(ren, x1 + 1, y1, x2 + 1, y2);
    } else if (type == WALL_DOOR || type == WALL_LOCKED) {
        int d_half = cell_px / 4;
        if (d_half < 4) d_half = 4;
        SDL_SetRenderDrawColor(ren, th->wall_solid.r, th->wall_solid.g, th->wall_solid.b, 255);
        SDL_RenderDrawLine(ren, x1, y1, x2, y2);
        if (horiz) SDL_RenderDrawLine(ren, x1, y1 + 1, x2, y2 + 1);
        else       SDL_RenderDrawLine(ren, x1 + 1, y1, x2 + 1, y2);

        SDL_Rect r = horiz ? (SDL_Rect){mx - d_half, my - 2, d_half * 2 + 1, 5}
                           : (SDL_Rect){mx - 2, my - d_half, 5, d_half * 2 + 1};
        SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
        SDL_RenderFillRect(ren, &r);
        SDL_SetRenderDrawColor(ren, th->wall_solid.r, th->wall_solid.g, th->wall_solid.b, 255);
        SDL_RenderDrawRect(ren, &r);
        if (type == WALL_LOCKED) {
            /* 南京錠: 銀色のU字シャックル */
            SDL_SetRenderDrawColor(ren, 210, 218, 228, 255);
            SDL_RenderDrawLine(ren, mx - 2, my - 4, mx + 2, my - 4);
            SDL_RenderDrawLine(ren, mx - 2, my - 4, mx - 2, my - 1);
            SDL_RenderDrawLine(ren, mx + 2, my - 4, mx + 2, my - 1);
            /* 南京錠本体 (黄色) */
            SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 255);
            SDL_Rect body = { mx - 3, my - 1, 7, 5 };
            SDL_RenderFillRect(ren, &body);
            /* 暗い鍵穴 */
            SDL_SetRenderDrawColor(ren, 30, 22, 10, 255);
            SDL_RenderDrawPoint(ren, mx, my + 1);
            SDL_RenderDrawPoint(ren, mx, my + 2);
        }
    } else if (type == WALL_SECRET) {
        int d_half = cell_px / 4;
        if (d_half < 4) d_half = 4;
        SDL_SetRenderDrawColor(ren, th->wall_solid.r, th->wall_solid.g, th->wall_solid.b, 255);
        SDL_RenderDrawLine(ren, x1, y1, x2, y2);
        if (horiz) SDL_RenderDrawLine(ren, x1, y1 + 1, x2, y2 + 1);
        else       SDL_RenderDrawLine(ren, x1 + 1, y1, x2 + 1, y2);

        SDL_Rect r = horiz ? (SDL_Rect){mx - d_half, my - 2, d_half * 2 + 1, 5}
                           : (SDL_Rect){mx - 2, my - d_half, 5, d_half * 2 + 1};
        SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
        SDL_RenderFillRect(ren, &r);

        /* 青色の点線枠で隠し扉を表現 (四隅の点は必ず描画して輪郭を保持) */
        SDL_SetRenderDrawColor(ren, th->wall_secret.r, th->wall_secret.g, th->wall_secret.b, 255);
        int rx0 = r.x, ry0 = r.y;
        int rx1 = r.x + r.w - 1, ry1 = r.y + r.h - 1;
        for (int x = rx0; x <= rx1; x++) {
            if (((x - rx0) % 3 != 2) || x == rx1) {
                SDL_RenderDrawPoint(ren, x, ry0);
                SDL_RenderDrawPoint(ren, x, ry1);
            }
        }
        for (int y = ry0; y <= ry1; y++) {
            if (((y - ry0) % 3 != 2) || y == ry1) {
                SDL_RenderDrawPoint(ren, rx0, y);
                SDL_RenderDrawPoint(ren, rx1, y);
            }
        }
    } else if (type == WALL_ONEWAY_POS || type == WALL_ONEWAY_NEG) {
        SDL_SetRenderDrawColor(ren, th->wall_oneway.r, th->wall_oneway.g, th->wall_oneway.b, 255);
        SDL_RenderDrawLine(ren, x1, y1, x2, y2);
        int tri_sz = cell_px / 5;
        if (tri_sz < 4) tri_sz = 4;
        if (horiz) {
            draw_arrow_triangle(ren, mx, my, (type == WALL_ONEWAY_POS) ? 'U' : 'D', tri_sz);
        } else {
            draw_arrow_triangle(ren, mx, my, (type == WALL_ONEWAY_POS) ? 'R' : 'L', tri_sz);
        }
    } else if (type == WALL_BARRED_POS || type == WALL_BARRED_NEG) {
        int d_half = cell_px / 4;
        if (d_half < 4) d_half = 4;
        SDL_SetRenderDrawColor(ren, th->wall_solid.r, th->wall_solid.g, th->wall_solid.b, 255);
        SDL_RenderDrawLine(ren, x1, y1, x2, y2);
        if (horiz) SDL_RenderDrawLine(ren, x1, y1 + 1, x2, y2 + 1);
        else       SDL_RenderDrawLine(ren, x1 + 1, y1, x2 + 1, y2);

        SDL_Rect r = horiz ? (SDL_Rect){mx - d_half, my - 2, d_half * 2 + 1, 5}
                           : (SDL_Rect){mx - 2, my - d_half, 5, d_half * 2 + 1};
        SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
        SDL_RenderFillRect(ren, &r);
        SDL_SetRenderDrawColor(ren, th->wall_door.r, th->wall_door.g, th->wall_door.b, 255);
        SDL_RenderDrawRect(ren, &r);

        /* 閂がある側（POS=北/東側, NEG=南/西側）にドアと同長の横木バーと貫通ベルト2本を描画 */
        int belt_off = d_half - 2;
        if (belt_off < 2) belt_off = 2;
        if (horiz) {
            int sgn = (type == WALL_BARRED_POS) ? -1 : 1;
            int by_in = my + sgn * 5; /* ドア枠端(±2)から2ドット隙間(±3,±4)を空けて±5から開始 */
            int by_bar = (sgn < 0) ? (by_in - 2) : by_in;
            /* ベルト2本 (ドア枠端から閂を越えて外側へ2ドット突き抜ける) */
            SDL_SetRenderDrawColor(ren, th->wall_solid.r, th->wall_solid.g, th->wall_solid.b, 255);
            int belt_y = (sgn < 0) ? (my - 9) : (my + 3);
            SDL_Rect b1 = { mx - belt_off - 1, belt_y, 2, 7 };
            SDL_Rect b2 = { mx + belt_off,     belt_y, 2, 7 };
            SDL_RenderFillRect(ren, &b1);
            SDL_RenderFillRect(ren, &b2);
            /* 横木バー (ドアと同長・太さ3px) */
            SDL_SetRenderDrawColor(ren, th->accent_orange.r, th->accent_orange.g, th->accent_orange.b, 255);
            SDL_Rect bar_r = { mx - d_half, by_bar, d_half * 2 + 1, 3 };
            SDL_RenderFillRect(ren, &bar_r);
        } else {
            int sgn = (type == WALL_BARRED_POS) ? 1 : -1;
            int bx_in = mx + sgn * 5; /* ドア枠端(±2)から2ドット隙間(±3,±4)を空けて±5から開始 */
            int bx_bar = (sgn < 0) ? (bx_in - 2) : bx_in;
            /* ベルト2本 (ドア枠端から閂を越えて外側へ2ドット突き抜ける) */
            SDL_SetRenderDrawColor(ren, th->wall_solid.r, th->wall_solid.g, th->wall_solid.b, 255);
            int belt_x = (sgn < 0) ? (mx - 9) : (mx + 3);
            SDL_Rect b1 = { belt_x, my - belt_off - 1, 7, 2 };
            SDL_Rect b2 = { belt_x, my + belt_off,     7, 2 };
            SDL_RenderFillRect(ren, &b1);
            SDL_RenderFillRect(ren, &b2);
            /* 横木バー (ドアと同長・太さ3px) */
            SDL_SetRenderDrawColor(ren, th->accent_orange.r, th->accent_orange.g, th->accent_orange.b, 255);
            SDL_Rect bar_r = { bx_bar, my - d_half, 3, d_half * 2 + 1 };
            SDL_RenderFillRect(ren, &bar_r);
        }
    } else if (type == WALL_GRATE) {
        SDL_SetRenderDrawColor(ren, th->wall_grate.r, th->wall_grate.g, th->wall_grate.b, 255);
        if (horiz) {
            for (int x = x1; x < x2; x += 4) SDL_RenderDrawLine(ren, x, y1 - 1, x, y1 + 1);
        } else {
            for (int y = y1; y < y2; y += 4) SDL_RenderDrawLine(ren, x1 - 1, y, x1 + 1, y);
        }
    }
}

/* =========================================================================
 * グラフィカル主観3Dダンジョン描画
 * ========================================================================= */
static void fill_quad(SDL_Renderer *ren, float x0, float y0, float x1, float y1,
                      float x2, float y2, float x3, float y3, SDL_Color col) {
    SDL_Vertex v[4];
    v[0].position.x = x0; v[0].position.y = y0; v[0].color = col; v[0].tex_coord.x = 0; v[0].tex_coord.y = 0;
    v[1].position.x = x1; v[1].position.y = y1; v[1].color = col; v[1].tex_coord.x = 0; v[1].tex_coord.y = 0;
    v[2].position.x = x2; v[2].position.y = y2; v[2].color = col; v[2].tex_coord.x = 0; v[2].tex_coord.y = 0;
    v[3].position.x = x3; v[3].position.y = y3; v[3].color = col; v[3].tex_coord.x = 0; v[3].tex_coord.y = 0;
    int idx[6] = { 0, 1, 2, 0, 2, 3 };
    SDL_RenderGeometry(ren, NULL, v, 4, idx, 6);
}

static void fill_tri(SDL_Renderer *ren, float x0, float y0, float x1, float y1,
                     float x2, float y2, SDL_Color col) {
    SDL_Vertex v[3];
    v[0].position.x = x0; v[0].position.y = y0; v[0].color = col; v[0].tex_coord.x = 0; v[0].tex_coord.y = 0;
    v[1].position.x = x1; v[1].position.y = y1; v[1].color = col; v[1].tex_coord.x = 0; v[1].tex_coord.y = 0;
    v[2].position.x = x2; v[2].position.y = y2; v[2].color = col; v[2].tex_coord.x = 0; v[2].tex_coord.y = 0;
    int idx[3] = { 0, 1, 2 };
    SDL_RenderGeometry(ren, NULL, v, 3, idx, 3);
}

static SDL_Color shade_color(Uint8 r, Uint8 g, Uint8 b, int depth, int extra_shift) {
    int pct = 100 - depth * 15 + extra_shift;
    if (pct < 22) pct = 22;
    if (pct > 115) pct = 115;
    int nr = (r * pct) / 100;
    int ng = (g * pct) / 100;
    int nb = (b * pct) / 100;
    if (nr > 255) nr = 255;
    if (ng > 255) ng = 255;
    if (nb > 255) nb = 255;
    SDL_Color c = { (Uint8)nr, (Uint8)ng, (Uint8)nb, 255 };
    return c;
}

static void draw_3d_tile_sprite_floor(SDL_Renderer *ren, SDL_Rect f_near, SDL_Rect f_far,
                                      uint8_t tile, int depth) {
    const TileIconDef *icon = get_tile_icon(tile);
    if (!icon) return;
    const int src_n = TILE_SPR_16; /* 3D床面は高精細な35x35を使用 */

    int conv_dir = get_conveyor_dir(tile);
    int rot = (conv_dir >= 0) ? ((conv_dir - map.dir + 4) % 4) : 0;

    float near_lx = (float)f_near.x;
    float near_rx = (float)(f_near.x + f_near.w);
    float far_lx  = (float)f_far.x;
    float far_rx  = (float)(f_far.x + f_far.w);
    float near_y  = (float)(f_near.y + f_near.h);
    float far_y   = (float)(f_far.y + f_far.h);

    const float v_pad = 0.04f;
    const float v_span = 1.0f - v_pad * 2.0f;
    const float u_pad = 0.22f;
    const float u_span = 1.0f - u_pad * 2.0f;

    for (int r = 0; r < src_n; r++) {
        float v0 = v_pad + v_span * ((float)r / (float)src_n);
        float v1 = v_pad + v_span * ((float)(r + 1) / (float)src_n);

        float y0  = far_y + (near_y - far_y) * v0;
        float y1  = far_y + (near_y - far_y) * v1;
        float lx0 = far_lx + (near_lx - far_lx) * v0;
        float rx0 = far_rx + (near_rx - far_rx) * v0;
        float lx1 = far_lx + (near_lx - far_lx) * v1;
        float rx1 = far_rx + (near_rx - far_rx) * v1;

        for (int c = 0; c < src_n; c++) {
            uint8_t idx = sample_icon_pixel(icon, src_n, rot, r, c);
            if (idx == 0 || idx > 216) continue;

            float u0 = u_pad + u_span * ((float)c / (float)src_n);
            float u1 = u_pad + u_span * ((float)(c + 1) / (float)src_n);

            float x_tl = lx0 + (rx0 - lx0) * u0;
            float x_tr = lx0 + (rx0 - lx0) * u1;
            float x_br = lx1 + (rx1 - lx1) * u1;
            float x_bl = lx1 + (rx1 - lx1) * u0;

            RgbColor wc = websafe_color(idx);
            SDL_Color col = shade_color(wc.r, wc.g, wc.b, depth, 8);
            fill_quad(ren, x_tl, y0, x_tr, y0, x_br, y1, x_bl, y1, col);
        }
    }
}

static void draw_3d_floor_feature(SDL_Renderer *ren, SDL_Rect f_near, SDL_Rect f_far,
                                  const Cell *c, int depth) {
    const ThemePalette *th = cur_theme();
    int fn_y = f_near.y + f_near.h;
    int ff_y = f_far.y + f_far.h;

    if (c->tile == TILE_DARK) {
        SDL_Color dcol = shade_color(th->cell_dark.r, th->cell_dark.g, th->cell_dark.b, depth, 0);
        fill_quad(ren,
            (float)(f_near.x + 2), (float)(fn_y - 1),
            (float)(f_far.x + 1),  (float)(ff_y + 1),
            (float)(f_far.x + f_far.w - 1),  (float)(ff_y + 1),
            (float)(f_near.x + f_near.w - 2), (float)(fn_y - 1),
            dcol);
    } else if (c->visited) {
        SDL_Color vcol = shade_color(th->cell_visited.r, th->cell_visited.g, th->cell_visited.b, depth, 0);
        fill_quad(ren,
            (float)(f_near.x + 4), (float)(fn_y - 1),
            (float)(f_far.x + 2),  (float)(ff_y + 1),
            (float)(f_far.x + f_far.w - 2),  (float)(ff_y + 1),
            (float)(f_near.x + f_near.w - 4), (float)(fn_y - 1),
            vcol);
    }

    if (c->tile > TILE_NONE && c->tile < TILE_MAX) {
        draw_3d_tile_sprite_floor(ren, f_near, f_far, c->tile, depth);
    }
}

/* 3Dビュー上の床面ワープ先ハイライトとL字半透明青矢印 */
static void draw_3d_warp_overlay_step(SDL_Renderer *ren, SDL_Rect f_near, SDL_Rect f_far,
                                      int step, int dest_fwd, int dest_side) {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    SDL_Color fill_col = { 55, 175, 255, 135 };
    SDL_Color line_col = { 90, 215, 255, 225 };

    float fn_y = (float)(f_near.y + f_near.h);
    float ff_y = (float)(f_far.y + f_far.h);

    /* 1) ワープ先セルの床面ハイライト */
    if (step == dest_fwd) {
        float nlx = (float)(f_near.x + dest_side * f_near.w);
        float nrx = nlx + (float)f_near.w;
        float flx = (float)(f_far.x + dest_side * f_far.w);
        float frx = flx + (float)f_far.w;

        SDL_Color dest_fill = { 50, 165, 255, 110 };
        fill_quad(ren, nlx, fn_y, flx, ff_y, frx, ff_y, nrx, fn_y, dest_fill);

        SDL_SetRenderDrawColor(ren, line_col.r, line_col.g, line_col.b, line_col.a);
        SDL_RenderDrawLine(ren, (int)nlx, (int)fn_y, (int)flx, (int)ff_y);
        SDL_RenderDrawLine(ren, (int)flx, (int)ff_y, (int)frx, (int)ff_y);
        SDL_RenderDrawLine(ren, (int)frx, (int)ff_y, (int)nrx, (int)fn_y);
        SDL_RenderDrawLine(ren, (int)nrx, (int)fn_y, (int)nlx, (int)fn_y);
    }

    /* 2) 前方区間のL字ライン (lat = 0, 0 <= step <= dest_fwd) */
    if (step >= 0 && step <= dest_fwd && !(dest_fwd == 0 && dest_side == 0)) {
        float v_start = (step == 0) ? 0.50f : 0.0f;
        float v_end   = (step == dest_fwd) ? 0.50f : 1.0f;

        if (v_end > v_start) {
            float y0 = fn_y + (ff_y - fn_y) * v_start;
            float y1 = fn_y + (ff_y - fn_y) * v_end;
            float w0 = (float)f_near.w + ((float)f_far.w - (float)f_near.w) * v_start;
            float w1 = (float)f_near.w + ((float)f_far.w - (float)f_near.w) * v_end;
            float cx0 = (float)f_near.x + (float)f_near.w * 0.5f;
            float hw0 = w0 * 0.08f;
            float hw1 = w1 * 0.08f;

            if (step == dest_fwd && dest_side == 0) {
                float v_neck = 0.30f;
                float yn = fn_y + (ff_y - fn_y) * v_neck;
                float wn = (float)f_near.w + ((float)f_far.w - (float)f_near.w) * v_neck;
                float hwn = wn * 0.08f;
                float head_hw = wn * 0.24f;
                fill_quad(ren, cx0 - hw0, y0, cx0 - hwn, yn, cx0 + hwn, yn, cx0 + hw0, y0, fill_col);
                fill_tri(ren, cx0 - head_hw, yn, cx0, y1, cx0 + head_hw, yn, line_col);
            } else {
                fill_quad(ren, cx0 - hw0, y0, cx0 - hw1, y1, cx0 + hw1, y1, cx0 + hw0, y0, fill_col);
            }
        }
    }

    /* 3) 横方向区間のL字ライン (step == dest_fwd, lat: 0 -> dest_side) */
    if (step == dest_fwd && dest_side != 0) {
        float vm = 0.50f;
        float ym = fn_y + (ff_y - fn_y) * vm;
        float wm = (float)f_near.w + ((float)f_far.w - (float)f_near.w) * vm;
        float dest_cx = (float)(f_near.x + dest_side * f_near.w) + ((float)(f_far.x + dest_side * f_far.w) - (float)(f_near.x + dest_side * f_near.w)) * vm + wm * 0.5f;
        float origin_cx = (float)f_near.x + ((float)f_far.x - (float)f_near.x) * vm + wm * 0.5f;

        float dy_span = fn_y - ff_y;
        float hh = dy_span * 0.09f;
        if (hh < 2.0f) hh = 2.0f;

        float head_len = wm * 0.26f;
        float head_hh  = dy_span * 0.24f;
        if (head_hh < 4.0f) head_hh = 4.0f;

        if (dest_side > 0) {
            float neck_x = dest_cx - head_len;
            if (neck_x > origin_cx) {
                fill_quad(ren, origin_cx, ym - hh, neck_x, ym - hh, neck_x, ym + hh, origin_cx, ym + hh, fill_col);
            }
            fill_tri(ren, neck_x, ym - head_hh, dest_cx, ym, neck_x, ym + head_hh, line_col);
        } else {
            float neck_x = dest_cx + head_len;
            if (neck_x < origin_cx) {
                fill_quad(ren, neck_x, ym - hh, origin_cx, ym - hh, origin_cx, ym + hh, neck_x, ym + hh, fill_col);
            }
            fill_tri(ren, neck_x, ym - head_hh, dest_cx, ym, neck_x, ym + head_hh, line_col);
        }
    }

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

static void fill_circle_grad(SDL_Renderer *ren, float cx, float cy, float r,
                             SDL_Color rim_col, SDL_Color mid_col, SDL_Color hi_col) {
    if (r < 1.0f) {
        SDL_SetRenderDrawColor(ren, mid_col.r, mid_col.g, mid_col.b, 255);
        SDL_RenderDrawPoint(ren, (int)cx, (int)cy);
        return;
    }

    int x0 = (int)SDL_floorf(cx - r - 1.5f);
    int y0 = (int)SDL_floorf(cy - r - 1.5f);
    int x1 = (int)SDL_ceilf(cx + r + 1.5f);
    int y1 = (int)SDL_ceilf(cy + r + 1.5f);

    float hx = cx - r * 0.32f;
    float hy = cy - r * 0.32f;
    float max_hdist = r * 1.35f;
    if (max_hdist < 1.0f) max_hdist = 1.0f;

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    for (int py = y0; py <= y1; py++) {
        float fy = (float)py + 0.5f;
        float dy = fy - cy;
        for (int px = x0; px <= x1; px++) {
            float fx = (float)px + 0.5f;
            float dx = fx - cx;
            float dist = SDL_sqrtf(dx * dx + dy * dy);

            /* 外周 1.3px 幅のサブピクセル・アンチエイリアス */
            float edge = (r + 0.55f) - dist;
            if (edge <= 0.0f) continue;
            float alpha_f = (edge >= 1.30f) ? 1.0f : (edge / 1.30f);

            /* 光源位置(左上)からの距離に応じた連続放射グラデーション */
            float hdx = fx - hx;
            float hdy = fy - hy;
            float hdist = SDL_sqrtf(hdx * hdx + hdy * hdy);
            float t = hdist / max_hdist;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;

            Uint8 cr, cg, cb;
            if (t < 0.48f) {
                float u = t / 0.48f;
                cr = (Uint8)(hi_col.r + (mid_col.r - hi_col.r) * u);
                cg = (Uint8)(hi_col.g + (mid_col.g - hi_col.g) * u);
                cb = (Uint8)(hi_col.b + (mid_col.b - hi_col.b) * u);
            } else {
                float u = (t - 0.48f) / 0.52f;
                cr = (Uint8)(mid_col.r + (rim_col.r - mid_col.r) * u);
                cg = (Uint8)(mid_col.g + (rim_col.g - mid_col.g) * u);
                cb = (Uint8)(mid_col.b + (rim_col.b - mid_col.b) * u);
            }

            SDL_SetRenderDrawColor(ren, cr, cg, cb, (Uint8)(alpha_f * 255.0f));
            SDL_RenderDrawPoint(ren, px, py);
        }
    }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
}

static void draw_3d_front_wall(SDL_Renderer *ren, SDL_Rect r, uint8_t wtype, int depth, int front_dir) {
    if (r.w <= 0 || r.h <= 0) return;
    const ThemePalette *th = cur_theme();

    if (wtype == WALL_GRATE) {
        SDL_Color frame_col = shade_color(th->fp_wall_base.r, th->fp_wall_base.g, th->fp_wall_base.b, depth, 4);
        SDL_Color bar_shd   = shade_color(th->wall_grate.r, th->wall_grate.g, th->wall_grate.b, depth, -18);
        SDL_Color bar_col   = shade_color(th->wall_grate.r, th->wall_grate.g, th->wall_grate.b, depth, 2);
        SDL_Color hi_col    = shade_color(th->wall_grate.r, th->wall_grate.g, th->wall_grate.b, depth, 24);

        /* 上下の石造り鴨居・敷居 */
        int lintel_h = r.h / 11;
        if (lintel_h < 2) lintel_h = 2;
        SDL_Rect top_lintel = { r.x, r.y, r.w, lintel_h };
        SDL_Rect bot_sill   = { r.x, r.y + r.h - lintel_h, r.w, lintel_h };
        SDL_SetRenderDrawColor(ren, frame_col.r, frame_col.g, frame_col.b, 255);
        SDL_RenderFillRect(ren, &top_lintel);
        SDL_RenderFillRect(ren, &bot_sill);

        int inner_y = r.y + lintel_h;
        int inner_h = r.h - lintel_h * 2;
        if (inner_h < 2) { inner_y = r.y; inner_h = r.h; }

        /* 縦の鉄格子（シャドウ・本体・ハイライトの3層） */
        int bars = 7;
        for (int i = 1; i < bars; i++) {
            int bx = r.x + (r.w * i) / bars;
            if (r.w >= 28) {
                SDL_SetRenderDrawColor(ren, bar_shd.r, bar_shd.g, bar_shd.b, 255);
                SDL_RenderDrawLine(ren, bx + 1, inner_y, bx + 1, inner_y + inner_h);
            }
            SDL_SetRenderDrawColor(ren, bar_col.r, bar_col.g, bar_col.b, 255);
            SDL_RenderDrawLine(ren, bx, inner_y, bx, inner_y + inner_h);
            if (r.w >= 20) {
                SDL_SetRenderDrawColor(ren, hi_col.r, hi_col.g, hi_col.b, 255);
                SDL_RenderDrawLine(ren, bx - 1, inner_y, bx - 1, inner_y + inner_h);
            }
        }

        /* 横貫バー（2段＋ハイライト） */
        int cross1 = inner_y + inner_h / 3;
        int cross2 = inner_y + (inner_h * 2) / 3;
        SDL_SetRenderDrawColor(ren, bar_shd.r, bar_shd.g, bar_shd.b, 255);
        SDL_RenderDrawLine(ren, r.x + 1, cross1 + 1, r.x + r.w - 1, cross1 + 1);
        SDL_RenderDrawLine(ren, r.x + 1, cross2 + 1, r.x + r.w - 1, cross2 + 1);
        SDL_SetRenderDrawColor(ren, hi_col.r, hi_col.g, hi_col.b, 255);
        SDL_RenderDrawLine(ren, r.x + 1, cross1, r.x + r.w - 1, cross1);
        SDL_RenderDrawLine(ren, r.x + 1, cross2, r.x + r.w - 1, cross2);

        SDL_SetRenderDrawColor(ren, bar_col.r, bar_col.g, bar_col.b, 255);
        SDL_RenderDrawRect(ren, &r);
        return;
    }

    SDL_Color base = shade_color(th->fp_wall_base.r, th->fp_wall_base.g, th->fp_wall_base.b, depth, 8);
    SDL_Color edge = shade_color(th->fp_wall_edge.r, th->fp_wall_edge.g, th->fp_wall_edge.b, depth, 12);
    SDL_Color seam = shade_color(th->fp_wall_seam.r, th->fp_wall_seam.g, th->fp_wall_seam.b, depth, -4);
    SDL_Color hi   = shade_color(th->fp_wall_base.r, th->fp_wall_base.g, th->fp_wall_base.b, depth, 20);
    SDL_Color shd  = shade_color(th->fp_wall_base.r, th->fp_wall_base.g, th->fp_wall_base.b, depth, -12);

    if (wtype == WALL_ONEWAY_POS || wtype == WALL_ONEWAY_NEG) {
        base = shade_color(94, 52, 60, depth, 8);
        edge = shade_color(th->wall_oneway.r, th->wall_oneway.g, th->wall_oneway.b, depth, 14);
        seam = shade_color(64, 34, 40, depth, -4);
        hi   = shade_color(126, 72, 82, depth, 16);
        shd  = shade_color(54, 28, 34, depth, -10);
    }

    SDL_SetRenderDrawColor(ren, base.r, base.g, base.b, 255);
    SDL_RenderFillRect(ren, &r);

    /* 上端の笠木ハイライト・下端の巾木シャドウ */
    int trim_h = r.h / 14;
    if (trim_h >= 2 && r.w > 6) {
        SDL_Rect top_trim = { r.x + 1, r.y + 1, r.w - 2, trim_h };
        SDL_Rect bot_trim = { r.x + 1, r.y + r.h - trim_h - 1, r.w - 2, trim_h };
        SDL_SetRenderDrawColor(ren, hi.r, hi.g, hi.b, 255);
        SDL_RenderFillRect(ren, &top_trim);
        SDL_SetRenderDrawColor(ren, shd.r, shd.g, shd.b, 255);
        SDL_RenderFillRect(ren, &bot_trim);
    }

    /* 石積み目地（シャドウ線＋直下の微細ハイライトで凹凸表現） */
    int rows = 4;
    for (int row = 1; row < rows; row++) {
        int ry = r.y + (r.h * row) / rows;
        SDL_SetRenderDrawColor(ren, seam.r, seam.g, seam.b, 255);
        SDL_RenderDrawLine(ren, r.x + 1, ry, r.x + r.w - 1, ry);
        if (r.h >= 28 && ry + 1 < r.y + r.h - 1) {
            SDL_SetRenderDrawColor(ren, hi.r, hi.g, hi.b, 255);
            SDL_RenderDrawLine(ren, r.x + 1, ry + 1, r.x + r.w - 1, ry + 1);
        }
    }
    for (int row = 0; row < rows; row++) {
        int y_top = r.y + (r.h * row) / rows;
        int y_bot = r.y + (r.h * (row + 1)) / rows;
        int cols = 3;
        int offset = (row % 2 == 0) ? (r.w / (cols * 2)) : 0;
        for (int col = 0; col < cols; col++) {
            int vx = r.x + offset + (r.w * col) / cols;
            if (vx > r.x + 2 && vx < r.x + r.w - 2) {
                SDL_SetRenderDrawColor(ren, seam.r, seam.g, seam.b, 255);
                SDL_RenderDrawLine(ren, vx, y_top + 1, vx, y_bot - 1);
                if (r.w >= 32 && vx + 1 < r.x + r.w - 2) {
                    SDL_SetRenderDrawColor(ren, hi.r, hi.g, hi.b, 255);
                    SDL_RenderDrawLine(ren, vx + 1, y_top + 2, vx + 1, y_bot - 1);
                }
            }
        }
    }

    /* 外枠エッジと内側ベベル */
    SDL_SetRenderDrawColor(ren, edge.r, edge.g, edge.b, 255);
    SDL_RenderDrawRect(ren, &r);
    if (r.w > 12 && r.h > 12) {
        SDL_SetRenderDrawColor(ren, hi.r, hi.g, hi.b, 255);
        SDL_RenderDrawLine(ren, r.x + 1, r.y + 1, r.x + r.w - 2, r.y + 1);
        SDL_RenderDrawLine(ren, r.x + 1, r.y + 1, r.x + 1, r.y + r.h - 2);
    }

    if (wtype == WALL_DOOR || wtype == WALL_LOCKED || wtype == WALL_BARRED_POS || wtype == WALL_BARRED_NEG) {
        int dw = (r.w * 46) / 100;
        int dh = (r.h * 76) / 100;
        if (dw < 4) dw = 4;
        if (dh < 6) dh = 6;
        int dx = r.x + (r.w - dw) / 2;
        int dy = r.y + r.h - dh;

        /* 石造りドア枠（外枠シャドウ＋額縁ハイライト） */
        int fw = (dw >= 20) ? 4 : 2;
        SDL_Color frame_hi  = shade_color(172, 178, 192, depth, 14);
        SDL_Color frame_c   = shade_color(134, 140, 154, depth, 6);
        SDL_Color frame_shd = shade_color(72, 76, 86, depth, -8);

        SDL_Rect fouter = { dx - fw - 1, dy - fw - 1, dw + (fw + 1) * 2, dh + fw + 1 };
        SDL_SetRenderDrawColor(ren, frame_shd.r, frame_shd.g, frame_shd.b, 255);
        SDL_RenderFillRect(ren, &fouter);

        SDL_Rect frect = { dx - fw, dy - fw, dw + fw * 2, dh + fw };
        SDL_SetRenderDrawColor(ren, frame_c.r, frame_c.g, frame_c.b, 255);
        SDL_RenderFillRect(ren, &frect);
        SDL_SetRenderDrawColor(ren, frame_hi.r, frame_hi.g, frame_hi.b, 255);
        SDL_RenderDrawLine(ren, frect.x, frect.y, frect.x + frect.w - 1, frect.y);
        SDL_RenderDrawLine(ren, frect.x, frect.y, frect.x, frect.y + frect.h - 1);

        /* 木製ドア本体 */
        SDL_Color wood      = shade_color(168, 110, 46, depth, 10);
        SDL_Color wood_hi   = shade_color(196, 136, 66, depth, 16);
        SDL_Color wood_dark = shade_color(96, 60, 22, depth, -4);

        SDL_Rect drect = { dx, dy, dw, dh };
        SDL_SetRenderDrawColor(ren, wood.r, wood.g, wood.b, 255);
        SDL_RenderFillRect(ren, &drect);

        /* 縦板の木目ライン */
        if (dw >= 16) {
            SDL_SetRenderDrawColor(ren, wood_hi.r, wood_hi.g, wood_hi.b, 255);
            SDL_RenderDrawLine(ren, dx + dw / 4, dy + 2, dx + dw / 4, dy + dh - 2);
            SDL_RenderDrawLine(ren, dx + (dw * 3) / 4, dy + 2, dx + (dw * 3) / 4, dy + dh - 2);
        }

        /* 上下の羽目板（レリーフ装飾枠） */
        if (dw >= 18 && dh >= 28) {
            int pad_x = dw / 6;
            if (pad_x < 3) pad_x = 3;
            int top_py = dy + dh / 10;
            int top_ph = (dh * 32) / 100;
            int bot_py = dy + (dh * 54) / 100;
            int bot_ph = (dh * 34) / 100;
            SDL_Rect p_top = { dx + pad_x, top_py, dw - pad_x * 2, top_ph };
            SDL_Rect p_bot = { dx + pad_x, bot_py, dw - pad_x * 2, bot_ph };

            SDL_SetRenderDrawColor(ren, wood_dark.r, wood_dark.g, wood_dark.b, 255);
            SDL_RenderDrawRect(ren, &p_top);
            SDL_RenderDrawRect(ren, &p_bot);

            SDL_SetRenderDrawColor(ren, wood_hi.r, wood_hi.g, wood_hi.b, 255);
            SDL_RenderDrawLine(ren, p_top.x + 1, p_top.y + p_top.h - 1, p_top.x + p_top.w - 1, p_top.y + p_top.h - 1);
            SDL_RenderDrawLine(ren, p_top.x + p_top.w - 1, p_top.y + 1, p_top.x + p_top.w - 1, p_top.y + p_top.h - 1);
            SDL_RenderDrawLine(ren, p_bot.x + 1, p_bot.y + p_bot.h - 1, p_bot.x + p_bot.w - 1, p_bot.y + p_bot.h - 1);
            SDL_RenderDrawLine(ren, p_bot.x + p_bot.w - 1, p_bot.y + 1, p_bot.x + p_bot.w - 1, p_bot.y + p_bot.h - 1);
        }

        /* 扉外枠（片開きドアのため中央合わせ目は描画しない） */
        SDL_SetRenderDrawColor(ren, wood_dark.r, wood_dark.g, wood_dark.b, 255);
        SDL_RenderDrawRect(ren, &drect);

        /* 金属グラデーション付き円形ドアノブ＆台座 */
        if (dw > 8 && dh > 10) {
            int pad_x = dw / 6;
            if (pad_x < 3) pad_x = 3;
            int stile_w = pad_x;

            float kr = (float)dw / 14.0f;
            if (kr < 1.8f) kr = 1.8f;
            if (kr > 6.0f) kr = 6.0f;
            int ikr = (int)(kr + 0.5f);

            /* X軸: ドア右框（羽目板右辺〜ドア右端）の正確な中心 / Y軸: ドアの上下中心 */
            int kx = dx + dw - stile_w / 2;
            int ky = dy + dh / 2;

            /* 縦長の金属台座プレート（偶数幅・偶数高さにして幾何学的中心を整数座標に一致） */
            int pw = ((ikr + 2) & ~1) + 2;
            if (pw > stile_w - 2 && stile_w >= 6) pw = (stile_w - 2) & ~1;
            if (pw < 4) pw = 4;
            int ph = ((ikr * 2 + 4) & ~1) + 2;

            SDL_Color plate_shd = shade_color(72, 52, 22, depth, -10);
            SDL_Color plate_mid = shade_color(178, 142, 62, depth, 6);
            SDL_Rect plate_outer = { kx - pw / 2 - 1, ky - ph / 2 - 1, pw + 2, ph + 2 };
            SDL_Rect plate_inner = { kx - pw / 2, ky - ph / 2, pw, ph };
            SDL_SetRenderDrawColor(ren, plate_shd.r, plate_shd.g, plate_shd.b, 255);
            SDL_RenderFillRect(ren, &plate_outer);
            SDL_SetRenderDrawColor(ren, plate_mid.r, plate_mid.g, plate_mid.b, 255);
            SDL_RenderFillRect(ren, &plate_inner);

            /* 台座長方形の正確なXY中心に円形ノブをセンタリング */
            float plate_cx = (float)plate_inner.x + (float)plate_inner.w * 0.5f;
            float plate_cy = (float)plate_inner.y + (float)plate_inner.h * 0.5f;

            SDL_Color knob_rim = shade_color(118, 86, 26, depth, -6);
            SDL_Color knob_mid = shade_color(235, 194, 74, depth, 14);
            SDL_Color knob_hi  = shade_color(255, 248, 210, depth, 24);
            fill_circle_grad(ren, plate_cx, plate_cy, kr, knob_rim, knob_mid, knob_hi);
        }

        /* 鍵付き扉: ドア中央に立体的な南京錠（丸アーチシャックル＋面取りグラデーション本体＋丸と棒の鍵穴） */
        if (wtype == WALL_LOCKED && dw >= 10 && dh >= 14) {
            int pad_w = (dw * 38) / 100;
            if (pad_w < 8) pad_w = 8;
            if (pad_w > 34) pad_w = 34;
            int pad_h = (pad_w * 82) / 100;
            if (pad_h < 7) pad_h = 7;
            int px = dx + (dw - pad_w) / 2;
            int py = dy + (dh * 56) / 100 - pad_h / 2;

            float cx_p = (float)px + (float)pad_w * 0.5f;
            float sh_rx = (float)pad_w * 0.30f;
            float sh_ry = (float)pad_h * 0.42f;
            float sh_thick = (float)pad_w * 0.14f;
            if (sh_thick < 1.8f) sh_thick = 1.8f;
            if (sh_thick > 4.2f) sh_thick = 4.2f;
            float sh_cy = (float)py - sh_ry * 0.25f;

            SDL_Color sh_dark = shade_color(52, 58, 70, depth, -14);
            SDL_Color sh_mid  = shade_color(178, 188, 204, depth, 6);
            SDL_Color sh_hi   = shade_color(242, 248, 255, depth, 22);
            SDL_Color b_dark  = shade_color(84, 56, 14, depth, -14);
            SDL_Color b_rim   = shade_color(142, 98, 26, depth, -4);
            SDL_Color b_mid   = shade_color(224, 174, 48, depth, 8);
            SDL_Color b_hi    = shade_color(255, 232, 138, depth, 20);
            SDL_Color kh_rim  = shade_color(112, 78, 22, depth, -8);
            SDL_Color kh_col  = shade_color(24, 16, 8, depth, -18);

            /* 1) 扉面へのドロップシャドウ */
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, 12, 8, 4, 110);
            SDL_Rect drop_b = { px + 2, py + 2, pad_w, pad_h };
            SDL_RenderFillRect(ren, &drop_b);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

            /* 2) 丸パイプ状のU字シャックル (半円アーチ＋脚) */
            float sh_outer = sh_rx + sh_thick * 0.5f;
            float sh_inner = sh_rx - sh_thick * 0.5f;
            int sh_steps = 20;
            for (int i = 0; i < sh_steps; i++) {
                float a0 = 3.14159265f * ((float)i / (float)sh_steps);
                float a1 = 3.14159265f * ((float)(i + 1) / (float)sh_steps);
                float c0 = SDL_cosf(a0), s0 = SDL_sinf(a0);
                float c1 = SDL_cosf(a1), s1 = SDL_sinf(a1);

                /* 外影 */
                fill_quad(ren,
                    cx_p - c0 * (sh_outer + 0.8f), sh_cy - s0 * (sh_ry + sh_thick * 0.5f + 0.8f),
                    cx_p - c1 * (sh_outer + 0.8f), sh_cy - s1 * (sh_ry + sh_thick * 0.5f + 0.8f),
                    cx_p - c1 * sh_inner,          sh_cy - s1 * (sh_ry - sh_thick * 0.5f),
                    cx_p - c0 * sh_inner,          sh_cy - s0 * (sh_ry - sh_thick * 0.5f),
                    sh_dark);
                /* 金属ベース */
                fill_quad(ren,
                    cx_p - c0 * sh_outer, sh_cy - s0 * (sh_ry + sh_thick * 0.45f),
                    cx_p - c1 * sh_outer, sh_cy - s1 * (sh_ry + sh_thick * 0.45f),
                    cx_p - c1 * sh_inner, sh_cy - s1 * (sh_ry - sh_thick * 0.45f),
                    cx_p - c0 * sh_inner, sh_cy - s0 * (sh_ry - sh_thick * 0.45f),
                    sh_mid);
                /* 左上側の光沢ハイライト */
                if (i >= 2 && i <= sh_steps - 5) {
                    float r_hi0 = sh_inner + sh_thick * 0.62f;
                    float r_hi1 = sh_inner + sh_thick * 0.85f;
                    fill_quad(ren,
                        cx_p - c0 * r_hi1, sh_cy - s0 * (sh_ry + sh_thick * 0.25f),
                        cx_p - c1 * r_hi1, sh_cy - s1 * (sh_ry + sh_thick * 0.25f),
                        cx_p - c1 * r_hi0, sh_cy - s1 * (sh_ry + sh_thick * 0.02f),
                        cx_p - c0 * r_hi0, sh_cy - s0 * (sh_ry + sh_thick * 0.02f),
                        sh_hi);
                }
            }
            /* シャックルの縦脚 (左右) */
            float leg_w = sh_thick;
            float leg_top = sh_cy;
            float leg_bot = (float)py + 1.5f;
            SDL_Rect l_leg = { (int)(cx_p - sh_outer), (int)leg_top, (int)(leg_w + 0.5f), (int)(leg_bot - leg_top + 1) };
            SDL_Rect r_leg = { (int)(cx_p + sh_inner), (int)leg_top, (int)(leg_w + 0.5f), (int)(leg_bot - leg_top + 1) };
            SDL_SetRenderDrawColor(ren, sh_dark.r, sh_dark.g, sh_dark.b, 255);
            SDL_RenderFillRect(ren, &l_leg);
            SDL_RenderFillRect(ren, &r_leg);
            l_leg.w = (l_leg.w > 1) ? (l_leg.w - 1) : 1;
            r_leg.w = (r_leg.w > 1) ? (r_leg.w - 1) : 1;
            SDL_SetRenderDrawColor(ren, sh_mid.r, sh_mid.g, sh_mid.b, 255);
            SDL_RenderFillRect(ren, &l_leg);
            SDL_RenderFillRect(ren, &r_leg);
            SDL_SetRenderDrawColor(ren, sh_hi.r, sh_hi.g, sh_hi.b, 255);
            SDL_RenderDrawLine(ren, l_leg.x, l_leg.y, l_leg.x, l_leg.y + l_leg.h - 1);
            SDL_RenderDrawLine(ren, r_leg.x, r_leg.y, r_leg.x, r_leg.y + r_leg.h - 1);

            /* 3) 面取り＋グラデーション付き真鍮本体 */
            int ch = (pad_w >= 16) ? 2 : 1;
            for (int row = 0; row < pad_h; row++) {
                float t = (pad_h > 1) ? ((float)row / (float)(pad_h - 1)) : 0.0f;
                int inset = 0;
                if (row < ch) inset = ch - row;
                else if (row >= pad_h - ch) inset = row - (pad_h - ch - 1);

                Uint8 cr, cg, cb;
                if (t < 0.35f) {
                    float u = t / 0.35f;
                    cr = (Uint8)(b_hi.r + (b_mid.r - b_hi.r) * u);
                    cg = (Uint8)(b_hi.g + (b_mid.g - b_hi.g) * u);
                    cb = (Uint8)(b_hi.b + (b_mid.b - b_hi.b) * u);
                } else {
                    float u = (t - 0.35f) / 0.65f;
                    cr = (Uint8)(b_mid.r + (b_rim.r - b_mid.r) * u);
                    cg = (Uint8)(b_mid.g + (b_rim.g - b_mid.g) * u);
                    cb = (Uint8)(b_mid.b + (b_rim.b - b_mid.b) * u);
                }
                SDL_SetRenderDrawColor(ren, cr, cg, cb, 255);
                SDL_RenderDrawLine(ren, px + inset, py + row, px + pad_w - 1 - inset, py + row);
            }
            /* 本体の立体エッジ (上・左ハイライト / 下・右シャドウ) */
            SDL_SetRenderDrawColor(ren, b_dark.r, b_dark.g, b_dark.b, 255);
            SDL_RenderDrawLine(ren, px + ch, py + pad_h - 1, px + pad_w - 1 - ch, py + pad_h - 1);
            SDL_RenderDrawLine(ren, px + pad_w - 1, py + ch, px + pad_w - 1, py + pad_h - 1 - ch);
            SDL_SetRenderDrawColor(ren, b_hi.r, b_hi.g, b_hi.b, 255);
            SDL_RenderDrawLine(ren, px + ch, py, px + pad_w - 1 - ch, py);
            SDL_RenderDrawLine(ren, px, py + ch, px, py + pad_h - 1 - ch);

            /* 4) 鍵穴 (丸い穴 ＋ 下へ広がる棒/台形スリット) */
            float kh_cx = cx_p;
            float kh_cy = (float)py + (float)pad_h * 0.40f;
            float kh_r  = (float)pad_w * 0.12f;
            if (kh_r < 1.5f) kh_r = 1.5f;
            if (kh_r > 4.2f) kh_r = 4.2f;

            /* 鍵穴の縁取り (凹み感) */
            fill_circle_grad(ren, kh_cx, kh_cy, kh_r + 0.7f, kh_rim, kh_rim, b_hi);
            /* 丸い穴本体 */
            fill_circle_grad(ren, kh_cx, kh_cy, kh_r, kh_col, kh_col, shade_color(48, 36, 20, depth, -12));
            /* 棒 (下へ少し広がる台形スリット) */
            float sl_top = kh_cy + kh_r * 0.35f;
            float sl_bot = (float)py + (float)pad_h * 0.80f;
            float sl_hw_t = kh_r * 0.45f;
            float sl_hw_b = kh_r * 0.78f;
            if (sl_hw_t < 0.8f) sl_hw_t = 0.8f;
            if (sl_hw_b < 1.1f) sl_hw_b = 1.1f;
            fill_quad(ren,
                kh_cx - sl_hw_t, sl_top,
                kh_cx + sl_hw_t, sl_top,
                kh_cx + sl_hw_b, sl_bot,
                kh_cx - sl_hw_b, sl_bot,
                kh_col);
        }

        /* こちら側に閂がある場合は太い木製の閂（かんぬき）と受け金具を描画 */
        if (wtype == WALL_BARRED_POS || wtype == WALL_BARRED_NEG) {
            bool bar_on_far = false;
            if ((front_dir == DIR_N || front_dir == DIR_E) && wtype == WALL_BARRED_POS) bar_on_far = true;
            if ((front_dir == DIR_S || front_dir == DIR_W) && wtype == WALL_BARRED_NEG) bar_on_far = true;
            if (!bar_on_far && dw >= 8 && dh >= 12) {
                int bar_h = dh / 11;
                if (bar_h < 3) bar_h = 3;
                int bar_y = dy + (dh * 46) / 100 - bar_h / 2;
                int ov = (fw >= 3) ? (fw - 1) : 2;
                int bar_x = dx - ov;
                int bar_w = dw + ov * 2;

                SDL_Color bar_shd  = shade_color(58, 34, 14, depth, -12);
                SDL_Color bar_wood = shade_color(124, 74, 30, depth, 4);
                SDL_Color bar_hi   = shade_color(168, 108, 48, depth, 14);
                SDL_Color iron_c   = shade_color(64, 70, 82, depth, -4);
                SDL_Color iron_hi  = shade_color(120, 128, 142, depth, 10);

                SDL_Rect b_shd = { bar_x, bar_y + 1, bar_w, bar_h + 1 };
                SDL_SetRenderDrawColor(ren, bar_shd.r, bar_shd.g, bar_shd.b, 255);
                SDL_RenderFillRect(ren, &b_shd);

                SDL_Rect b_rect = { bar_x, bar_y, bar_w, bar_h };
                SDL_SetRenderDrawColor(ren, bar_wood.r, bar_wood.g, bar_wood.b, 255);
                SDL_RenderFillRect(ren, &b_rect);
                SDL_SetRenderDrawColor(ren, bar_hi.r, bar_hi.g, bar_hi.b, 255);
                SDL_RenderDrawLine(ren, bar_x, bar_y, bar_x + bar_w - 1, bar_y);
                SDL_SetRenderDrawColor(ren, bar_shd.r, bar_shd.g, bar_shd.b, 255);
                SDL_RenderDrawRect(ren, &b_rect);

                /* 左右の鉄製受け金具（ブラケット） */
                int br_w = dw / 9;
                if (br_w < 3) br_w = 3;
                int br_h = bar_h + 4;
                int br_y = bar_y - 2;
                SDL_Rect br_l = { dx + dw / 6, br_y, br_w, br_h };
                SDL_Rect br_r = { dx + dw - dw / 6 - br_w, br_y, br_w, br_h };
                SDL_SetRenderDrawColor(ren, iron_c.r, iron_c.g, iron_c.b, 255);
                SDL_RenderFillRect(ren, &br_l);
                SDL_RenderFillRect(ren, &br_r);
                SDL_SetRenderDrawColor(ren, iron_hi.r, iron_hi.g, iron_hi.b, 255);
                SDL_RenderDrawRect(ren, &br_l);
                SDL_RenderDrawRect(ren, &br_r);
            }
        }
    } else if (wtype == WALL_SECRET) {
        int dw = (r.w * 44) / 100;
        int dh = (r.h * 74) / 100;
        int dx = r.x + (r.w - dw) / 2;
        int dy = r.y + r.h - dh;
        SDL_Color sec_c  = shade_color(th->wall_secret.r, th->wall_secret.g, th->wall_secret.b, depth, 10);
        SDL_Color sec_hi = shade_color(th->wall_secret.r, th->wall_secret.g, th->wall_secret.b, depth, 24);
        SDL_Rect srect = { dx, dy, dw, dh };

        /* 破線輪郭と四隅のコーナーブラケット */
        SDL_SetRenderDrawColor(ren, sec_c.r, sec_c.g, sec_c.b, 255);
        for (int yy = dy; yy < dy + dh; yy += 6) {
            int seg = (yy + 3 <= dy + dh) ? 3 : (dy + dh - yy);
            SDL_RenderDrawLine(ren, dx, yy, dx, yy + seg);
            SDL_RenderDrawLine(ren, dx + dw, yy, dx + dw, yy + seg);
        }
        for (int xx = dx; xx < dx + dw; xx += 6) {
            int seg = (xx + 3 <= dx + dw) ? 3 : (dx + dw - xx);
            SDL_RenderDrawLine(ren, xx, dy, xx + seg, dy);
        }
        int brk = dw / 5;
        if (brk < 3) brk = 3;
        if (brk > 10) brk = 10;
        SDL_SetRenderDrawColor(ren, sec_hi.r, sec_hi.g, sec_hi.b, 255);
        SDL_RenderDrawLine(ren, srect.x, srect.y, srect.x + brk, srect.y);
        SDL_RenderDrawLine(ren, srect.x, srect.y, srect.x, srect.y + brk);
        SDL_RenderDrawLine(ren, srect.x + srect.w, srect.y, srect.x + srect.w - brk, srect.y);
        SDL_RenderDrawLine(ren, srect.x + srect.w, srect.y, srect.x + srect.w, srect.y + brk);
    } else if (wtype == WALL_ONEWAY_POS || wtype == WALL_ONEWAY_NEG) {
        bool pass_away = false;
        if ((front_dir == DIR_N || front_dir == DIR_E) && wtype == WALL_ONEWAY_POS) pass_away = true;
        if ((front_dir == DIR_S || front_dir == DIR_W) && wtype == WALL_ONEWAY_NEG) pass_away = true;

        int mx = r.x + r.w / 2;
        int my = r.y + r.h / 2;
        int tri = r.h / 5;
        if (tri < 5) tri = 5;
        char dir_ch = pass_away ? 'U' : 'D';

        SDL_Color acol_shd = shade_color(th->wall_oneway.r, th->wall_oneway.g, th->wall_oneway.b, depth, -14);
        SDL_Color acol     = shade_color(th->wall_oneway.r, th->wall_oneway.g, th->wall_oneway.b, depth, 18);
        SDL_Color acol_hi  = shade_color(255, 225, 210, depth, 20);

        /* 二重シェブロン矢印（奥行き方向インジケータ） */
        int off = tri / 2 + 2;
        SDL_SetRenderDrawColor(ren, acol_shd.r, acol_shd.g, acol_shd.b, 255);
        draw_arrow_triangle(ren, mx + 1, my - off + 1, dir_ch, (tri * 75) / 100);
        draw_arrow_triangle(ren, mx + 1, my + off + 1, dir_ch, tri);

        SDL_SetRenderDrawColor(ren, acol.r, acol.g, acol.b, 255);
        draw_arrow_triangle(ren, mx, my - off, dir_ch, (tri * 75) / 100);
        draw_arrow_triangle(ren, mx, my + off, dir_ch, tri);

        if (tri >= 8) {
            SDL_SetRenderDrawColor(ren, acol_hi.r, acol_hi.g, acol_hi.b, 255);
            draw_arrow_triangle(ren, mx, my - off, dir_ch, (tri * 45) / 100);
        }
    }
}

static void draw_3d_side_wall(SDL_Renderer *ren, int fx, int fy1, int fy2,
                              int bx, int by1, int by2, uint8_t wtype, int depth) {
    const ThemePalette *th = cur_theme();
    if (wtype == WALL_GRATE) {
        SDL_Color bar_shd = shade_color(th->wall_grate.r, th->wall_grate.g, th->wall_grate.b, depth, -18);
        SDL_Color bar_col = shade_color(th->wall_grate.r, th->wall_grate.g, th->wall_grate.b, depth, -2);
        SDL_Color hi_col  = shade_color(th->wall_grate.r, th->wall_grate.g, th->wall_grate.b, depth, 18);

        SDL_SetRenderDrawColor(ren, bar_col.r, bar_col.g, bar_col.b, 255);
        SDL_RenderDrawLine(ren, fx, fy1, bx, by1);
        SDL_RenderDrawLine(ren, fx, fy2, bx, by2);
        SDL_RenderDrawLine(ren, bx, by1, bx, by2);
        SDL_RenderDrawLine(ren, fx, fy1, fx, fy2);

        for (int i = 1; i <= 4; i++) {
            int mx = fx + ((bx - fx) * i) / 5;
            int mt = fy1 + ((by1 - fy1) * i) / 5;
            int mb = fy2 + ((by2 - fy2) * i) / 5;
            SDL_SetRenderDrawColor(ren, bar_shd.r, bar_shd.g, bar_shd.b, 255);
            SDL_RenderDrawLine(ren, mx + 1, mt, mx + 1, mb);
            SDL_SetRenderDrawColor(ren, hi_col.r, hi_col.g, hi_col.b, 255);
            SDL_RenderDrawLine(ren, mx, mt, mx, mb);
        }
        int f_mid1 = fy1 + (fy2 - fy1) / 3;
        int b_mid1 = by1 + (by2 - by1) / 3;
        int f_mid2 = fy1 + ((fy2 - fy1) * 2) / 3;
        int b_mid2 = by1 + ((by2 - by1) * 2) / 3;
        SDL_SetRenderDrawColor(ren, bar_col.r, bar_col.g, bar_col.b, 255);
        SDL_RenderDrawLine(ren, fx, f_mid1, bx, b_mid1);
        SDL_RenderDrawLine(ren, fx, f_mid2, bx, b_mid2);
        return;
    }

    SDL_Color base = shade_color(th->fp_wall_base.r, th->fp_wall_base.g, th->fp_wall_base.b, depth, -8);
    SDL_Color edge = shade_color(th->fp_wall_edge.r, th->fp_wall_edge.g, th->fp_wall_edge.b, depth, 2);
    SDL_Color seam = shade_color(th->fp_wall_seam.r, th->fp_wall_seam.g, th->fp_wall_seam.b, depth, -6);
    SDL_Color hi   = shade_color(th->fp_wall_base.r, th->fp_wall_base.g, th->fp_wall_base.b, depth, 6);

    if (wtype == WALL_ONEWAY_POS || wtype == WALL_ONEWAY_NEG) {
        base = shade_color(82, 46, 52, depth, -4);
        edge = shade_color(th->wall_oneway.r, th->wall_oneway.g, th->wall_oneway.b, depth, 2);
        seam = shade_color(56, 30, 36, depth, -6);
        hi   = shade_color(110, 62, 70, depth, 6);
    }

    fill_quad(ren,
        (float)fx, (float)fy1,
        (float)bx, (float)by1,
        (float)bx, (float)by2,
        (float)fx, (float)fy2,
        base);

    /* 側面石積みの横目地＋互い違い縦目地 */
    int rows = 4;
    for (int row = 1; row < rows; row++) {
        int ly1 = fy1 + ((fy2 - fy1) * row) / rows;
        int ly2 = by1 + ((by2 - by1) * row) / rows;
        SDL_SetRenderDrawColor(ren, seam.r, seam.g, seam.b, 255);
        SDL_RenderDrawLine(ren, fx, ly1, bx, ly2);
        SDL_SetRenderDrawColor(ren, hi.r, hi.g, hi.b, 255);
        SDL_RenderDrawLine(ren, fx, ly1 + 1, bx, ly2 + 1);
    }
    for (int row = 0; row < rows; row++) {
        int pct = (row % 2 == 0) ? 35 : 70;
        int vx  = fx + ((bx - fx) * pct) / 100;
        int vt_full = fy1 + ((by1 - fy1) * pct) / 100;
        int vb_full = fy2 + ((by2 - fy2) * pct) / 100;
        int vy1 = vt_full + ((vb_full - vt_full) * row) / rows;
        int vy2 = vt_full + ((vb_full - vt_full) * (row + 1)) / rows;
        SDL_SetRenderDrawColor(ren, seam.r, seam.g, seam.b, 255);
        SDL_RenderDrawLine(ren, vx, vy1, vx, vy2);
    }

    SDL_SetRenderDrawColor(ren, edge.r, edge.g, edge.b, 255);
    SDL_RenderDrawLine(ren, fx, fy1, bx, by1);
    SDL_RenderDrawLine(ren, fx, fy2, bx, by2);
    SDL_RenderDrawLine(ren, bx, by1, bx, by2);
    SDL_RenderDrawLine(ren, fx, fy1, fx, fy2);

    if (wtype == WALL_DOOR || wtype == WALL_LOCKED || wtype == WALL_SECRET || wtype == WALL_BARRED_POS || wtype == WALL_BARRED_NEG) {
        int x_a = fx + ((bx - fx) * 26) / 100;
        int x_b = fx + ((bx - fx) * 74) / 100;
        int t_a = fy1 + ((by1 - fy1) * 26) / 100;
        int t_b = fy1 + ((by1 - fy1) * 74) / 100;
        int b_a = fy2 + ((by2 - fy2) * 26) / 100;
        int b_b = fy2 + ((by2 - fy2) * 74) / 100;

        int d_top_a = b_a - ((b_a - t_a) * 76) / 100;
        int d_top_b = b_b - ((b_b - t_b) * 76) / 100;

        if (wtype == WALL_DOOR || wtype == WALL_LOCKED || wtype == WALL_BARRED_POS || wtype == WALL_BARRED_NEG) {
            SDL_Color frame_c = shade_color(126, 132, 146, depth, 2);
            SDL_Color wood    = shade_color(150, 98, 40, depth, 2);
            SDL_Color wood_hi = shade_color(178, 120, 56, depth, 8);
            SDL_Color wood_d  = shade_color(92, 58, 20, depth, -6);

            /* 石造り額縁 */
            int fx_a = fx + ((bx - fx) * 22) / 100;
            int fx_b = fx + ((bx - fx) * 78) / 100;
            int ft_a = fy1 + ((by1 - fy1) * 22) / 100;
            int ft_b = fy1 + ((by1 - fy1) * 78) / 100;
            int fb_a = fy2 + ((by2 - fy2) * 22) / 100;
            int fb_b = fy2 + ((by2 - fy2) * 78) / 100;
            int fd_top_a = fb_a - ((fb_a - ft_a) * 80) / 100;
            int fd_top_b = fb_b - ((fb_b - ft_b) * 80) / 100;

            fill_quad(ren,
                (float)fx_a, (float)fd_top_a,
                (float)fx_b, (float)fd_top_b,
                (float)fx_b, (float)fb_b,
                (float)fx_a, (float)fb_a,
                frame_c);

            fill_quad(ren,
                (float)x_a, (float)d_top_a,
                (float)x_b, (float)d_top_b,
                (float)x_b, (float)b_b,
                (float)x_a, (float)b_a,
                wood);

            /* 中央縦桟とハイライト */
            int tm = (d_top_a + d_top_b) / 2;
            int bm = (b_a + b_b) / 2;
            SDL_SetRenderDrawColor(ren, wood_hi.r, wood_hi.g, wood_hi.b, 255);
            SDL_RenderDrawLine(ren, x_a, b_a, x_a, d_top_a);
            SDL_RenderDrawLine(ren, x_a, d_top_a, x_b, d_top_b);

            SDL_SetRenderDrawColor(ren, wood_d.r, wood_d.g, wood_d.b, 255);
            SDL_RenderDrawLine(ren, x_b, d_top_b, x_b, b_b);

            /* 鍵付き扉: 側面ドアのパースに合わせた立体的な南京錠を描画 */
            if (wtype == WALL_LOCKED) {
                float u_c = 0.50f;
                float u_hw = 0.16f; /* ドア幅に対する南京錠の半幅 */
                float u0 = u_c - u_hw;
                float u1 = u_c + u_hw;

                float dt0 = (float)d_top_a + (float)(d_top_b - d_top_a) * u0;
                float db0 = (float)b_a     + (float)(b_b     - b_a)     * u0;
                float dt1 = (float)d_top_a + (float)(d_top_b - d_top_a) * u1;
                float db1 = (float)b_a     + (float)(b_b     - b_a)     * u1;

                float px0 = (float)x_a + (float)(x_b - x_a) * u0;
                float px1 = (float)x_a + (float)(x_b - x_a) * u1;

                /* ドア高さの 50%〜66% の位置に配置（正面と高さを揃える） */
                float y_t0 = dt0 + (db0 - dt0) * 0.50f;
                float y_b0 = dt0 + (db0 - dt0) * 0.66f;
                float y_t1 = dt1 + (db1 - dt1) * 0.50f;
                float y_b1 = dt1 + (db1 - dt1) * 0.66f;

                int door_w_abs = (x_b > x_a) ? (x_b - x_a) : (x_a - x_b);
                if (door_w_abs >= 10) {
                    SDL_Color sh_mid  = shade_color(178, 188, 204, depth, 6);
                    SDL_Color sh_hi   = shade_color(242, 248, 255, depth, 22);
                    SDL_Color b_dark  = shade_color(84, 56, 14, depth, -14);
                    SDL_Color b_rim   = shade_color(142, 98, 26, depth, -4);
                    SDL_Color b_mid   = shade_color(224, 174, 48, depth, 8);
                    SDL_Color b_hi    = shade_color(255, 232, 138, depth, 20);
                    SDL_Color kh_col  = shade_color(24, 16, 8, depth, -18);

                    /* 1) パースに沿った半透明ドロップシャドウ */
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                    SDL_Color shd_c = { 12, 8, 4, 100 };
                    float s_dx = (fx < bx) ? 1.5f : -1.5f;
                    fill_quad(ren,
                        px0 + s_dx, y_t0 + 1.5f,
                        px1 + s_dx, y_t1 + 1.5f,
                        px1 + s_dx, y_b1 + 1.5f,
                        px0 + s_dx, y_b0 + 1.5f,
                        shd_c);
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

                    /* 2) パースに沿った半円アーチ型シャックル */
                    float su_c = 0.50f;
                    float su_r = u_hw * 0.62f;
                    float sh_h_frac = 0.08f;
                    int sh_steps = 12;
                    for (int i = 0; i < sh_steps; i++) {
                        float a0 = 3.14159265f * ((float)i / (float)sh_steps);
                        float a1 = 3.14159265f * ((float)(i + 1) / (float)sh_steps);
                        float c0 = SDL_cosf(a0), s0 = SDL_sinf(a0);
                        float c1 = SDL_cosf(a1), s1 = SDL_sinf(a1);

                        float u_o0 = su_c - c0 * su_r * 1.18f;
                        float u_i0 = su_c - c0 * su_r * 0.72f;
                        float u_o1 = su_c - c1 * su_r * 1.18f;
                        float u_i1 = su_c - c1 * su_r * 0.72f;

                        float ox0 = (float)x_a + (float)(x_b - x_a) * u_o0;
                        float ix0 = (float)x_a + (float)(x_b - x_a) * u_i0;
                        float ox1 = (float)x_a + (float)(x_b - x_a) * u_o1;
                        float ix1 = (float)x_a + (float)(x_b - x_a) * u_i1;

                        float d_t_o0 = (float)d_top_a + (float)(d_top_b - d_top_a) * u_o0;
                        float d_b_o0 = (float)b_a     + (float)(b_b     - b_a)     * u_o0;
                        float d_t_i0 = (float)d_top_a + (float)(d_top_b - d_top_a) * u_i0;
                        float d_b_i0 = (float)b_a     + (float)(b_b     - b_a)     * u_i0;
                        float d_t_o1 = (float)d_top_a + (float)(d_top_b - d_top_a) * u_o1;
                        float d_b_o1 = (float)b_a     + (float)(b_b     - b_a)     * u_o1;
                        float d_t_i1 = (float)d_top_a + (float)(d_top_b - d_top_a) * u_i1;
                        float d_b_i1 = (float)b_a     + (float)(b_b     - b_a)     * u_i1;

                        float oy0 = d_t_o0 + (d_b_o0 - d_t_o0) * (0.50f - s0 * sh_h_frac);
                        float iy0 = d_t_i0 + (d_b_i0 - d_t_i0) * (0.50f - s0 * sh_h_frac * 0.72f);
                        float oy1 = d_t_o1 + (d_b_o1 - d_t_o1) * (0.50f - s1 * sh_h_frac);
                        float iy1 = d_t_i1 + (d_b_i1 - d_t_i1) * (0.50f - s1 * sh_h_frac * 0.72f);

                        fill_quad(ren, ox0, oy0, ox1, oy1, ix1, iy1, ix0, iy0,
                                  (i >= 2 && i <= sh_steps - 4) ? sh_hi : sh_mid);
                    }

                    /* 3) パースに沿った真鍮グラデーション本体 (上半分・下半分で明暗) */
                    float ym0 = (y_t0 + y_b0) * 0.5f;
                    float ym1 = (y_t1 + y_b1) * 0.5f;
                    fill_quad(ren, px0, y_t0, px1, y_t1, px1, ym1, px0, ym0, b_hi);
                    fill_quad(ren, px0, ym0,  px1, ym1,  px1, y_b1, px0, y_b0, b_mid);
                    /* 下部の暗部バンド */
                    float yd0 = y_t0 + (y_b0 - y_t0) * 0.78f;
                    float yd1 = y_t1 + (y_b1 - y_t1) * 0.78f;
                    fill_quad(ren, px0, yd0, px1, yd1, px1, y_b1, px0, y_b0, b_rim);

                    /* 本体枠線 */
                    SDL_SetRenderDrawColor(ren, b_dark.r, b_dark.g, b_dark.b, 255);
                    SDL_RenderDrawLine(ren, (int)px0, (int)y_t0, (int)px1, (int)y_t1);
                    SDL_RenderDrawLine(ren, (int)px1, (int)y_t1, (int)px1, (int)y_b1);
                    SDL_RenderDrawLine(ren, (int)px1, (int)y_b1, (int)px0, (int)y_b0);
                    SDL_RenderDrawLine(ren, (int)px0, (int)y_b0, (int)px0, (int)y_t0);

                    /* 4) 鍵穴 (丸＋台形スリット) */
                    float kh_x = (px0 + px1) * 0.5f;
                    float kh_yt = (y_t0 + y_t1) * 0.5f;
                    float kh_yb = (y_b0 + y_b1) * 0.5f;
                    float kh_h = kh_yb - kh_yt;
                    float kh_cy = kh_yt + kh_h * 0.42f;
                    float kh_r = kh_h * 0.14f;
                    if (kh_r < 1.2f) kh_r = 1.2f;
                    if (kh_r > 3.2f) kh_r = 3.2f;

                    fill_circle_grad(ren, kh_x, kh_cy, kh_r, kh_col, kh_col, kh_col);
                    float sl_bot = kh_yt + kh_h * 0.80f;
                    fill_quad(ren,
                        kh_x - kh_r * 0.42f, kh_cy + kh_r * 0.30f,
                        kh_x + kh_r * 0.42f, kh_cy + kh_r * 0.30f,
                        kh_x + kh_r * 0.72f, sl_bot,
                        kh_x - kh_r * 0.72f, sl_bot,
                        kh_col);
                }
            }

            /* 側面ドア用の円形金属ノブ＆台座（常にドアに向かって右側に配置） */
            int door_w_abs = (x_b > x_a) ? (x_b - x_a) : (x_a - x_b);
            int door_h_abs = bm - tm;
            if (door_w_abs >= 8 && door_h_abs >= 14) {
                float skr = (float)door_w_abs / 12.0f;
                if (skr < 1.5f) skr = 1.5f;
                if (skr > 4.5f) skr = 4.5f;

                /* fx < bx（左壁）なら奥側(0.87)、fx > bx（右壁）なら手前側(0.13)が常に画面右側になる */
                float u_knob = (fx < bx) ? 0.87f : 0.13f;
                float skx = (float)x_a + (float)(x_b - x_a) * u_knob;
                float d_top_k = (float)d_top_a + (float)(d_top_b - d_top_a) * u_knob;
                float d_bot_k = (float)b_a + (float)(b_b - b_a) * u_knob;
                float sky = (d_top_k + d_bot_k) * 0.50f;

                /* 斜め面に沿った台座プレート */
                float du = (skr + 1.5f) / (float)door_w_abs;
                if (du > 0.08f) du = 0.08f;
                float u0 = u_knob - du;
                float u1 = u_knob + du;
                float px0 = (float)x_a + (float)(x_b - x_a) * u0;
                float px1 = (float)x_a + (float)(x_b - x_a) * u1;
                float py0_c = ((float)d_top_a + (float)(d_top_b - d_top_a) * u0 + (float)b_a + (float)(b_b - b_a) * u0) * 0.5f;
                float py1_c = ((float)d_top_a + (float)(d_top_b - d_top_a) * u1 + (float)b_a + (float)(b_b - b_a) * u1) * 0.5f;
                float ph_half = skr + 2.5f;

                SDL_Color s_plate_shd = shade_color(68, 48, 20, depth, -12);
                SDL_Color s_plate_mid = shade_color(170, 134, 58, depth, 4);
                fill_quad(ren,
                    px0, py0_c - ph_half - 1.0f,
                    px1, py1_c - ph_half - 1.0f,
                    px1, py1_c + ph_half + 1.0f,
                    px0, py0_c + ph_half + 1.0f,
                    s_plate_shd);
                fill_quad(ren,
                    px0, py0_c - ph_half,
                    px1, py1_c - ph_half,
                    px1, py1_c + ph_half,
                    px0, py0_c + ph_half,
                    s_plate_mid);

                SDL_Color sk_rim = shade_color(110, 80, 24, depth, -8);
                SDL_Color sk_mid = shade_color(224, 182, 68, depth, 10);
                SDL_Color sk_hi  = shade_color(255, 244, 200, depth, 18);
                fill_circle_grad(ren, skx, sky, skr, sk_rim, sk_mid, sk_hi);
            }
        } else {
            SDL_Color sec_c = shade_color(th->wall_secret.r, th->wall_secret.g, th->wall_secret.b, depth, 6);
            SDL_SetRenderDrawColor(ren, sec_c.r, sec_c.g, sec_c.b, 255);
            SDL_RenderDrawLine(ren, x_a, b_a, x_a, d_top_a);
            SDL_RenderDrawLine(ren, x_a, d_top_a, x_b, d_top_b);
            SDL_RenderDrawLine(ren, x_b, d_top_b, x_b, b_b);
        }
    } else if (wtype == WALL_ONEWAY_POS || wtype == WALL_ONEWAY_NEG) {
        int mid_x = (fx + bx) / 2;
        int tri = ((fy2 + by2) / 2 - (fy1 + by1) / 2) / 6;
        if (tri < 3) tri = 3;
        int cy_mid = ((fy1 + by1) / 2 + (fy2 + by2) / 2) / 2;
        SDL_Color acol = shade_color(th->wall_oneway.r, th->wall_oneway.g, th->wall_oneway.b, depth, 10);
        SDL_SetRenderDrawColor(ren, acol.r, acol.g, acol.b, 255);
        draw_arrow_triangle(ren, mid_x, cy_mid - tri / 2, 'U', (tri * 80) / 100);
        draw_arrow_triangle(ren, mid_x, cy_mid + tri / 2, 'U', tri);
    }
}

static void render_first_person_view(SDL_Renderer *ren, int vx, int vy, int vw, int vh) {
    const ThemePalette *th = cur_theme();
    SDL_Rect vp = {vx, vy, vw, vh};
    SDL_RenderSetClipRect(ren, &vp);

    int f = map.cur_floor;
    int sz = map.size;
    int d = map.dir;
    int left_dir = (d + 3) % 4;
    int right_dir = (d + 1) % 4;

    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { 1, 0, -1, 0 };

    Cell *here = &map.grid[f][map.cy][map.cx];
    bool in_dark = (here->tile == TILE_DARK);
    if (here->tile == TILE_ROCK) {
        SDL_SetRenderDrawColor(ren, 20, 22, 26, 255);
        SDL_RenderFillRect(ren, &vp);
        SDL_Color col_rock = {195, 202, 212, 255};
        const char *msg = (ui_lang == LANG_JA) ? "＊ いしのなかにいる ＊" : "** YOU ARE IN ROCK **";
        draw_text_centered(ren, font_sm, msg, vx, vy, vw, vh, col_rock);
        SDL_RenderSetClipRect(ren, NULL);
        SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
        SDL_RenderDrawRect(ren, &vp);
        return;
    }

    int top_h = loaded_font_base + 8;
    int bot_h = loaded_font_base + 8;
    int eff_y = vy + top_h;
    int eff_h = vh - top_h - bot_h;
    if (eff_h < 40) {
        eff_y = vy;
        eff_h = vh;
    }

    int ceil_h = (eff_h * 34) / 100;
    int floor_h = eff_h - ceil_h;
    int cy = eff_y + ceil_h;

    int top_span = cy - vy;
    int bot_span = (vy + vh) - cy;
    if (top_span < 1) top_span = 1;
    if (bot_span < 1) bot_span = 1;

    for (int y = vy; y < cy; y++) {
        int dist = cy - y;
        Uint8 r = (Uint8)(th->fp_sky_far.r + ((th->fp_sky_near.r - th->fp_sky_far.r) * dist) / top_span);
        Uint8 g = (Uint8)(th->fp_sky_far.g + ((th->fp_sky_near.g - th->fp_sky_far.g) * dist) / top_span);
        Uint8 b = (Uint8)(th->fp_sky_far.b + ((th->fp_sky_near.b - th->fp_sky_far.b) * dist) / top_span);
        SDL_SetRenderDrawColor(ren, r, g, b, 255);
        SDL_RenderDrawLine(ren, vx, y, vx + vw, y);
    }
    for (int y = cy; y < vy + vh; y++) {
        int dist = y - cy;
        Uint8 r = (Uint8)(th->fp_floor_far.r + ((th->fp_floor_near.r - th->fp_floor_far.r) * dist) / bot_span);
        Uint8 g = (Uint8)(th->fp_floor_far.g + ((th->fp_floor_near.g - th->fp_floor_far.g) * dist) / bot_span);
        Uint8 b = (Uint8)(th->fp_floor_far.b + ((th->fp_floor_near.b - th->fp_floor_far.b) * dist) / bot_span);
        SDL_SetRenderDrawColor(ren, r, g, b, 255);
        SDL_RenderDrawLine(ren, vx, y, vx + vw, y);
    }

    /* 透視投影フレーム (奥行き 0..5) */
    const int max_depth = 5;
    SDL_Rect frame[6];
    int cx = vx + vw / 2;

    static const int scale_pct[6] = { 100, 56, 32, 19, 11, 6 };
    for (int i = 0; i <= max_depth; i++) {
        int fw = (vw * scale_pct[i]) / 100;
        int f_ceil = (ceil_h * scale_pct[i]) / 100;
        int f_floor = (floor_h * scale_pct[i]) / 100;
        frame[i].x = cx - fw / 2;
        frame[i].y = cy - f_ceil;
        frame[i].w = fw;
        frame[i].h = f_ceil + f_floor;
    }

    last_fp_frame0 = frame[0];
    last_fp_frame1 = frame[1];

    /* 最奥の消失点帯 */
    SDL_Rect horizon_band = { vx, frame[max_depth].y, vw, frame[max_depth].h };
    SDL_SetRenderDrawColor(ren, th->fp_sky_far.r, th->fp_sky_far.g, th->fp_sky_far.b, 255);
    SDL_RenderFillRect(ren, &horizon_band);

    /* 現在地がワープ床なら、プレイヤー視点でのワープ先相対位置(fwd, side)を算出 */
    bool show_3d_warp = false;
    int warp_fwd = -1;
    int warp_side = 0;
    if (!tp_mode && !warp_select_mode && has_valid_warp_dest(f, map.cx, map.cy)) {
        const WarpDest *wd = &map.warps[f][map.cy][map.cx];
        int gx = calc_shortest_delta(map.cx, wd->dest_x, sz);
        int gy = calc_shortest_delta(map.cy, wd->dest_y, sz);
        warp_fwd  = gx * dx[d] + gy * dy[d];
        warp_side = gx * dx[right_dir] + gy * dy[right_dir];
        show_3d_warp = true;
    }

    /* 奥の階層から手前へペインターアルゴリズムで描画 (画面の左右端まで展開) */
    for (int step = max_depth - 1; step >= 0; step--) {
        SDL_Rect f_near = frame[step];
        SDL_Rect f_far  = frame[step + 1];

        int far_w = (f_far.w > 0) ? f_far.w : 1;
        int max_lat = (vw / 2) / far_w + 2;
        if (max_lat > 10) max_lat = 10;

        int base_x = (map.cx + dx[d] * step + sz * 16) % sz;
        int base_y = (map.cy + dy[d] * step + sz * 16) % sz;

        /* 1) 該当奥行きの床・床オブジェクトを描画 */
        for (int lat = -max_lat; lat <= max_lat; lat++) {
            int tx = (base_x + dx[right_dir] * lat + sz * 16) % sz;
            int ty = (base_y + dy[right_dir] * lat + sz * 16) % sz;
            Cell *c = &map.grid[f][ty][tx];

            SDL_Rect cell_near = {
                f_near.x + lat * f_near.w,
                f_near.y,
                f_near.w,
                f_near.h
            };
            SDL_Rect cell_far = {
                f_far.x + lat * f_far.w,
                f_far.y,
                f_far.w,
                f_far.h
            };

            if (cell_near.x + cell_near.w < vx && cell_far.x + cell_far.w < vx) continue;
            if (cell_near.x > vx + vw && cell_far.x > vx + vw) continue;

            draw_3d_floor_feature(ren, cell_near, cell_far, c, step);
        }

        /* 1.5) 床面上のワープ先強調表示とL字半透明青矢印（1ステップ1回のみ描画） */
        if (show_3d_warp && warp_fwd >= 0 && warp_fwd < max_depth && abs(warp_side) <= max_lat) {
            draw_3d_warp_overlay_step(ren, f_near, f_far, step, warp_fwd, warp_side);
        }

        /* 2) 正面壁を外側から中央に向かって描画 */
        for (int lat_abs = max_lat; lat_abs >= 0; lat_abs--) {
            for (int side = 0; side < 2; side++) {
                if (lat_abs == 0 && side == 1) continue;
                int lat = (side == 0) ? -lat_abs : lat_abs;

                int fx0 = f_far.x + lat * f_far.w;
                int fx1 = fx0 + f_far.w;
                if (fx1 < vx || fx0 > vx + vw) continue;

                int tx = (base_x + dx[right_dir] * lat + sz * 16) % sz;
                int ty = (base_y + dy[right_dir] * lat + sz * 16) % sz;
                Cell *c = &map.grid[f][ty][tx];

                uint8_t fw = get_cell_wall(c, d);
                if (fw != WALL_NONE) {
                    SDL_Rect front_r = { fx0, f_far.y, f_far.w, f_far.h };
                    draw_3d_front_wall(ren, front_r, fw, step, d);
                }
            }
        }

        /* 3) 側面壁を外側から中央に向かって描画 (手前に伸びる側面壁が奥・正面を上書き) */
        for (int lat_abs = max_lat; lat_abs >= 0; lat_abs--) {
            /* 左側列 (lat = -lat_abs) の左壁 */
            {
                int lat = -lat_abs;
                int near_lx = f_near.x + lat * f_near.w;
                int far_lx  = f_far.x  + lat * f_far.w;
                if (far_lx >= vx - f_near.w && near_lx <= vx + vw + f_near.w) {
                    int tx = (base_x + dx[right_dir] * lat + sz * 16) % sz;
                    int ty = (base_y + dy[right_dir] * lat + sz * 16) % sz;
                    Cell *c = &map.grid[f][ty][tx];
                    uint8_t lw = get_cell_wall(c, left_dir);
                    if (lw != WALL_NONE) {
                        draw_3d_side_wall(ren,
                            near_lx, f_near.y, f_near.y + f_near.h,
                            far_lx,  f_far.y,  f_far.y + f_far.h,
                            lw, step);
                    }
                }
            }
            /* 右側列 (lat = +lat_abs) の右壁 */
            {
                int lat = lat_abs;
                int near_rx = f_near.x + (lat + 1) * f_near.w;
                int far_rx  = f_far.x  + (lat + 1) * f_far.w;
                if (near_rx >= vx - f_near.w && far_rx <= vx + vw + f_near.w) {
                    int tx = (base_x + dx[right_dir] * lat + sz * 16) % sz;
                    int ty = (base_y + dy[right_dir] * lat + sz * 16) % sz;
                    Cell *c = &map.grid[f][ty][tx];
                    uint8_t rw = get_cell_wall(c, right_dir);
                    if (rw != WALL_NONE) {
                        draw_3d_side_wall(ren,
                            near_rx, f_near.y, f_near.y + f_near.h,
                            far_rx,  f_far.y,  f_far.y + f_far.h,
                            rw, step);
                    }
                }
            }
        }
    }

    /* ダークゾーン滞在中は3D描画の上に半透明の暗幕を被せてうっすら見せる */
    if (in_dark) {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 10, 8, 16, 190);
        SDL_RenderFillRect(ren, &vp);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        SDL_Color col_dark = {175, 145, 220, 255};
        const char *msg = (ui_lang == LANG_JA) ? "ダークゾーン（視界不良）" : "DARK ZONE (DIM)";
        draw_text_centered(ren, font_xs, msg, vx, vy + vh - bot_h - loaded_font_base - 8, vw, loaded_font_base + 6, col_dark);
    }

    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 215);
    SDL_Rect top_badge = {vx + 4, vy + 4, vw - 8, loaded_font_base + 4};
    SDL_RenderFillRect(ren, &top_badge);
    SDL_Rect bot_badge = {vx + 4, vy + vh - loaded_font_base - 6, vw - 8, loaded_font_base + 4};
    SDL_RenderFillRect(ren, &bot_badge);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

    char compass[128];
    const char *hint = "";
    if (view_mode == MODE_OVERVIEW) {
        snprintf(compass, sizeof(compass), "[%c] %s | %s",
                 DIR_CHARS[d],
                 ui_lang == LANG_JA ? DIR_NAMES_JA[d] : DIR_NAMES_EN[d],
                 ui_lang == LANG_JA ? "俯瞰3D (Ctrl+矢:向き維持移動)" : "Overview 3D (Ctrl+Arr:KeepDir)");
        draw_text(ren, font_xs, compass, vx + 8, vy + 6, th->accent_green);

        hint = (ui_lang == LANG_JA)
            ? "[/ \\:左右旋回 / Ctrl+矢:向き維持 / 3:キー / Tab:主観]"
            : "[/ \\:Turn L,R / Ctrl+Arr:KeepDir / 3:Keys / Tab:1stP]";
    } else {
        const char *clip_lbl = fp_noclip
            ? (ui_lang == LANG_JA ? "すり抜け:ON" : "NoClip:ON")
            : (ui_lang == LANG_JA ? "壁判定:ON" : "Collide:ON");
        const char *visit_lbl = fp_autovisit
            ? (ui_lang == LANG_JA ? "自動踏破:ON" : "AutoVisit:ON")
            : (ui_lang == LANG_JA ? "自動踏破:OFF" : "AutoVisit:OFF");
        const char *down_lbl = (fp_down_mode == FP_DOWN_STRAFE_BACK)
            ? (ui_lang == LANG_JA ? "↓:後退(維持)" : "Dn:Back")
            : ((fp_down_mode == FP_DOWN_TURN_BACK)
                ? (ui_lang == LANG_JA ? "↓:反転後退" : "Dn:Turn&Back")
                : (ui_lang == LANG_JA ? "↓:反転" : "Dn:Turn180"));
        snprintf(compass, sizeof(compass), "[%c] %s | %s | %s | %s",
                 DIR_CHARS[d], ui_lang == LANG_JA ? DIR_NAMES_JA[d] : DIR_NAMES_EN[d],
                 clip_lbl, visit_lbl, down_lbl);
        draw_text(ren, font_xs, compass, vx + 8, vy + 6,
                  fp_noclip ? th->accent_orange : (fp_autovisit ? th->accent_cyan : th->accent_green));

        hint = (ui_lang == LANG_JA)
            ? "[/ \\:横移動 / x:↓切替 / n:すり抜け / v:踏破 / 3:キー / Tab:俯瞰]"
            : "[/ \\:Strafe / x:DnMode / n:NoClip / v:Visit / 3:Keys / Tab:Over]";
    }
    draw_text(ren, font_xs, hint, vx + 8, vy + vh - loaded_font_base - 4, th->text_sub);

    /* 3D画面直接操作のマウスオーバー表示 */
    if (fp_hover_zone != FPZ_NONE && input_mode == INPUT_NONE &&
        !other_menu_open && !mouse_help_open && !wall_menu_open && !floor_menu_open) {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        if (fp_hover_zone == FPZ_MOVE_FWD || fp_hover_zone == FPZ_MOVE_BACK ||
            fp_hover_zone == FPZ_TURN_L || fp_hover_zone == FPZ_TURN_R) {
            SDL_Rect btn_r = { 0, 0, 44, 44 };
            int icon_id = MPAD_FWD;
            SDL_Color ic = th->accent_cyan;
            if (fp_hover_zone == FPZ_MOVE_FWD) {
                btn_r.x = vx + vw / 2 - 22;
                btn_r.y = vy + top_h + 6;
                icon_id = MPAD_FWD;
                ic = th->accent_cyan;
            } else if (fp_hover_zone == FPZ_MOVE_BACK) {
                btn_r.x = vx + vw / 2 - 22;
                btn_r.y = vy + vh - bot_h - 50;
                if (fp_down_mode == FP_DOWN_STRAFE_BACK) {
                    icon_id = MPAD_STRAFE_B;
                    ic = th->accent_cyan;
                } else if (fp_down_mode == FP_DOWN_TURN_BACK) {
                    icon_id = MPAD_BACK;
                    ic = th->accent_orange;
                } else {
                    icon_id = MPAD_TURN_180;
                    ic = th->accent_green;
                }
            } else if (fp_hover_zone == FPZ_TURN_L) {
                btn_r.x = vx + 8;
                btn_r.y = vy + vh / 2 - 22;
                icon_id = MPAD_TURN_L;
                ic = th->text_main;
            } else {
                btn_r.x = vx + vw - 52;
                btn_r.y = vy + vh / 2 - 22;
                icon_id = MPAD_TURN_R;
                ic = th->text_main;
            }
            SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 185);
            SDL_RenderFillRect(ren, &btn_r);
            SDL_SetRenderDrawColor(ren, ic.r, ic.g, ic.b, 220);
            SDL_RenderDrawRect(ren, &btn_r);
            draw_move_pad_icon(ren, icon_id, btn_r, ic);
        } else if (fp_hover_zone == FPZ_PLACE_FLOOR) {
            SDL_Color pc = th->accent_cyan;
            SDL_Rect fn = frame[0], ff = frame[1];
            float fn_y = (float)(fn.y + fn.h);
            float ff_y = (float)(ff.y + ff.h);
            SDL_Color fill_c = { pc.r, pc.g, pc.b, 55 };
            fill_quad(ren, (float)fn.x + 6, fn_y - 1, (float)ff.x + 2, ff_y + 1,
                           (float)(ff.x + ff.w) - 2, ff_y + 1, (float)(fn.x + fn.w) - 6, fn_y - 1, fill_c);
            SDL_SetRenderDrawColor(ren, pc.r, pc.g, pc.b, 165);
            SDL_RenderDrawLine(ren, ff.x + 2, (int)ff_y, ff.x + ff.w - 2, (int)ff_y);
        } else if (fp_hover_zone == FPZ_PLACE_WALL_F) {
            SDL_Rect fr = frame[1];
            SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 70);
            SDL_RenderFillRect(ren, &fr);
            SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 200);
            SDL_RenderDrawRect(ren, &fr);
        } else if (fp_hover_zone == FPZ_PLACE_WALL_L) {
            SDL_Rect fn = frame[0], ff = frame[1];
            SDL_Color fc = { th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 70 };
            fill_quad(ren, (float)fn.x, (float)fn.y, (float)ff.x, (float)ff.y,
                           (float)ff.x, (float)(ff.y + ff.h), (float)fn.x, (float)(fn.y + fn.h), fc);
        } else if (fp_hover_zone == FPZ_PLACE_WALL_R) {
            SDL_Rect fn = frame[0], ff = frame[1];
            SDL_Color fc = { th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 70 };
            fill_quad(ren, (float)(fn.x + fn.w), (float)fn.y, (float)(ff.x + ff.w), (float)ff.y,
                           (float)(ff.x + ff.w), (float)(ff.y + ff.h), (float)(fn.x + fn.w), (float)(fn.y + fn.h), fc);
        }
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    }

    /* ドラッグ移動直後の一瞬矢印フィードバック */
    if (fp_drag_flash_zone != FPZ_NONE) {
        Uint32 now_f = SDL_GetTicks();
        if (now_f < fp_drag_flash_until) {
            Uint32 rem = fp_drag_flash_until - now_f;
            float alpha_ratio = (float)rem / 300.0f;
            if (alpha_ratio > 1.0f) alpha_ratio = 1.0f;
            int bg_a = (int)(190.0f * alpha_ratio);
            int fg_a = (int)(255.0f * alpha_ratio);

            int icon_id = MPAD_FWD;
            SDL_Color ic = th->accent_cyan;
            if (fp_drag_flash_zone == FPZ_MOVE_BACK) {
                if (fp_down_mode == FP_DOWN_STRAFE_BACK) {
                    icon_id = MPAD_STRAFE_B;
                    ic = th->accent_cyan;
                } else if (fp_down_mode == FP_DOWN_TURN_BACK) {
                    icon_id = MPAD_BACK;
                    ic = th->accent_orange;
                } else {
                    icon_id = MPAD_TURN_180;
                    ic = th->accent_green;
                }
            } else if (fp_drag_flash_zone == FPZ_TURN_L) {
                icon_id = MPAD_TURN_L;
                ic = th->text_main;
            } else if (fp_drag_flash_zone == FPZ_TURN_R) {
                icon_id = MPAD_TURN_R;
                ic = th->text_main;
            }
            SDL_Rect fr = { vx + vw / 2 - 28, vy + vh / 2 - 28, 56, 56 };
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, bg_a);
            SDL_RenderFillRect(ren, &fr);
            SDL_SetRenderDrawColor(ren, ic.r, ic.g, ic.b, fg_a);
            SDL_RenderDrawRect(ren, &fr);
            ic.a = (Uint8)fg_a;
            draw_move_pad_icon(ren, icon_id, fr, ic);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        } else {
            fp_drag_flash_zone = FPZ_NONE;
        }
    }

    SDL_RenderSetClipRect(ren, NULL);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawRect(ren, &vp);
}

/* =========================================================================
 * マップ画像 (PNG) エクスポート機能 (外部ライブラリ不要・非圧縮DEFLATE)
 * ========================================================================= */
static uint32_t png_crc32_update(uint32_t crc, const uint8_t *buf, size_t len) {
    uint32_t c = crc ^ 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        c ^= buf[i];
        for (int k = 0; k < 8; k++) {
            c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
        }
    }
    return c ^ 0xFFFFFFFFu;
}

static void png_write_be32(FILE *fp, uint32_t v) {
    uint8_t b[4] = {
        (uint8_t)((v >> 24) & 0xFF),
        (uint8_t)((v >> 16) & 0xFF),
        (uint8_t)((v >> 8) & 0xFF),
        (uint8_t)(v & 0xFF)
    };
    fwrite(b, 1, 4, fp);
}

static void png_write_chunk(FILE *fp, const char type[4], const uint8_t *data, uint32_t len) {
    png_write_be32(fp, len);
    fwrite(type, 1, 4, fp);
    if (len > 0 && data) fwrite(data, 1, len, fp);
    uint32_t crc = png_crc32_update(0, (const uint8_t *)type, 4);
    if (len > 0 && data) crc = png_crc32_update(crc, data, len);
    png_write_be32(fp, crc);
}

static bool write_rgba_png(const char *path, const uint8_t *pixels, int w, int h, int pitch) {
    if (!path || !pixels || w <= 0 || h <= 0) return false;
    size_t row_raw = 1 + (size_t)w * 4;
    if (row_raw > 65535) return false;

    size_t idat_len = 2 + (size_t)h * (5 + row_raw) + 4;
    uint8_t *idat = (uint8_t *)malloc(idat_len);
    if (!idat) return false;

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        free(idat);
        return false;
    }

    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    fwrite(sig, 1, 8, fp);

    uint8_t ihdr[13] = {
        (uint8_t)((w >> 24) & 0xFF), (uint8_t)((w >> 16) & 0xFF),
        (uint8_t)((w >> 8) & 0xFF),  (uint8_t)(w & 0xFF),
        (uint8_t)((h >> 24) & 0xFF), (uint8_t)((h >> 16) & 0xFF),
        (uint8_t)((h >> 8) & 0xFF),  (uint8_t)(h & 0xFF),
        8, 6, 0, 0, 0
    };
    png_write_chunk(fp, "IHDR", ihdr, 13);

    size_t pos = 0;
    idat[pos++] = 0x78;
    idat[pos++] = 0x01;
    uint32_t s1 = 1, s2 = 0;

    for (int y = 0; y < h; y++) {
        uint16_t blen = (uint16_t)row_raw;
        uint16_t bnlen = (uint16_t)(~blen);
        idat[pos++] = (y == h - 1) ? 0x01 : 0x00;
        idat[pos++] = (uint8_t)(blen & 0xFF);
        idat[pos++] = (uint8_t)((blen >> 8) & 0xFF);
        idat[pos++] = (uint8_t)(bnlen & 0xFF);
        idat[pos++] = (uint8_t)((bnlen >> 8) & 0xFF);

        idat[pos++] = 0x00; /* PNG filter: None */
        s2 += s1;
        if (s2 >= 65521) s2 -= 65521;

        const uint8_t *src_row = pixels + (size_t)y * (size_t)pitch;
        int row_bytes = w * 4;
        for (int i = 0; i < row_bytes; i++) {
            uint8_t bv = src_row[i];
            idat[pos++] = bv;
            s1 += bv;
            if (s1 >= 65521) s1 -= 65521;
            s2 += s1;
            if (s2 >= 65521) s2 -= 65521;
        }
    }

    uint32_t adler = (s2 << 16) | s1;
    idat[pos++] = (uint8_t)((adler >> 24) & 0xFF);
    idat[pos++] = (uint8_t)((adler >> 16) & 0xFF);
    idat[pos++] = (uint8_t)((adler >> 8) & 0xFF);
    idat[pos++] = (uint8_t)(adler & 0xFF);

    png_write_chunk(fp, "IDAT", idat, (uint32_t)pos);
    png_write_chunk(fp, "IEND", NULL, 0);

    free(idat);
    fclose(fp);
    return true;
}

static void export_floor_png(void) {
    const ThemePalette *th = cur_theme();
    int sz = map.size;
    int f = map.cur_floor;
    int cell_px = 36;
    int pad = 16;
    int lbl_off = 24;
    int hdr_h = 34;
    int grid_px = sz * cell_px;
    int img_w = pad + lbl_off + grid_px + pad;
    int img_h = pad + hdr_h + grid_px + lbl_off + pad;
    int ox = pad + lbl_off;
    int oy = pad + hdr_h;

    Uint32 fmt =
#if SDL_BYTEORDER == SDL_BIG_ENDIAN
        SDL_PIXELFORMAT_RGBA8888;
#else
        SDL_PIXELFORMAT_ABGR8888;
#endif
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormat(0, img_w, img_h, 32, fmt);
    if (!surf) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "PNG出力失敗: メモリ不足" : "PNG export failed: OOM");
        return;
    }
    SDL_Renderer *sren = SDL_CreateSoftwareRenderer(surf);
    if (!sren) {
        SDL_FreeSurface(surf);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "PNG出力失敗: レンダラ生成エラー" : "PNG export failed");
        return;
    }

    SDL_SetRenderDrawColor(sren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderClear(sren);

    TTF_Font *f_hdr = get_shrunk_font_cached(18);
    TTF_Font *f_ax  = get_shrunk_font_cached(13);
    if (!f_hdr) f_hdr = font_md;
    if (!f_ax)  f_ax  = font_sm;

    char title[256];
    snprintf(title, sizeof(title), "%s  -  B%dF (%dx%d)", map.dungeon_name, f + 1, sz, sz);
    draw_text(sren, f_hdr, title, ox, pad + 4, th->accent_yellow);

    char num[16];
    for (int i = 0; i < sz; i++) {
        snprintf(num, sizeof(num), "%02d", i);
        draw_text_centered(sren, f_ax, num, ox + i * cell_px, oy + grid_px + 2, cell_px, lbl_off, th->text_sub);
        draw_text_centered(sren, f_ax, num, ox - lbl_off - 2, oy + (sz - 1 - i) * cell_px, lbl_off, cell_px, th->text_sub);
    }

    for (int y = 0; y < sz; y++) {
        int py = oy + (sz - 1 - y) * cell_px;
        for (int x = 0; x < sz; x++) {
            int px = ox + x * cell_px;
            Cell *c = &map.grid[f][y][x];

            if (c->visited) {
                SDL_SetRenderDrawColor(sren, th->cell_visited.r, th->cell_visited.g, th->cell_visited.b, 255);
                SDL_Rect r = { px + 1, py + 1, cell_px - 2, cell_px - 2 };
                SDL_RenderFillRect(sren, &r);
            }

            SDL_SetRenderDrawColor(sren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_Rect box = { px, py, cell_px, cell_px };
            SDL_RenderDrawRect(sren, &box);

            if (c->memo[0] != '\0') {
                SDL_SetRenderDrawColor(sren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 255);
                SDL_Rect dot = { px + cell_px - 5, py + 3, 3, 3 };
                SDL_RenderFillRect(sren, &dot);
            }

            if (c->tile > TILE_NONE && c->tile < TILE_MAX) {
                draw_tile_sprite_direct(sren, px, py, cell_px, c->tile);
            }

            draw_wall_segment(sren, px, py, px + cell_px, py, c->n, true, cell_px);
            draw_wall_segment(sren, px, py + cell_px, px + cell_px, py + cell_px, c->s, true, cell_px);
            draw_wall_segment(sren, px, py, px, py + cell_px, c->w, false, cell_px);
            draw_wall_segment(sren, px + cell_px, py, px + cell_px, py + cell_px, c->e, false, cell_px);
        }
    }

    SDL_RenderPresent(sren);
    SDL_DestroyRenderer(sren);

    char disp[128];
    extract_display_name(current_file, disp, sizeof(disp));
    char png_name[160];
    snprintf(png_name, sizeof(png_name), "%s_B%dF.png", disp, f + 1);

#ifdef __EMSCRIPTEN__
    const char *tmp_png = "/kgm_export.png";
    bool ok = write_rgba_png(tmp_png, (const uint8_t *)surf->pixels, surf->w, surf->h, surf->pitch);
    SDL_FreeSurface(surf);
    if (ok) {
        web_trigger_binary_export(tmp_png, png_name, "image/png");
        remove(tmp_png);
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "PNG出力完了: %s" : "Exported PNG: %s", png_name);
    } else {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "PNG出力失敗: %s" : "PNG export failed: %s", png_name);
    }
#else
    char sdir[512];
    get_save_dir(sdir, sizeof(sdir));
    char out_path[700];
    if (strcmp(sdir, ".") == 0) {
        snprintf(out_path, sizeof(out_path), "%s", png_name);
    } else {
#ifdef _WIN32
        snprintf(out_path, sizeof(out_path), "%s\\%s", sdir, png_name);
#else
        snprintf(out_path, sizeof(out_path), "%s/%s", sdir, png_name);
#endif
    }
    bool ok = write_rgba_png(out_path, (const uint8_t *)surf->pixels, surf->w, surf->h, surf->pitch);
    SDL_FreeSurface(surf);
    if (ok) {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "PNG出力完了: %s" : "Exported PNG: %s", png_name);
    } else {
        snprintf(status_msg, sizeof(status_msg),
                 ui_lang == LANG_JA ? "PNG出力失敗: %s" : "PNG export failed: %s", png_name);
    }
#endif
}

/* 画面内クリック可能UIボタン / リスト行のヒットテスト管理 */
#define MAX_UI_BTNS 64
enum {
    UIBTN_NONE = 0,
    UIBTN_MODAL_YES,
    UIBTN_MODAL_NO,
    UIBTN_MOUSE_HELP_CLOSE,
    UIBTN_HDR_MINUS,
    UIBTN_HDR_PLUS,
    UIBTN_HDR_RESET,
    UIBTN_HDR_DONE,
    UIBTN_CLIP_SEL_CONFIRM,
    UIBTN_CLIP_SEL_RESET,
    UIBTN_CLIP_CANCEL,
    UIBTN_CLIP_ROT_CCW,
    UIBTN_CLIP_ROT_CW,
    UIBTN_CLIP_PASTE_EXEC,
    UIBTN_TP_FLOOR_UP,
    UIBTN_TP_FLOOR_DN,
    UIBTN_TP_CONFIRM,
    UIBTN_TP_CANCEL,
    UIBTN_WARP_CANCEL,
    UIBTN_RESET_ITEM,
    UIBTN_SIZE_ITEM,
    UIBTN_SIZE_CANCEL,
    UIBTN_DMENU_ITEM,
    UIBTN_DMENU_BACK,
    UIBTN_DMENU_EXEC_DST,
    UIBTN_LOAD_ITEM,
    UIBTN_LOAD_OPEN,
    UIBTN_LOAD_RENAME,
    UIBTN_LOAD_DELETE,
    UIBTN_LOAD_IME,
    UIBTN_LOAD_CANCEL,
    UIBTN_TEXT_OK,
    UIBTN_TEXT_CANCEL
};

typedef struct {
    SDL_Rect rect;
    int action;
    int arg;
} UiBtn;

static UiBtn ui_btns[MAX_UI_BTNS];
static int ui_btn_count = 0;

static bool clip_select_waiting_first = false;
static bool clip_dragging = false;
static Uint32 last_load_click_tick = 0;
static int last_load_click_idx = -1;

static void ui_btns_clear(void) {
    ui_btn_count = 0;
}

static void ui_btn_add(SDL_Rect r, int action, int arg) {
    if (ui_btn_count < MAX_UI_BTNS) {
        ui_btns[ui_btn_count].rect = r;
        ui_btns[ui_btn_count].action = action;
        ui_btns[ui_btn_count].arg = arg;
        ui_btn_count++;
    }
}

static void draw_ui_button(SDL_Renderer *ren, SDL_Rect r, const char *label,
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
enum {
    OMENU_UNDO = 0,
    OMENU_REDO,
    OMENU_FLOOR_PAL,
    OMENU_WALL_PAL,
    OMENU_MOVE_PAD,
    OMENU_VIEW,
    OMENU_FLOOR,
    OMENU_EDIT,
    OMENU_FILE,
    OMENU_MOUSE_HELP,
    OMENU_COUNT
};
static int other_menu_px = 0, other_menu_py = 0;
static int other_menu_hover = -1;
static int other_menu_sub_hover = -1;

static int get_other_sub_count(int main_idx) {
    switch (main_idx) {
        case OMENU_VIEW:    return 5;
        case OMENU_FLOOR: return 3;
        case OMENU_EDIT:  return 3;
        case OMENU_FILE:  return 8;
        default:          return 0;
    }
}

static const char **get_other_menu_labels(void) {
    static const char *labels_ja[OMENU_COUNT] = {
        "元に戻す",
        "やり直す",
        "床パレット",
        "壁パレット",
        "3D MOVE設定",
        "表示・視点",
        "階層・移動",
        "編集",
        "ファイル・データ",
        "マウス操作方法一覧"
    };
    static const char *labels_en[OMENU_COUNT] = {
        "Undo",
        "Redo",
        "Floor Palette",
        "Wall Palette",
        "3D Move Config",
        "View",
        "Floor & Move",
        "Edit",
        "File & Data",
        "Mouse Controls"
    };
    return (ui_lang == LANG_JA) ? labels_ja : labels_en;
}

static const char **get_other_submenu_labels(int main_idx) {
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

static SDL_Rect get_other_menu_rect(void) {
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

static SDL_Rect get_other_submenu_rect(int main_idx) {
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

static void open_other_menu(int px, int py) {
    other_menu_open = true;
    other_menu_px = px;
    other_menu_py = py;
    other_menu_hover = -1;
    other_menu_sub_hover = -1;
    needs_redraw = true;
}

static void close_other_menu(void) {
    if (other_menu_open) {
        other_menu_open = false;
        other_menu_hover = -1;
        other_menu_sub_hover = -1;
        needs_redraw = true;
    }
}

static void update_other_menu_hover(int mx, int my) {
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
static bool floor_palette_open = false;
static int floor_pal_x = 40, floor_pal_y = 60;
static int floor_pal_hover = -1;
static bool floor_pal_dragging = false;
static int floor_pal_drag_ox = 0, floor_pal_drag_oy = 0;

static bool wall_palette_open = false;
static int wall_pal_x = 300, wall_pal_y = 60;
static int wall_pal_hover = -1;
static bool wall_pal_dragging = false;
static int wall_pal_drag_ox = 0, wall_pal_drag_oy = 0;

typedef struct {
    int kind;
    uint8_t tile;
} FloorPalItem;

static const FloorPalItem FLOOR_PAL_ITEMS[] = {
    { FBRUSH_VISITED,       TILE_NONE },
    { FBRUSH_CLEAR,         TILE_NONE },
    { FBRUSH_CLEAR_ALL,     TILE_NONE },
    { FBRUSH_CLEAR_VISITED, TILE_NONE },
    { FBRUSH_TILE,          TILE_STAIR_UP },
    { FBRUSH_TILE,          TILE_STAIR_DN },
    { FBRUSH_TILE,          TILE_ELEVATOR },
    { FBRUSH_TILE,          TILE_WARP },
    { FBRUSH_TILE,          TILE_DARK },
    { FBRUSH_TILE,          TILE_ANTIMAGIC },
    { FBRUSH_TILE,          TILE_PIT },
    { FBRUSH_TILE,          TILE_CHUTE },
    { FBRUSH_TILE,          TILE_SPINNER },
    { FBRUSH_TILE,          TILE_SWITCH },
    { FBRUSH_TILE,          TILE_EVENT },
    { FBRUSH_TILE,          TILE_ENEMY },
    { FBRUSH_TILE,          TILE_MSG },
    { FBRUSH_TILE,          TILE_ROCK },
    { FBRUSH_TILE,          TILE_CONV_N },
    { FBRUSH_TILE,          TILE_CONV_E },
    { FBRUSH_TILE,          TILE_CONV_S },
    { FBRUSH_TILE,          TILE_CONV_W },
    { FBRUSH_MEMO,          TILE_NONE }
};
#define FLOOR_PAL_COUNT ((int)(sizeof(FLOOR_PAL_ITEMS) / sizeof(FLOOR_PAL_ITEMS[0])))

static const uint8_t WALL_PAL_ITEMS[] = {
    WALL_SOLID,
    WALL_DOOR,
    WALL_SECRET,
    WALL_LOCKED,
    WALL_GRATE,
    WALL_BARRED_POS,
    WALL_BARRED_NEG,
    WALL_ONEWAY_POS,
    WALL_ONEWAY_NEG
};
#define WALL_PAL_COUNT ((int)(sizeof(WALL_PAL_ITEMS) / sizeof(WALL_PAL_ITEMS[0])))

static void get_floor_pal_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close,
                               int *out_cell, int *out_cols, int *out_gx, int *out_gy) {
    int cols = 6;
    int cell = 36;
    int pad = 8;
    int title_h = 24;
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int rows = (FLOOR_PAL_COUNT + cols - 1) / cols;
    int w = pad * 2 + cols * cell;
    int h = title_h + pad + rows * cell + pad + info_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (floor_pal_x + w > ww - 4) floor_pal_x = ww - w - 4;
    if (floor_pal_y + h > wh - 4) floor_pal_y = wh - h - 4;
    if (floor_pal_x < 4) floor_pal_x = 4;
    if (floor_pal_y < 4) floor_pal_y = 4;
    if (out_box)   *out_box   = (SDL_Rect){ floor_pal_x, floor_pal_y, w, h };
    if (out_title) *out_title = (SDL_Rect){ floor_pal_x, floor_pal_y, w - title_h, title_h };
    if (out_close) *out_close = (SDL_Rect){ floor_pal_x + w - title_h, floor_pal_y, title_h, title_h };
    if (out_cell)  *out_cell  = cell;
    if (out_cols)  *out_cols  = cols;
    if (out_gx)    *out_gx    = floor_pal_x + pad;
    if (out_gy)    *out_gy    = floor_pal_y + title_h + pad;
}

static void get_wall_pal_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close,
                              int *out_cell, int *out_cols, int *out_gx, int *out_gy) {
    int cols = 5;
    int cell = 44;
    int pad = 8;
    int title_h = 24;
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int rows = (WALL_PAL_COUNT + cols - 1) / cols;
    int w = pad * 2 + cols * cell;
    int h = title_h + pad + rows * cell + pad + info_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (wall_pal_x + w > ww - 4) wall_pal_x = ww - w - 4;
    if (wall_pal_y + h > wh - 4) wall_pal_y = wh - h - 4;
    if (wall_pal_x < 4) wall_pal_x = 4;
    if (wall_pal_y < 4) wall_pal_y = 4;
    if (out_box)   *out_box   = (SDL_Rect){ wall_pal_x, wall_pal_y, w, h };
    if (out_title) *out_title = (SDL_Rect){ wall_pal_x, wall_pal_y, w - title_h, title_h };
    if (out_close) *out_close = (SDL_Rect){ wall_pal_x + w - title_h, wall_pal_y, title_h, title_h };
    if (out_cell)  *out_cell  = cell;
    if (out_cols)  *out_cols  = cols;
    if (out_gx)    *out_gx    = wall_pal_x + pad;
    if (out_gy)    *out_gy    = wall_pal_y + title_h + pad;
}

static bool point_in_rect(int px, int py, SDL_Rect r) {
    return (px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h);
}

static int hit_floor_palette_item(int mx, int my) {
    if (!floor_palette_open) return -1;
    int cell, cols, gx, gy;
    get_floor_pal_rect(NULL, NULL, NULL, &cell, &cols, &gx, &gy);
    int rx = mx - gx;
    int ry = my - gy;
    if (rx < 0 || ry < 0) return -1;
    int col = rx / cell;
    int row = ry / cell;
    if (col >= cols) return -1;
    int idx = row * cols + col;
    return (idx >= 0 && idx < FLOOR_PAL_COUNT) ? idx : -1;
}

static int hit_wall_palette_item(int mx, int my) {
    if (!wall_palette_open) return -1;
    int cell, cols, gx, gy;
    get_wall_pal_rect(NULL, NULL, NULL, &cell, &cols, &gx, &gy);
    int rx = mx - gx;
    int ry = my - gy;
    if (rx < 0 || ry < 0) return -1;
    int col = rx / cell;
    int row = ry / cell;
    if (col >= cols) return -1;
    int idx = row * cols + col;
    return (idx >= 0 && idx < WALL_PAL_COUNT) ? idx : -1;
}

static void draw_floor_palette(SDL_Renderer *ren) {
    if (!floor_palette_open) return;
    const ThemePalette *th = cur_theme();
    SDL_Rect box, title_r, close_r;
    int cell, cols, gx, gy;
    get_floor_pal_rect(&box, &title_r, &close_r, &cell, &cols, &gx, &gy);

    /* 背景・枠 */
    SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
    SDL_RenderFillRect(ren, &box);
    SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
    SDL_RenderDrawRect(ren, &box);

    /* タイトルバー & 閉じるボタン */
    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
    SDL_RenderFillRect(ren, &title_r);
    SDL_RenderFillRect(ren, &close_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, box.y + title_r.h, box.x + box.w, box.y + title_r.h);
    SDL_RenderDrawLine(ren, close_r.x, close_r.y, close_r.x, close_r.y + close_r.h);
    draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "床パレット" : "Floor Palette",
                       title_r.x, title_r.y, title_r.w, title_r.h, th->text_main);
    draw_text_centered(ren, font_sm, "×", close_r.x, close_r.y, close_r.w, close_r.h, th->accent_red);

    /* アイコン群 */
    for (int i = 0; i < FLOOR_PAL_COUNT; i++) {
        int col = i % cols;
        int row = i / cols;
        int ix = gx + col * cell;
        int iy = gy + row * cell;
        SDL_Rect ir = { ix + 1, iy + 1, cell - 2, cell - 2 };
        FloorPalItem it = FLOOR_PAL_ITEMS[i];
        bool is_sel = (it.kind == FBRUSH_VISITED)
            ? (floor_brush_kind == FBRUSH_VISITED || floor_brush_kind == FBRUSH_MOVE)
            : (floor_brush_kind == it.kind && (it.kind != FBRUSH_TILE || floor_brush_tile == it.tile));
        bool is_hov = (i == floor_pal_hover);

        SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
        SDL_RenderFillRect(ren, &ir);

        if (it.kind == FBRUSH_VISITED) {
            if (fp_autovisit || floor_brush_kind == FBRUSH_VISITED) {
                SDL_Rect vr = { ix + 5, iy + 5, cell - 10, cell - 10 };
                SDL_SetRenderDrawColor(ren, th->cell_visited.r, th->cell_visited.g, th->cell_visited.b, 255);
                SDL_RenderFillRect(ren, &vr);
            }
            SDL_SetRenderDrawColor(ren, th->accent_green.r, th->accent_green.g, th->accent_green.b, 255);
            draw_equilateral_triangle(ren, ix + cell / 2, iy + cell / 2, 'U', cell / 4);
        } else if (it.kind == FBRUSH_CLEAR || it.kind == FBRUSH_CLEAR_ALL || it.kind == FBRUSH_CLEAR_VISITED) {
            SDL_SetRenderDrawColor(ren, th->accent_red.r, th->accent_red.g, th->accent_red.b, 255);
            SDL_RenderDrawLine(ren, ix + 8, iy + 8, ix + cell - 9, iy + cell - 9);
            SDL_RenderDrawLine(ren, ix + cell - 9, iy + 8, ix + 8, iy + cell - 9);
            const char *tag = (it.kind == FBRUSH_CLEAR) ? "F" :
                              (it.kind == FBRUSH_CLEAR_ALL) ? "A" : "V";
            draw_text_centered(ren, font_xs, tag, ix, iy, cell, cell, th->accent_yellow);
        } else if (it.kind == FBRUSH_MEMO) {
            draw_text_centered(ren, font_sm, "M", ix, iy, cell, cell, th->accent_cyan);
        } else if (it.kind == FBRUSH_MOVE) {
            SDL_SetRenderDrawColor(ren, th->accent_green.r, th->accent_green.g, th->accent_green.b, 255);
            draw_equilateral_triangle(ren, ix + cell / 2, iy + cell / 2, 'U', cell / 4);
        } else if (it.kind == FBRUSH_TILE && it.tile != TILE_NONE) {
            draw_tile_sprite(ren, ix + 2, iy + 2, cell - 4, it.tile);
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
    }

    /* 下部ホバー説明バー */
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect info_r = { box.x + 2, box.y + box.h - info_h, box.w - 4, info_h - 2 };
    SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderFillRect(ren, &info_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, info_r.y, box.x + box.w, info_r.y);

    const char *lbl = NULL;
    if (floor_pal_hover >= 0 && floor_pal_hover < FLOOR_PAL_COUNT) {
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
}

static void draw_wall_palette(SDL_Renderer *ren) {
    if (!wall_palette_open) return;
    const ThemePalette *th = cur_theme();
    SDL_Rect box, title_r, close_r;
    int cell, cols, gx, gy;
    get_wall_pal_rect(&box, &title_r, &close_r, &cell, &cols, &gx, &gy);

    SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
    SDL_RenderFillRect(ren, &box);
    SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
    SDL_RenderDrawRect(ren, &box);

    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
    SDL_RenderFillRect(ren, &title_r);
    SDL_RenderFillRect(ren, &close_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, box.y + title_r.h, box.x + box.w, box.y + title_r.h);
    SDL_RenderDrawLine(ren, close_r.x, close_r.y, close_r.x, close_r.y + close_r.h);
    draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "壁パレット" : "Wall Palette",
                       title_r.x, title_r.y, title_r.w, title_r.h, th->text_main);
    draw_text_centered(ren, font_sm, "×", close_r.x, close_r.y, close_r.w, close_r.h, th->accent_red);

    for (int i = 0; i < WALL_PAL_COUNT; i++) {
        int col = i % cols;
        int row = i / cols;
        int ix = gx + col * cell;
        int iy = gy + row * cell;
        SDL_Rect ir = { ix + 1, iy + 1, cell - 2, cell - 2 };
        uint8_t wt = WALL_PAL_ITEMS[i];
        bool is_sel = (wall_brush_type == wt) || (wt == WALL_SOLID && wall_brush_type == WALL_NONE);
        bool is_hov = (i == wall_pal_hover);

        SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
        SDL_RenderFillRect(ren, &ir);

        /* 北向きに設置した壁を切り取ったイメージを描画 */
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
    }

    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect info_r = { box.x + 2, box.y + box.h - info_h, box.w - 4, info_h - 2 };
    SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderFillRect(ren, &info_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, info_r.y, box.x + box.w, info_r.y);

    const char *lbl = (wall_pal_hover >= 0 && wall_pal_hover < WALL_PAL_COUNT)
        ? get_wall_brush_label(WALL_PAL_ITEMS[wall_pal_hover])
        : get_wall_brush_label(wall_brush_type);
    draw_text_centered(ren, font_xs, lbl, info_r.x, info_r.y, info_r.w, info_r.h,
                       (wall_pal_hover >= 0) ? th->accent_yellow : th->text_sub);
}

/* =========================================================================
 * フローティング3D移動ウィンドウ（アイコンのみ・コンパクト）
 * ========================================================================= */

static bool move_pad_open = false;
static int move_pad_x = 560, move_pad_y = 60;
static int move_pad_hover = -1;
static bool move_pad_dragging = false;
static int move_pad_drag_ox = 0, move_pad_drag_oy = 0;

static void get_move_pad_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect out_btns[MPAD_COUNT]) {
    int btn = 44;
    int gap = 6;
    int pad = 8;
    int title_h = 22;
    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    int w = pad * 2 + btn * 3 + gap * 2;
    int h = title_h + pad * 2 + btn + info_h;
    int ww = DEFAULT_WIN_W, wh = DEFAULT_WIN_H;
    if (g_ren) SDL_GetRendererOutputSize(g_ren, &ww, &wh);
    if (move_pad_x + w > ww - 4) move_pad_x = ww - w - 4;
    if (move_pad_y + h > wh - 4) move_pad_y = wh - h - 4;
    if (move_pad_x < 4) move_pad_x = 4;
    if (move_pad_y < 4) move_pad_y = 4;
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

static int hit_move_pad_btn(int mx, int my) {
    if (!move_pad_open) return -1;
    SDL_Rect btns[MPAD_COUNT];
    get_move_pad_rect(NULL, NULL, NULL, btns);
    for (int i = 0; i < MPAD_COUNT; i++) {
        if (point_in_rect(mx, my, btns[i])) return i;
    }
    return -1;
}

static void toggle_autovisit_and_sync_brush(void) {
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

static void execute_move_pad_btn(int id) {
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
                        : (fp_down_mode == FP_DOWN_TURN_BACK) ? "↓動作: 振り返って後退"
                                                              : "↓動作: 後ろを向く（反転）")
                     : ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "Down mode: Step Back (keep dir)"
                        : (fp_down_mode == FP_DOWN_TURN_BACK) ? "Down mode: Turn & Back"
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

static void draw_move_pad_icon(SDL_Renderer *ren, int id, SDL_Rect r, SDL_Color col) {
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
        /* x: 向き維持後退 / 反転後退 / 反転のみ */
        if (fp_down_mode == FP_DOWN_STRAFE_BACK) {
            draw_move_pad_icon(ren, MPAD_STRAFE_B, r, col);
        } else if (fp_down_mode == FP_DOWN_TURN_BACK) {
            draw_move_pad_icon(ren, MPAD_BACK, r, col);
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

static void draw_move_pad(SDL_Renderer *ren) {
    if (!move_pad_open) return;
    const ThemePalette *th = cur_theme();
    SDL_Rect box, title_r, close_r, btns[MPAD_COUNT];
    get_move_pad_rect(&box, &title_r, &close_r, btns);

    SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
    SDL_RenderFillRect(ren, &box);
    SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
    SDL_RenderDrawRect(ren, &box);

    /* ドラッグ用タイトルバー & 閉じるボタン */
    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
    SDL_RenderFillRect(ren, &title_r);
    SDL_RenderFillRect(ren, &close_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, box.y + title_r.h, box.x + box.w, box.y + title_r.h);
    SDL_RenderDrawLine(ren, close_r.x, close_r.y, close_r.x, close_r.y + close_r.h);
    draw_text_centered(ren, font_xs, ui_lang == LANG_JA ? "3D MOVE設定" : "3D MOVE CFG",
                       title_r.x, title_r.y, title_r.w, title_r.h, th->text_main);
    draw_text_centered(ren, font_xs, "×", close_r.x, close_r.y, close_r.w, close_r.h, th->accent_red);

    for (int i = 0; i < MPAD_COUNT; i++) {
        SDL_Rect r = btns[i];
        bool is_hov = (i == move_pad_hover);
        bool is_on = (i == MPAD_NOCLIP && fp_noclip) ||
                     (i == MPAD_AUTOVISIT && fp_autovisit) ||
                     (i == MPAD_DOWN_MODE);
        SDL_Color down_c = (fp_down_mode == FP_DOWN_STRAFE_BACK) ? th->accent_cyan :
                           (fp_down_mode == FP_DOWN_TURN_BACK) ? th->accent_orange : th->accent_green;
        SDL_Color on_c = (i == MPAD_NOCLIP) ? th->accent_orange :
                         (i == MPAD_AUTOVISIT) ? th->accent_cyan : down_c;
        SDL_Color bg = (is_hov || is_on) ? th->list_sel_bg : th->bg;
        SDL_Color bd = is_hov ? th->accent_yellow : (is_on ? on_c : th->box_border);
        SDL_Color fg = is_hov ? th->accent_yellow : (is_on ? on_c : th->text_dim);
        SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
        SDL_RenderFillRect(ren, &r);
        SDL_SetRenderDrawColor(ren, bd.r, bd.g, bd.b, 255);
        SDL_RenderDrawRect(ren, &r);
        draw_move_pad_icon(ren, i, r, fg);
    }

    int info_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
    SDL_Rect info_r = { box.x + 2, box.y + box.h - info_h, box.w - 4, info_h - 2 };
    SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderFillRect(ren, &info_r);
    SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
    SDL_RenderDrawLine(ren, box.x, info_r.y, box.x + box.w, info_r.y);

    const char *lbl = (ui_lang == LANG_JA) ? "n / v / x 設定" : "n / v / x cfg";
    if (move_pad_hover == MPAD_NOCLIP) {
        lbl = ui_lang == LANG_JA ? (fp_noclip ? "n すり抜け:ON" : "n すり抜け:OFF")
                                 : (fp_noclip ? "n NoClip:ON" : "n NoClip:OFF");
    } else if (move_pad_hover == MPAD_AUTOVISIT) {
        lbl = ui_lang == LANG_JA ? (fp_autovisit ? "v 自動踏破:ON" : "v 自動踏破:OFF")
                                 : (fp_autovisit ? "v AutoVisit:ON" : "v AutoVisit:OFF");
    } else if (move_pad_hover == MPAD_DOWN_MODE) {
        lbl = ui_lang == LANG_JA
            ? ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "x ↓:後退(維持)"
               : (fp_down_mode == FP_DOWN_TURN_BACK) ? "x ↓:反転後退"
                                                     : "x ↓:反転")
            : ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "x Dn:Back"
               : (fp_down_mode == FP_DOWN_TURN_BACK) ? "x Dn:Turn&Back"
                                                     : "x Dn:Turn180");
    }
    draw_text_centered(ren, font_xs, lbl, info_r.x, info_r.y, info_r.w, info_r.h,
                       (move_pad_hover >= 0) ? th->accent_yellow : th->text_sub);
}

void render(SDL_Renderer *ren) {
    const ThemePalette *th = cur_theme();
    int win_w = DEFAULT_WIN_W;
    int win_h = DEFAULT_WIN_H;
    SDL_GetRendererOutputSize(ren, &win_w, &win_h);
    bool portrait = (fullscreen_stage > 0) && (win_h > win_w);
    update_fonts_for_size(win_w, win_h, portrait);
    ui_btns_clear();

    SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
    SDL_RenderClear(ren);

    int sz = map.size;
    int f = map.cur_floor;
    Cell *cur_c = &map.grid[f][map.cy][map.cx];

    int lbl_off = (loaded_font_base > 0) ? (portrait ? loaded_font_base + 3 : loaded_font_base) : 14;
    int cell_px, grid_px, ox, oy;

    if (portrait) {
        int left_pad = lbl_off + 8;
        int right_pad = 8;
        int top_margin = 8;
        int max_grid_w = win_w - (left_pad + right_pad);
        int max_grid_h = (win_h * 58) / 100 - (top_margin + lbl_off + 6);
        int avail_px = (max_grid_h < max_grid_w) ? max_grid_h : max_grid_w;
        cell_px = avail_px / sz;
        if (cell_px < 12) cell_px = 12;
        grid_px = cell_px * sz;
        ox = left_pad + (max_grid_w - grid_px) / 2;
        oy = top_margin;
    } else {
        int margin_left = lbl_off + 8;
        int margin_top = 4;
        int margin_bottom = lbl_off + 12;
        int max_grid_h = win_h - margin_top - margin_bottom;
        int max_grid_w = (win_w * 61) / 100 - margin_left;
        int avail_px = (max_grid_h < max_grid_w) ? max_grid_h : max_grid_w;
        cell_px = avail_px / sz;
        if (cell_px < 14) cell_px = 14;
        grid_px = cell_px * sz;
        ox = margin_left;
        oy = margin_top + (max_grid_h - grid_px) / 2;
    }
    last_grid_ox = ox;
    last_grid_oy = oy;
    last_grid_cell_px = cell_px;
    last_fp_visible = false;

    /* 外周座標目盛り (下X・左Yのみ) */
    char num[16];
    TTF_Font *ax_font = (cell_px >= loaded_font_base + 4 && font_sm) ? font_sm : font_xs;
    SDL_Color axis_hi = (clip_mode == CLIP_SELECT)
        ? (clip_is_cut ? th->accent_orange : th->accent_cyan)
        : ((clip_mode == CLIP_PASTE)
            ? (clip_is_cut ? th->accent_orange : th->accent_yellow)
            : (warp_select_mode
                ? th->accent_yellow
                : (tp_mode ? (cur_c->visited ? th->accent_cyan : th->accent_red) : th->accent_green)));
    for (int i = 0; i < sz; i++) {
        snprintf(num, sizeof(num), "%02d", i);
        int tx = ox + i * cell_px;
        draw_text_centered(ren, ax_font, num, tx, oy + grid_px + 2, cell_px, lbl_off,
                           (i == map.cx) ? axis_hi : th->text_dim);

        int ty = oy + (sz - 1 - i) * cell_px;
        draw_text_centered(ren, ax_font, num, ox - lbl_off - 4, ty, lbl_off, cell_px,
                           (i == map.cy) ? axis_hi : th->text_dim);
    }

    /* グリッド描画 */
    for (int y = 0; y < sz; y++) {
        int py = oy + (sz - 1 - y) * cell_px;
        for (int x = 0; x < sz; x++) {
            int px = ox + x * cell_px;
            Cell *c = &map.grid[f][y][x];

            if (c->visited) {
                SDL_SetRenderDrawColor(ren, th->cell_visited.r, th->cell_visited.g, th->cell_visited.b, 255);
                SDL_Rect r = {px + 1, py + 1, cell_px - 2, cell_px - 2};
                SDL_RenderFillRect(ren, &r);
            }

            SDL_SetRenderDrawColor(ren, th->grid_line.r, th->grid_line.g, th->grid_line.b, 255);
            SDL_Rect box = {px, py, cell_px, cell_px};
            SDL_RenderDrawRect(ren, &box);

            if (c->memo[0] != '\0') {
                SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 255);
                SDL_Rect dot = {px + cell_px - 5, py + 3, 3, 3};
                SDL_RenderFillRect(ren, &dot);
            }

            if (c->tile > TILE_NONE && c->tile < TILE_MAX) {
                draw_tile_sprite(ren, px, py, cell_px, c->tile);
            }

            draw_wall_segment(ren, px, py, px + cell_px, py, c->n, true, cell_px);
            draw_wall_segment(ren, px, py + cell_px, px + cell_px, py + cell_px, c->s, true, cell_px);
            draw_wall_segment(ren, px, py, px, py + cell_px, c->w, false, cell_px);
            draw_wall_segment(ren, px + cell_px, py, px + cell_px, py + cell_px, c->e, false, cell_px);
        }
    }

/* 俯瞰・主観の両モード共通: ワープ先セルの強調表示と90度屈曲の半透明青矢印 */
    if (!tp_mode) {
        if (warp_select_mode) {
            draw_warp_link_2d(ren, ox, oy, cell_px, warp_orig_x, warp_orig_y, map.cx, map.cy);
        } else if (has_valid_warp_dest(f, map.cx, map.cy)) {
            const WarpDest *wd = &map.warps[f][map.cy][map.cx];
            draw_warp_link_2d(ren, ox, oy, cell_px, map.cx, map.cy, wd->dest_x, wd->dest_y);
        }
    }
	
    /* ワープ先選択中の起点マーカー描画 */
    if (warp_select_mode) {
        int op_x = ox + warp_orig_x * cell_px;
        int op_y = oy + (sz - 1 - warp_orig_y) * cell_px;
        int pad = cell_px / 5;
        if (pad < 3) pad = 3;
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawLine(ren, op_x + pad, op_y + pad, op_x + cell_px - pad, op_y + cell_px - pad);
        SDL_RenderDrawLine(ren, op_x + cell_px - pad, op_y + pad, op_x + pad, op_y + cell_px - pad);
        SDL_Rect orig_r = {op_x + 2, op_y + 2, cell_px - 4, cell_px - 4};
        SDL_RenderDrawRect(ren, &orig_r);
    }

    /* テレポート計測中の起点マーカー描画 (同一階層の場合) */
    if (tp_mode && f == tp_orig_f) {
        int op_x = ox + tp_orig_x * cell_px;
        int op_y = oy + (sz - 1 - tp_orig_y) * cell_px;
        int pad = cell_px / 5;
        if (pad < 3) pad = 3;
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawLine(ren, op_x + pad, op_y + pad, op_x + cell_px - pad, op_y + cell_px - pad);
        SDL_RenderDrawLine(ren, op_x + cell_px - pad, op_y + pad, op_x + pad, op_y + cell_px - pad);
        SDL_Rect orig_r = {op_x + 2, op_y + 2, cell_px - 4, cell_px - 4};
        SDL_RenderDrawRect(ren, &orig_r);
    }

    /* 矩形選択・貼り付けプレビュー描画 */
    if (clip_mode == CLIP_SELECT && !clip_select_waiting_first) {
        int x0 = (clip_x1 < map.cx) ? clip_x1 : map.cx;
        int x1 = (clip_x1 > map.cx) ? clip_x1 : map.cx;
        int y0 = (clip_y1 < map.cy) ? clip_y1 : map.cy;
        int y1 = (clip_y1 > map.cy) ? clip_y1 : map.cy;
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_Color sc = clip_is_cut ? th->accent_orange : th->accent_cyan;
        SDL_SetRenderDrawColor(ren, sc.r, sc.g, sc.b, 55);
        for (int yy = y0; yy <= y1; yy++) {
            for (int xx = x0; xx <= x1; xx++) {
                SDL_Rect sr = {ox + xx * cell_px + 1, oy + (sz - 1 - yy) * cell_px + 1, cell_px - 2, cell_px - 2};
                SDL_RenderFillRect(ren, &sr);
            }
        }
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        int rx = ox + x0 * cell_px;
        int ry = oy + (sz - 1 - y1) * cell_px;
        int rw_px = (x1 - x0 + 1) * cell_px;
        int rh_px = (y1 - y0 + 1) * cell_px;
        SDL_SetRenderDrawColor(ren, sc.r, sc.g, sc.b, 255);
        SDL_Rect br1 = {rx + 1, ry + 1, rw_px - 2, rh_px - 2};
        SDL_Rect br2 = {rx + 2, ry + 2, rw_px - 4, rh_px - 4};
        SDL_RenderDrawRect(ren, &br1);
        SDL_RenderDrawRect(ren, &br2);
    } else if (clip_mode == CLIP_PASTE) {
        int rw = 0, rh = 0;
        get_clip_rotated_dims(&rw, &rh);
        SDL_Color pc = clip_is_cut ? th->accent_orange : th->accent_yellow;
        for (int rdy = 0; rdy < rh; rdy++) {
            for (int rdx = 0; rdx < rw; rdx++) {
                int tx = wrap_coord(map.cx + rdx, sz);
                int ty = wrap_coord(map.cy + rdy, sz);
                int tpx = ox + tx * cell_px;
                int tpy = oy + (sz - 1 - ty) * cell_px;
                Cell rc;
                WarpDest rwd;
                get_clip_rotated_cell(rdx, rdy, &rc, &rwd);

                /* 貼り付け予定部分と重なる既存マップ側を暗転 */
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 150);
                SDL_Rect dim_r = {tpx, tpy, cell_px, cell_px};
                SDL_RenderFillRect(ren, &dim_r);

                if (rc.visited) {
                    SDL_SetRenderDrawColor(ren, th->cell_visited.r, th->cell_visited.g, th->cell_visited.b, 165);
                } else {
                    SDL_SetRenderDrawColor(ren, pc.r, pc.g, pc.b, 92);
                }
                SDL_Rect fill_r = {tpx + 1, tpy + 1, cell_px - 2, cell_px - 2};
                SDL_RenderFillRect(ren, &fill_r);
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

                if (rc.tile != TILE_NONE && rc.tile < TILE_MAX) {
                    draw_tile_sprite(ren, tpx, tpy, cell_px, rc.tile);
                }
                draw_wall_segment(ren, tpx, tpy, tpx + cell_px, tpy, rc.n, true, cell_px);
                draw_wall_segment(ren, tpx, tpy + cell_px, tpx + cell_px, tpy + cell_px, rc.s, true, cell_px);
                draw_wall_segment(ren, tpx, tpy, tpx, tpy + cell_px, rc.w, false, cell_px);
                draw_wall_segment(ren, tpx + cell_px, tpy, tpx + cell_px, tpy + cell_px, rc.e, false, cell_px);

                SDL_SetRenderDrawColor(ren, pc.r, pc.g, pc.b, 220);
                SDL_Rect outline_r = {tpx + 1, tpy + 1, cell_px - 2, cell_px - 2};
                SDL_RenderDrawRect(ren, &outline_r);
            }
        }
    }

    /* マウスホバーハイライト (床 / 壁) */
    if (hover_kind != HOVER_NONE && input_mode == INPUT_NONE &&
        !other_menu_open && !mouse_help_open &&
        clip_mode == CLIP_NONE && !tp_mode && !warp_select_mode &&
#ifdef __EMSCRIPTEN__
        !header_adjust_mode &&
#endif
        hover_x >= 0 && hover_x < sz && hover_y >= 0 && hover_y < sz) {
        int hpx = ox + hover_x * cell_px;
        int hpy = oy + (sz - 1 - hover_y) * cell_px;
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        if (hover_kind == HOVER_CELL) {
            if (!floor_menu_open && !wall_menu_open) {
                if (floor_brush_kind == FBRUSH_TILE && floor_brush_tile > TILE_NONE && floor_brush_tile < TILE_MAX) {
                    draw_tile_sprite_alpha(ren, hpx, hpy, cell_px, floor_brush_tile, 110);
                } else if (floor_brush_kind == FBRUSH_VISITED) {
                    SDL_SetRenderDrawColor(ren, th->cell_visited.r, th->cell_visited.g, th->cell_visited.b, 95);
                    SDL_Rect vfill = { hpx + 1, hpy + 1, cell_px - 2, cell_px - 2 };
                    SDL_RenderFillRect(ren, &vfill);
                } else if (floor_brush_kind == FBRUSH_CLEAR ||
                           floor_brush_kind == FBRUSH_CLEAR_ALL ||
                           floor_brush_kind == FBRUSH_CLEAR_VISITED) {
                    SDL_SetRenderDrawColor(ren, th->accent_red.r, th->accent_red.g, th->accent_red.b, 70);
                    SDL_Rect cfill = { hpx + 1, hpy + 1, cell_px - 2, cell_px - 2 };
                    SDL_RenderFillRect(ren, &cfill);
                }
            }
            SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 40);
            SDL_Rect fill_r = { hpx + 1, hpy + 1, cell_px - 2, cell_px - 2 };
            SDL_RenderFillRect(ren, &fill_r);
            SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 200);
            SDL_Rect rim_r = { hpx + 1, hpy + 1, cell_px - 2, cell_px - 2 };
            SDL_RenderDrawRect(ren, &rim_r);
        } else if (hover_kind == HOVER_WALL) {
            int thick = cell_px / 6;
            if (thick < 4) thick = 4;
            int half_t = thick / 2;
            SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 195);
            SDL_Rect wr = { 0, 0, 0, 0 };
            if (hover_dir == DIR_N)      wr = (SDL_Rect){ hpx, hpy - half_t, cell_px, thick };
            else if (hover_dir == DIR_S) wr = (SDL_Rect){ hpx, hpy + cell_px - half_t, cell_px, thick };
            else if (hover_dir == DIR_W) wr = (SDL_Rect){ hpx - half_t, hpy, thick, cell_px };
            else                         wr = (SDL_Rect){ hpx + cell_px - half_t, hpy, thick, cell_px };
            SDL_RenderFillRect(ren, &wr);
        }
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    }

    /* カーソル描画 */
    int cur_px = ox + map.cx * cell_px;
    int cur_py = oy + (sz - 1 - map.cy) * cell_px;
    if (warp_select_mode) {
        SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 255);
        SDL_Rect cur_r1 = {cur_px + 2, cur_py + 2, cell_px - 4, cell_px - 4};
        SDL_Rect cur_r2 = {cur_px + 3, cur_py + 3, cell_px - 6, cell_px - 6};
        SDL_RenderDrawRect(ren, &cur_r1);
        SDL_RenderDrawRect(ren, &cur_r2);
    } else if (tp_mode) {
        SDL_Color cc = cur_c->visited ? th->accent_cyan : th->accent_red;
        SDL_SetRenderDrawColor(ren, cc.r, cc.g, cc.b, 255);
        SDL_Rect cur_r1 = {cur_px + 2, cur_py + 2, cell_px - 4, cell_px - 4};
        SDL_Rect cur_r2 = {cur_px + 3, cur_py + 3, cell_px - 6, cell_px - 6};
        SDL_RenderDrawRect(ren, &cur_r1);
        SDL_RenderDrawRect(ren, &cur_r2);
    } else if (view_mode == MODE_OVERVIEW && fp_show_help) {
        SDL_Color cc = (pending_wall != PENDING_NONE) ? th->accent_orange : th->accent_green;
        SDL_SetRenderDrawColor(ren, cc.r, cc.g, cc.b, 255);
        SDL_Rect cur_r1 = {cur_px + 2, cur_py + 2, cell_px - 4, cell_px - 4};
        SDL_Rect cur_r2 = {cur_px + 3, cur_py + 3, cell_px - 6, cell_px - 6};
        SDL_RenderDrawRect(ren, &cur_r1);
        SDL_RenderDrawRect(ren, &cur_r2);
    } else if (view_mode == MODE_OVERVIEW && !fp_show_help) {
        SDL_Color cc = (pending_wall != PENDING_NONE) ? th->accent_orange : th->accent_green;
        SDL_SetRenderDrawColor(ren, cc.r, cc.g, cc.b, 255);
        SDL_Rect cur_r1 = {cur_px + 2, cur_py + 2, cell_px - 4, cell_px - 4};
        SDL_Rect cur_r2 = {cur_px + 3, cur_py + 3, cell_px - 6, cell_px - 6};
        SDL_RenderDrawRect(ren, &cur_r1);
        SDL_RenderDrawRect(ren, &cur_r2);

        int mcx = cur_px + cell_px / 2;
        int mcy = cur_py + cell_px / 2;
        int eq_r = cell_px / 4;
        if (eq_r < 3) eq_r = 3;
        char arrow_c = 'U';
        if (map.dir == DIR_E) arrow_c = 'R';
        else if (map.dir == DIR_S) arrow_c = 'D';
        else if (map.dir == DIR_W) arrow_c = 'L';
        draw_equilateral_triangle(ren, mcx, mcy, arrow_c, eq_r);
    } else {
        SDL_SetRenderDrawColor(ren, th->accent_orange.r, th->accent_orange.g, th->accent_orange.b, 255);
        SDL_Rect cur_r1 = {cur_px + 2, cur_py + 2, cell_px - 4, cell_px - 4};
        SDL_RenderDrawRect(ren, &cur_r1);

        int mcx = cur_px + cell_px / 2;
        int mcy = cur_py + cell_px / 2;
        int p_sz = cell_px / 3;
        if (p_sz < 4) p_sz = 4;
        char arrow_c = 'U';
        if (map.dir == DIR_E) arrow_c = 'R';
        else if (map.dir == DIR_S) arrow_c = 'D';
        else if (map.dir == DIR_W) arrow_c = 'L';
        SDL_SetRenderDrawColor(ren, th->accent_green.r, th->accent_green.g, th->accent_green.b, 255);
        draw_arrow_triangle(ren, mcx, mcy, arrow_c, p_sz);
    }

    /* 情報・操作パネル (横長:右側 / 縦長全画面:下部) */
    int sx, sy, panel_w;
    if (portrait) {
        sx = 14;
        sy = oy + grid_px + lbl_off + 10;
        panel_w = win_w - 28;
        if (panel_w < 200) panel_w = 200;
    } else {
        sx = ox + grid_px + 14;
        sy = oy;
        panel_w = win_w - sx - 16;
        if (panel_w < 180) panel_w = 180;
    }

    int line_sm = (loaded_font_base * 3) / 2;
    int line_md = (loaded_font_base * 2);
    char line[512];

    char disp_file[128];
    extract_display_name(current_file, disp_file, sizeof(disp_file));

    const char *dirty_mark = map_dirty ? "*" : "";
    const char *mode_tag =
#ifdef __EMSCRIPTEN__
        header_adjust_mode
            ? (ui_lang == LANG_JA ? "ヘッダー調整" : "HdrAdj")
            :
#endif
        ((clip_mode == CLIP_SELECT)
            ? (ui_lang == LANG_JA ? "範囲選択" : "Select")
            : ((clip_mode == CLIP_PASTE)
                ? (clip_is_cut ? (ui_lang == LANG_JA ? "移動貼付" : "CutPaste") : (ui_lang == LANG_JA ? "複製貼付" : "CopyPaste"))
                : (warp_select_mode
                    ? (ui_lang == LANG_JA ? "ワープ設定" : "WarpSet")
                    : (tp_mode
                        ? (ui_lang == LANG_JA ? "転送計測" : "TP-Calc")
                        : ((view_mode == MODE_FIRSTPERSON)
                            ? (ui_lang == LANG_JA ? "主観" : "1stP")
                            : (ui_lang == LANG_JA ? "俯瞰" : "Over"))))));

    if (!portrait) {
        snprintf(line, sizeof(line), "%s", map.dungeon_name);
        draw_text(ren, font_md, line, sx, sy, th->accent_yellow);
        sy += line_md - 2;

        if (dungeon_count > 1) {
            snprintf(line, sizeof(line), "%s (%s%s #%d/%d) [%s/%s/%s]",
                     APP_TITLE, disp_file, dirty_mark, active_dungeon_idx + 1, dungeon_count, mode_tag,
                     ui_lang == LANG_JA ? "JA" : "EN",
                     ui_lang == LANG_JA ? th->name_ja : th->name_en);
        } else {
            snprintf(line, sizeof(line), "%s (%s%s) [%s/%s/%s]",
                     APP_TITLE, disp_file, dirty_mark, mode_tag,
                     ui_lang == LANG_JA ? "JA" : "EN",
                     ui_lang == LANG_JA ? th->name_ja : th->name_en);
        }
        draw_text(ren, font_xs, line, sx, sy,
                  warp_select_mode ? th->accent_yellow
                                   : (tp_mode ? th->accent_cyan
                                              : th->accent_orange));
        sy += line_sm;
    }

    if (portrait) {
        SDL_Color pos_col = th->accent_green;
        if (clip_mode == CLIP_SELECT) {
            pos_col = clip_is_cut ? th->accent_orange : th->accent_cyan;
            int sw = ((clip_x1 > map.cx) ? (clip_x1 - map.cx) : (map.cx - clip_x1)) + 1;
            int sh = ((clip_y1 > map.cy) ? (clip_y1 - map.cy) : (map.cy - clip_y1)) + 1;
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "B%dF %s選択:(E%02d,N%02d)-(E%02d,N%02d) [%dx%d]",
                         f + 1, clip_is_cut ? "切取" : "複製", clip_x1, clip_y1, map.cx, map.cy, sw, sh);
            } else {
                snprintf(line, sizeof(line), "B%dF %sSel:(E%02d,N%02d)-(E%02d,N%02d) [%dx%d]",
                         f + 1, clip_is_cut ? "Cut" : "Copy", clip_x1, clip_y1, map.cx, map.cy, sw, sh);
            }
        } else if (clip_mode == CLIP_PASTE) {
            pos_col = clip_is_cut ? th->accent_orange : th->accent_yellow;
            int rw = 0, rh = 0;
            get_clip_rotated_dims(&rw, &rh);
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "B%dF 貼付先:(E%02d,N%02d) [%dx%d / %d度]",
                         f + 1, map.cx, map.cy, rw, rh, clip_rot * 90);
            } else {
                snprintf(line, sizeof(line), "B%dF Paste:(E%02d,N%02d) [%dx%d / %ddeg]",
                         f + 1, map.cx, map.cy, rw, rh, clip_rot * 90);
            }
        } else if (warp_select_mode) {
            pos_col = th->accent_yellow;
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "B%dF ワープ先:(E%02d,N%02d) [元:E%02d,N%02d]",
                         f + 1, map.cx, map.cy, warp_orig_x, warp_orig_y);
            } else {
                snprintf(line, sizeof(line), "B%dF WarpTo:(E%02d,N%02d) [From:E%02d,N%02d]",
                         f + 1, map.cx, map.cy, warp_orig_x, warp_orig_y);
            }
        } else if (tp_mode) {
            pos_col = cur_c->visited ? th->accent_cyan : th->accent_red;
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "B%dF 目的:(E%02d,N%02d) [起点:B%dF]",
                         f + 1, map.cx, map.cy, tp_orig_f + 1);
            } else {
                snprintf(line, sizeof(line), "B%dF Dest:(E%02d,N%02d) [Orig:B%dF]",
                         f + 1, map.cx, map.cy, tp_orig_f + 1);
            }
        } else if (view_mode == MODE_FIRSTPERSON) {
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "B%dF (%dx%d) 座標:(E%02d,N%02d) 向:%s",
                         f + 1, sz, sz, map.cx, map.cy, DIR_NAMES_JA[map.dir]);
            } else {
                snprintf(line, sizeof(line), "B%dF (%dx%d) Pos:(E%02d,N%02d) Dir:%c",
                         f + 1, sz, sz, map.cx, map.cy, DIR_CHARS[map.dir]);
            }
        } else {
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "B%dF (%dx%d) 座標:(E%02d,N%02d) [Tab:主観]",
                         f + 1, sz, sz, map.cx, map.cy);
            } else {
                snprintf(line, sizeof(line), "B%dF (%dx%d) Pos:(E%02d,N%02d) [Tab:1stP]",
                         f + 1, sz, sz, map.cx, map.cy);
            }
        }
        draw_text(ren, font_md, line, sx, sy, pos_col);
        sy += line_md;
    } else {
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "階層: B%dF   サイズ: %dx%d", f + 1, sz, sz);
        } else {
            snprintf(line, sizeof(line), "Floor: B%dF   Size: %dx%d", f + 1, sz, sz);
        }
        draw_text(ren, font_md, line, sx, sy, th->text_main); sy += line_md;

        if (clip_mode == CLIP_SELECT) {
            int sw = ((clip_x1 > map.cx) ? (clip_x1 - map.cx) : (map.cx - clip_x1)) + 1;
            int sh = ((clip_y1 > map.cy) ? (clip_y1 - map.cy) : (map.cy - clip_y1)) + 1;
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "%s選択: (E%02d,N%02d)-(E%02d,N%02d) [%dx%d]",
                         clip_is_cut ? "切取" : "複製", clip_x1, clip_y1, map.cx, map.cy, sw, sh);
            } else {
                snprintf(line, sizeof(line), "%sSel: (E%02d,N%02d)-(E%02d,N%02d) [%dx%d]",
                         clip_is_cut ? "Cut" : "Copy", clip_x1, clip_y1, map.cx, map.cy, sw, sh);
            }
            draw_text(ren, font_md, line, sx, sy, clip_is_cut ? th->accent_orange : th->accent_cyan);
        } else if (clip_mode == CLIP_PASTE) {
            int rw = 0, rh = 0;
            get_clip_rotated_dims(&rw, &rh);
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "貼付先: (E%02d, N%02d) [%dx%d / 回転:%d度]",
                         map.cx, map.cy, rw, rh, clip_rot * 90);
            } else {
                snprintf(line, sizeof(line), "Paste : (E%02d, N%02d) [%dx%d / Rot:%ddeg]",
                         map.cx, map.cy, rw, rh, clip_rot * 90);
            }
            draw_text(ren, font_md, line, sx, sy, clip_is_cut ? th->accent_orange : th->accent_yellow);
        } else if (warp_select_mode) {
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "ワープ先: (E%02d, N%02d) [元:E%02d,N%02d]",
                         map.cx, map.cy, warp_orig_x, warp_orig_y);
            } else {
                snprintf(line, sizeof(line), "WarpTo: (E%02d, N%02d) [From:E%02d,N%02d]",
                         map.cx, map.cy, warp_orig_x, warp_orig_y);
            }
            draw_text(ren, font_md, line, sx, sy, th->accent_yellow);
        } else if (tp_mode) {
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "目的: (E%02d, N%02d) [起点:B%dF]", map.cx, map.cy, tp_orig_f + 1);
            } else {
                snprintf(line, sizeof(line), "Dest: (E%02d, N%02d) [Orig:B%dF]", map.cx, map.cy, tp_orig_f + 1);
            }
            draw_text(ren, font_md, line, sx, sy, cur_c->visited ? th->accent_cyan : th->accent_red);
        } else if (view_mode == MODE_FIRSTPERSON || !fp_show_help) {
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "座標: (E%02d, N%02d) 向:%s",
                         map.cx, map.cy, DIR_NAMES_JA[map.dir]);
            } else {
                snprintf(line, sizeof(line), "Pos : (E%02d, N%02d) Dir:%c",
                         map.cx, map.cy, DIR_CHARS[map.dir]);
            }
            draw_text(ren, font_md, line, sx, sy, th->accent_green);
        } else {
            if (ui_lang == LANG_JA) {
                snprintf(line, sizeof(line), "座標: (E%02d, N%02d)", map.cx, map.cy);
            } else {
                snprintf(line, sizeof(line), "Pos : (E%02d, N%02d)", map.cx, map.cy);
            }
            draw_text(ren, font_md, line, sx, sy, th->accent_green);
        }
        sy += line_md;
    }

    if (!warp_select_mode && has_valid_warp_dest(f, map.cx, map.cy)) {
        const WarpDest *wd = &map.warps[f][map.cy][map.cx];
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "現在床: %s -> (E%02d, N%02d)%s",
                     TILE_NAMES_JA[cur_c->tile], wd->dest_x, wd->dest_y,
                     cur_c->visited ? " [踏破済]" : "");
        } else {
            snprintf(line, sizeof(line), "Cell  : %s -> (E%02d, N%02d)%s",
                     TILE_NAMES_EN[cur_c->tile], wd->dest_x, wd->dest_y,
                     cur_c->visited ? " [Visited]" : "");
        }
    } else {
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "現在床: %s%s",
                     TILE_NAMES_JA[cur_c->tile], cur_c->visited ? " [踏破済]" : "");
        } else {
            snprintf(line, sizeof(line), "Cell  : %s%s",
                     TILE_NAMES_EN[cur_c->tile], cur_c->visited ? " [Visited]" : "");
        }
    }
    draw_text(ren, font_sm, line, sx, sy, th->text_main); sy += line_sm;

    if (clip_mode == CLIP_SELECT) {
        const char *cs_hint = (ui_lang == LANG_JA)
            ? "★ 矢印キー: 選択範囲変更 / Enter: 決定 / Esc: 取消"
            : "* Arrows: Resize selection / Enter: Confirm / Esc: Cancel";
        draw_text(ren, font_sm, cs_hint, sx, sy, clip_is_cut ? th->accent_orange : th->accent_cyan);
    } else if (clip_mode == CLIP_PASTE) {
        const char *cp_hint = (ui_lang == LANG_JA)
            ? "★ 矢印: 位置 / l,r: 90度回転 / Enter: 貼付 / Esc: 取消"
            : "* Arrows: Move / l,r: Rotate 90 / Enter: Paste / Esc: Cancel";
        draw_text(ren, font_sm, cp_hint, sx, sy, clip_is_cut ? th->accent_orange : th->accent_yellow);
    } else if (warp_select_mode) {
        const char *ws_hint = (ui_lang == LANG_JA)
            ? "ワープ先選択: 矢印で移動 / Enter:確定 / Esc,w:取消 (階層ロック)"
            : "Warp Select: Arrows / Enter:OK / Esc,w:Cancel (Floor locked)";
        draw_text(ren, font_sm, ws_hint, sx, sy, th->accent_yellow);
    } else if (tp_mode) {
        const char *tp_hint = (ui_lang == LANG_JA)
            ? "計測中: 矢印 / PgUp,PgDn,< > で移動 (編集ロック中)"
            : "TP Mode: Arrows / PgUp,PgDn,< > to move (Edit locked)";
        draw_text(ren, font_sm, tp_hint, sx, sy, th->accent_cyan);
    } else if (pending_wall != PENDING_NONE) {
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "配置待機: %s -> 矢印キー", PENDING_NAMES_JA[pending_wall]);
        } else {
            snprintf(line, sizeof(line), "Pending: %s -> Arrow", PENDING_NAMES_EN[pending_wall]);
        }
        draw_text(ren, font_sm, line, sx, sy, th->accent_orange);
    }

    /* 入力・確認・メモ表示ボックス */
    int box_h = line_sm * 2 + 8;
    SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
    SDL_Rect memo_box = {sx, sy, panel_w, box_h};
    SDL_RenderFillRect(ren, &memo_box);

    SDL_Color border_col = th->box_border;
    if (input_mode == INPUT_CONFIRM_RESET || input_mode == INPUT_CONFIRM_RESET_CUR_MAP || input_mode == INPUT_CONFIRM_RESET_CUR_VISITED || input_mode == INPUT_CONFIRM_RESET_MAP || input_mode == INPUT_CONFIRM_RESET_VISITED || input_mode == INPUT_CONFIRM_DELETE_DUNGEON || input_mode == INPUT_CONFIRM_DELETE_FILE || input_mode == INPUT_CONFIRM_QUIT) {
        border_col = th->accent_red;
    } else if (input_mode == INPUT_CONFIRM_WARP || input_mode == INPUT_CONFIRM_TP || input_mode == INPUT_CONFIRM_LOCKED) {
        border_col = th->accent_cyan;
    } else if (input_mode != INPUT_NONE) {
        border_col = th->accent_green;
    } else if (clip_mode == CLIP_SELECT) {
        border_col = clip_is_cut ? th->accent_orange : th->accent_cyan;
    } else if (clip_mode == CLIP_PASTE) {
        border_col = clip_is_cut ? th->accent_orange : th->accent_yellow;
    } else if (warp_select_mode) {
        border_col = th->accent_yellow;
    } else if (tp_mode) {
        border_col = cur_c->visited ? th->accent_cyan : th->accent_red;
    }
    SDL_SetRenderDrawColor(ren, border_col.r, border_col.g, border_col.b, 255);
    SDL_RenderDrawRect(ren, &memo_box);

    if (input_mode == INPUT_CONFIRM_LOCKED) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "鍵がかかっています。進みますか？"
            : "This door is locked. Proceed?";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y / Enter] 進む   [n / Esc] キャンセル"
            : "[y / Enter] Go     [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_yellow);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_WARP) {
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "ワープ先 (E%02d, N%02d) に移動しますか？",
                     confirm_warp_x, confirm_warp_y);
        } else {
            snprintf(line, sizeof(line), "Warp to (E%02d, N%02d)?",
                     confirm_warp_x, confirm_warp_y);
        }
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y / Enter] 移動する   [n / Esc] キャンセル"
            : "[y / Enter] Warp       [n / Esc] Cancel";
        draw_text(ren, font_xs, line, sx + 6, sy + 4, th->accent_cyan);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_TP) {
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "転送先 (B%dF E%02d, N%02d) に移動しますか？",
                     map.cur_floor + 1, map.cx, map.cy);
        } else {
            snprintf(line, sizeof(line), "Move to target (B%dF E%02d, N%02d)?",
                     map.cur_floor + 1, map.cx, map.cy);
        }
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y / Enter] 移動する   [n / Esc] キャンセル"
            : "[y / Enter] Move       [n / Esc] Cancel";
        draw_text(ren, font_xs, line, sx + 6, sy + 4, th->accent_cyan);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_RESET_CUR_MAP) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "確認: 現在の階層のマップ情報を削除しますか？"
            : "Confirm: Clear current floor map?";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y] 削除する   [n / Esc] キャンセル"
            : "[y] Clear      [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_red);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_RESET_CUR_VISITED) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "確認: 現在の階層の踏破済み情報を削除しますか？"
            : "Confirm: Clear current floor visited?";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y] 削除する   [n / Esc] キャンセル"
            : "[y] Clear      [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_yellow);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_RESET_MAP) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "確認: マップを全消去しますか？"
            : "Confirm: Clear entire map?";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y] 消去する   [n / Esc] キャンセル"
            : "[y] Clear      [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_red);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_RESET_VISITED) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "確認: 全階層の踏破色を消去しますか？"
            : "Confirm: Clear all visited colors?";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y] 消去する   [n / Esc] キャンセル"
            : "[y] Clear      [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_yellow);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_RESET) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "初期化メニュー選択中:"
            : "Reset Menu:";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[↑/↓] 選択   [Enter] 決定   [Esc] 取消"
            : "[Up/Dn] Select   [Enter] OK   [Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_red);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_DELETE_DUNGEON) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "確認: このダンジョンを削除しますか？"
            : "Confirm: Delete this dungeon?";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y] 削除する   [n / Esc] キャンセル"
            : "[y] Delete     [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_red);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_DELETE_FILE) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "確認: このファイルを削除しますか？"
            : "Confirm: Delete this file?";
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y] 削除する   [n / Esc] キャンセル"
            : "[y] Delete     [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_red);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_CONFIRM_QUIT) {
        const char *prompt =
#ifdef __EMSCRIPTEN__
            map_dirty
                ? (ui_lang == LANG_JA ? "確認: 変更を保存して終了しますか？" : "Confirm: Save changes and quit?")
                : (ui_lang == LANG_JA ? "確認: アプリを終了しますか？" : "Confirm: Quit application?");
#else
            map_dirty
                ? (ui_lang == LANG_JA ? "確認: 未保存の変更があります。終了しますか？" : "Confirm: Unsaved changes! Quit?")
                : (ui_lang == LANG_JA ? "確認: アプリを終了しますか？" : "Confirm: Quit application?");
#endif
        const char *yn_hint = (ui_lang == LANG_JA)
            ? "[y] 終了する   [n / Esc] キャンセル"
            : "[y] Quit       [n / Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_red);
        draw_text(ren, font_sm, yn_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_SELECT_SIZE) {
        const char *prompt = (ui_lang == LANG_JA)
            ? "マップサイズ選択中:"
            : "Map Size Menu:";
        const char *sz_hint = (ui_lang == LANG_JA)
            ? "[↑/↓] 選択   [Enter] 決定   [Esc] 取消"
            : "[Up/Dn] Select   [Enter] OK   [Esc] Cancel";
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_cyan);
        draw_text(ren, font_sm, sz_hint, sx + 6, sy + line_sm, th->text_main);
    } else if (input_mode == INPUT_DUNGEON_MENU) {
        if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
            SDL_SetTextInputRect(&memo_box);
            const char *prompt = (ui_lang == LANG_JA)
                ? "対象ファイル名 (↑↓選択 / 新規名入力 / Enter:実行 / Esc:戻る):"
                : "Target .kgm (Up/Dn or type new / Enter:Run / Esc:Back):";
            draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_green);
            if (composition_buf[0] != '\0') {
                snprintf(line, sizeof(line), "%s[%s]_", input_buf, composition_buf);
            } else {
                snprintf(line, sizeof(line), "%s_", input_buf);
            }
            draw_text(ren, font_sm, line, sx + 6, sy + line_sm, th->text_main);
        } else {
            const char *prompt = (ui_lang == LANG_JA)
                ? "ダンジョン管理メニュー:"
                : "Dungeon Management:";
            const char *hint = (ui_lang == LANG_JA)
                ? "[↑/↓] 選択   [Enter] 決定   [Esc] 戻る/取消"
                : "[Up/Dn] Select   [Enter] OK   [Esc] Back/Cancel";
            draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_yellow);
            draw_text(ren, font_sm, hint, sx + 6, sy + line_sm, th->text_main);
        }
    } else if (input_mode != INPUT_NONE) {
        SDL_SetTextInputRect(&memo_box);
        const char *prompt = "";
        if (input_mode == INPUT_MEMO) {
            prompt = (ui_lang == LANG_JA) ? "メモ入力 (Enter:確定 / Esc:取消):" : "Memo (Enter:OK / Esc:Cancel):";
        } else if (input_mode == INPUT_DUNGEON_NAME) {
            prompt = (ui_lang == LANG_JA) ? "ダンジョン名入力 (Enter:確定 / Esc:取消):" : "Dungeon Name (Enter:OK / Esc:Cancel):";
        } else if (input_mode == INPUT_SAVE_AS) {
            prompt = (ui_lang == LANG_JA) ? "別名保存ファイル名 (Enter:保存 / Esc:取消):" : "Save As name (Enter:Save / Esc:Cancel):";
        } else if (input_mode == INPUT_LOAD_AS) {
#ifdef __EMSCRIPTEN__
            prompt = (ui_lang == LANG_JA)
                ? "読込 (↑↓選択/Enter読込/Del削除/F2改名/Tab:IME/Esc取消):"
                : "Load (Up/Dn / Ent / Del / F2:Ren / Tab:IME / Esc):";
#else
            prompt = (ui_lang == LANG_JA)
                ? "読込ファイル名 (↑↓選択/Enter読込/Del削除/F2改名/Esc取消):"
                : "Load file (Up/Dn / Enter / Del / F2:Rename / Esc):";
#endif
        } else if (input_mode == INPUT_RENAME_FILE) {
            prompt = (ui_lang == LANG_JA)
                ? "ファイル名変更 (Enter:確定 / Esc:戻る):"
                : "Rename file (Enter:OK / Esc:Back):";
        } else if (input_mode == INPUT_CHANGE_DIR) {
            prompt = (ui_lang == LANG_JA)
                ? "保存/読込フォルダ指定 (.で初期 / Enter:確定 / Esc:取消):"
                : "Data Folder (. for default / Enter:OK / Esc:Cancel):";
        }
        draw_text(ren, font_xs, prompt, sx + 6, sy + 4, th->accent_green);

        if (composition_buf[0] != '\0') {
            snprintf(line, sizeof(line), "%s[%s]_", input_buf, composition_buf);
        } else {
            snprintf(line, sizeof(line), "%s_", input_buf);
        }
        draw_text(ren, font_sm, line, sx + 6, sy + line_sm, th->text_main);
    } else {
        const char *memo_hdr = (tp_mode || warp_select_mode)
            ? (ui_lang == LANG_JA ? "選択先メモ:" : "Target Memo:")
            : (ui_lang == LANG_JA ? "メモ [Enterキーで編集]:" : "Memo [Enter to edit]:");
        draw_text(ren, font_xs, memo_hdr, sx + 6, sy + 4, th->text_sub);
        const char *empty_lbl = (ui_lang == LANG_JA) ? "(なし)" : "(none)";
        draw_text(ren, font_sm, cur_c->memo[0] ? cur_c->memo : empty_lbl, sx + 6, sy + line_sm,
                  cur_c->memo[0] ? th->accent_yellow : th->text_dim);
    }
    sy += box_h + line_sm / 2;

#ifndef __EMSCRIPTEN__
    if (input_mode == INPUT_MEMO || input_mode == INPUT_DUNGEON_NAME ||
        input_mode == INPUT_SAVE_AS || input_mode == INPUT_RENAME_FILE ||
        input_mode == INPUT_CHANGE_DIR) {
        int tbh = line_sm + 6;
        int tbw = (panel_w - 8) / 2;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, tbw, tbh },
                       ui_lang == LANG_JA ? "確定" : "OK",
                       th->list_sel_bg, th->accent_green, th->text_main,
                       UIBTN_TEXT_OK, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + tbw + 8, sy, tbw, tbh },
                       ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                       th->box_bg, th->box_border, th->text_sub,
                       UIBTN_TEXT_CANCEL, 0);
        sy += tbh + 6;
    }
#endif

    if (portrait) {
        draw_text(ren, font_sm, status_msg, sx, sy, th->accent_cyan);
        sy += line_sm + 4;
    }

    int bottom_reserved = portrait ? (line_md + line_sm + 10) : (line_sm + 12);
    int area_bottom = win_h - bottom_reserved;
    int area_h = area_bottom - sy;

    if (input_mode == INPUT_DUNGEON_MENU) {
        int item_count = 0;
        const char *items[MAX_FILE_LIST];
        char item_bufs[MAX_FILE_LIST][200];
        const char *hdr = "";

        if (dmenu_stage == DMENU_MAIN) {
            hdr = (ui_lang == LANG_JA)
                ? "[ダンジョン管理] (↑/↓:選択 / Enter:決定 / Esc:取消)"
                : "[Dungeon Menu] (Up/Down:Select / Enter:OK / Esc:Cancel)";
#ifdef __EMSCRIPTEN__
            const char *m_ja[5] = {
                "別のダンジョンに切り替え",
                "ダンジョン名変更",
                "新規ダンジョン追加 (最大20)",
                "ダンジョン削除",
                "ダンジョンの順番を入れ替える"
            };
            const char *m_en[5] = {
                "Switch Dungeon",
                "Rename Dungeon",
                "Add New Dungeon (Max 20)",
                "Delete Dungeon",
                "Reorder Dungeons"
            };
            item_count = 5;
            for (int i = 0; i < item_count; i++) items[i] = (ui_lang == LANG_JA) ? m_ja[i] : m_en[i];
#else
            const char *m_ja[7] = {
                "別のダンジョンに切り替え",
                "ダンジョン名変更",
                "新規ダンジョン追加 (最大20)",
                "ダンジョン削除",
                "ダンジョンの順番を入れ替える",
                "ダンジョンをコピー (別ファイルへ)",
                "ダンジョンを移動 (別ファイルへ)"
            };
            const char *m_en[7] = {
                "Switch Dungeon",
                "Rename Dungeon",
                "Add New Dungeon (Max 20)",
                "Delete Dungeon",
                "Reorder Dungeons",
                "Copy Dungeon to File",
                "Move Dungeon to File"
            };
            item_count = 7;
            for (int i = 0; i < item_count; i++) items[i] = (ui_lang == LANG_JA) ? m_ja[i] : m_en[i];
#endif
        } else if (dmenu_stage == DMENU_REORDER_SRC) {
            static char reorder_hdr_buf[128];
            if (ui_lang == LANG_JA) {
                snprintf(reorder_hdr_buf, sizeof(reorder_hdr_buf),
                         "[%d番目のダンジョンを選択 (%d/%d)] (Esc:1つ戻る)",
                         dmenu_reorder_step + 1, dmenu_reorder_step + 1, dungeon_count);
            } else {
                snprintf(reorder_hdr_buf, sizeof(reorder_hdr_buf),
                         "[Select Dungeon #%d (%d/%d)] (Esc:Back)",
                         dmenu_reorder_step + 1, dmenu_reorder_step + 1, dungeon_count);
            }
            hdr = reorder_hdr_buf;
            item_count = 0;
            for (int i = 0; i < dungeon_count; i++) {
                if (dmenu_reorder_used[i]) continue;
                bool is_cur = (i == active_dungeon_idx);
                snprintf(item_bufs[item_count], sizeof(item_bufs[item_count]), "元#%02d: %.127s (%dx%d)%s",
                         i + 1, dungeon_headers[i].name,
                         dungeon_headers[i].size, dungeon_headers[i].size,
                         is_cur ? (ui_lang == LANG_JA ? " [現在]" : " [Current]") : "");
                items[item_count] = item_bufs[item_count];
                item_count++;
            }
        } else if (dmenu_stage == DMENU_SWITCH || dmenu_stage == DMENU_DELETE ||
                   dmenu_stage == DMENU_COPY_SRC || dmenu_stage == DMENU_MOVE_SRC) {
            if (dmenu_stage == DMENU_SWITCH) {
                hdr = (ui_lang == LANG_JA) ? "[切替先のダンジョンを選択]" : "[Select Dungeon to Switch]";
            } else if (dmenu_stage == DMENU_DELETE) {
                hdr = (ui_lang == LANG_JA) ? "[削除するダンジョンを選択]" : "[Select Dungeon to Delete]";
            } else if (dmenu_stage == DMENU_COPY_SRC) {
                hdr = (ui_lang == LANG_JA) ? "[コピーするダンジョンを選択]" : "[Select Dungeon to Copy]";
            } else {
                hdr = (ui_lang == LANG_JA) ? "[移動するダンジョンを選択]" : "[Select Dungeon to Move]";
            }
            item_count = dungeon_count;
            for (int i = 0; i < dungeon_count; i++) {
                bool is_cur = (i == active_dungeon_idx);
                snprintf(item_bufs[i], sizeof(item_bufs[i]), "#%02d: %.127s (%dx%d)%s",
                         i + 1, dungeon_headers[i].name,
                         dungeon_headers[i].size, dungeon_headers[i].size,
                         is_cur ? (ui_lang == LANG_JA ? " [現在]" : " [Current]") : "");
                items[i] = item_bufs[i];
            }
        } else if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
            hdr = (dmenu_stage == DMENU_COPY_DST_FILE)
                ? (ui_lang == LANG_JA ? "[コピー先 .kgm ファイル選択/新規入力]" : "[Copy Target .kgm File]")
                : (ui_lang == LANG_JA ? "[移動先 .kgm ファイル選択/新規入力]" : "[Move Target .kgm File]");
            item_count = file_list_count;
            for (int i = 0; i < file_list_count; i++) {
                if (file_list[i].dungeon_name[0] != '\0') {
                    snprintf(item_bufs[i], sizeof(item_bufs[i]), "%.90s (%.90s)",
                             file_list[i].base_name, file_list[i].dungeon_name);
                } else {
                    snprintf(item_bufs[i], sizeof(item_bufs[i]), "%.180s", file_list[i].base_name);
                }
                items[i] = item_bufs[i];
            }
        }

        draw_text(ren, font_sm, hdr, sx, sy, th->accent_yellow);
        sy += line_sm + 4;

        int dm_btn_h = line_sm + 6;
        int dm_list_bottom = area_bottom - dm_btn_h - 6;
        if (item_count == 0) {
            draw_text(ren, font_sm,
                      ui_lang == LANG_JA ? "(既存ファイルなし: 上欄に新規ファイル名を入力して実行)"
                                         : "(No files: Type new filename above & run)",
                      sx + 4, sy, th->text_dim);
        } else {
            int max_rows = (dm_list_bottom - sy) / (line_sm + 2);
            if (max_rows < 1) max_rows = 1;
            int start_idx = 0;
            if (dmenu_sel >= max_rows) start_idx = dmenu_sel - max_rows + 1;

            for (int i = start_idx; i < item_count && (i - start_idx) < max_rows; i++) {
                bool is_sel = (i == dmenu_sel);
                SDL_Rect sel_r = { sx, sy - 1, panel_w, line_sm + 1 };
                if (is_sel) {
                    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                    SDL_RenderFillRect(ren, &sel_r);
                }
                ui_btn_add(sel_r, UIBTN_DMENU_ITEM, i);
                snprintf(line, sizeof(line), "%s %s", is_sel ? ">" : " ", items[i]);
                SDL_Color col = is_sel
                    ? ((dmenu_stage == DMENU_DELETE) ? th->accent_red : th->accent_yellow)
                    : th->text_main;
                draw_text(ren, font_sm, line, sx + 4, sy, col);
                sy += line_sm + 2;
            }
        }
        int dm_by = area_bottom - dm_btn_h;
        if (dm_by > sy + 2) dm_by = sy + 6;
        if (dmenu_stage == DMENU_COPY_DST_FILE || dmenu_stage == DMENU_MOVE_DST_FILE) {
            int bw = (panel_w - 8) / 2;
            draw_ui_button(ren, (SDL_Rect){ sx, dm_by, bw, dm_btn_h },
                           ui_lang == LANG_JA ? "実行" : "Run",
                           th->list_sel_bg, th->accent_green, th->text_main,
                           UIBTN_DMENU_EXEC_DST, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + bw + 8, dm_by, bw, dm_btn_h },
                           ui_lang == LANG_JA ? "戻る" : "Back",
                           th->box_bg, th->box_border, th->text_sub,
                           UIBTN_DMENU_BACK, 0);
        } else {
            const char *back_lbl = (dmenu_stage == DMENU_MAIN)
                ? (ui_lang == LANG_JA ? "閉じる" : "Close")
                : (ui_lang == LANG_JA ? "戻る" : "Back");
            draw_ui_button(ren, (SDL_Rect){ sx, dm_by, panel_w, dm_btn_h },
                           back_lbl, th->box_bg, th->box_border, th->text_sub,
                           UIBTN_DMENU_BACK, 0);
        }
    } else if (input_mode == INPUT_CONFIRM_RESET) {
        const char *hdr = (ui_lang == LANG_JA)
            ? "[初期化メニュー] (↑/↓:選択 / Enter:決定 / Esc:取消)"
            : "[Reset Options] (Up/Down:Select / Enter:OK / Esc:Cancel)";
        draw_text(ren, font_sm, hdr, sx, sy, th->accent_red);
        sy += line_sm + 4;

        const char *opts_ja[5] = {
            "現在の階層のマップ情報削除",
            "現在の階層の踏破済み情報削除",
            "全階層のマップ情報削除",
            "全階層の踏破済み情報削除",
            "キャンセル"
        };
        const char *opts_en[5] = {
            "Clear Current Floor Map",
            "Clear Current Floor Visited",
            "Clear All Floors Map",
            "Clear All Floors Visited",
            "Cancel"
        };
        const char **opts = (ui_lang == LANG_JA) ? opts_ja : opts_en;

        for (int i = 0; i < 5; i++) {
            bool is_sel = (i == reset_menu_sel);
            SDL_Rect sel_r = { sx, sy - 1, panel_w, line_sm + 2 };
            if (is_sel) {
                SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                SDL_RenderFillRect(ren, &sel_r);
            }
            ui_btn_add(sel_r, UIBTN_RESET_ITEM, i);
            snprintf(line, sizeof(line), "%s %s", is_sel ? ">" : " ", opts[i]);
            SDL_Color col = is_sel ? ((i == 0 || i == 2) ? th->accent_red : th->accent_yellow) : th->text_main;
            draw_text(ren, font_sm, line, sx + 4, sy, col);
            sy += line_sm + 4;
        }
    } else if (input_mode == INPUT_SELECT_SIZE) {
        const char *hdr = (ui_lang == LANG_JA)
            ? "[マップサイズ選択] (↑/↓:選択 / Enter:決定 / Esc:取消)"
            : "[Select Map Size] (Up/Down:Select / Enter:OK / Esc:Cancel)";
        draw_text(ren, font_sm, hdr, sx, sy, th->accent_cyan);
        sy += line_sm + 4;

        const int sizes[3] = { 16, 20, 24 };
        for (int i = 0; i < 3; i++) {
            bool is_sel = (i == size_menu_sel);
            bool is_cur = (sizes[i] == map.size);
            SDL_Rect sel_r = { sx, sy - 1, panel_w, line_sm + 2 };
            if (is_sel) {
                SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                SDL_RenderFillRect(ren, &sel_r);
            }
            ui_btn_add(sel_r, UIBTN_SIZE_ITEM, i);
            if (is_cur) {
                snprintf(line, sizeof(line), "%s %dx%d  %s",
                         is_sel ? ">" : " ", sizes[i], sizes[i],
                         ui_lang == LANG_JA ? "(現在)" : "(Current)");
            } else {
                snprintf(line, sizeof(line), "%s %dx%d",
                         is_sel ? ">" : " ", sizes[i], sizes[i]);
            }
            draw_text(ren, font_sm, line, sx + 4, sy, is_sel ? th->accent_yellow : th->text_main);
            sy += line_sm + 4;
        }
        sy += 4;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, panel_w, line_sm + 6 },
                       ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                       th->box_bg, th->box_border, th->text_sub,
                       UIBTN_SIZE_CANCEL, 0);
    } else if (input_mode == INPUT_LOAD_AS || input_mode == INPUT_RENAME_FILE || input_mode == INPUT_CONFIRM_DELETE_FILE) {
#ifdef __EMSCRIPTEN__
        snprintf(line, sizeof(line), "%s",
                 ui_lang == LANG_JA ? "[保存済み一覧] (Del:削除 / F2:名前変更 / Tab:IME入力)"
                                    : "[Saved Files] (Del:Delete / F2:Rename / Tab:IME)");
#else
        char cur_sdir[512];
        get_save_dir(cur_sdir, sizeof(cur_sdir));
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "[保存済み一覧] (Del:削除/F2:改名) %.420s", cur_sdir);
        } else {
            snprintf(line, sizeof(line), "[Saved Files] (Del/F2) %.420s", cur_sdir);
        }
#endif
        draw_text(ren, font_sm, line, sx, sy, th->accent_cyan);
        sy += line_sm + 2;

        int ld_btn_h = line_sm + 6;
        int ld_list_bottom = area_bottom - ld_btn_h - 6;
        if (file_list_count == 0) {
            draw_text(ren, font_sm,
                      ui_lang == LANG_JA ? "(保存済みファイルがありません)" : "(No saved files found)",
                      sx + 8, sy, th->text_dim);
            sy += line_sm + 4;
        } else {
            int max_rows = (ld_list_bottom - sy) / line_sm;
            if (max_rows < 1) max_rows = 1;
            int start_idx = 0;
            if (file_list_sel >= max_rows) {
                start_idx = file_list_sel - max_rows + 1;
            }
            for (int i = start_idx; i < file_list_count && (i - start_idx) < max_rows; i++) {
                bool is_sel = (i == file_list_sel);
                SDL_Rect sel_r = { sx, sy - 1, panel_w, line_sm };
                if (is_sel) {
                    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                    SDL_RenderFillRect(ren, &sel_r);
                }
                if (input_mode == INPUT_LOAD_AS) {
                    ui_btn_add(sel_r, UIBTN_LOAD_ITEM, i);
                }
                if (file_list[i].dungeon_name[0] != '\0') {
                    snprintf(line, sizeof(line), "%s %s  (%s)",
                             is_sel ? ">" : " ",
                             file_list[i].base_name,
                             file_list[i].dungeon_name);
                } else {
                    snprintf(line, sizeof(line), "%s %s",
                             is_sel ? ">" : " ",
                             file_list[i].base_name);
                }
                draw_text(ren, font_sm, line, sx + 4, sy, is_sel ? th->accent_yellow : th->text_main);
                sy += line_sm;
            }
        }
        if (input_mode == INPUT_LOAD_AS) {
            int ld_by = area_bottom - ld_btn_h;
            if (ld_by > sy + 4) ld_by = sy + 6;
            int gap = 4;
#ifdef __EMSCRIPTEN__
            int nbtns = 5;
            int bw = (panel_w - gap * (nbtns - 1)) / nbtns;
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 0, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "読込" : "Load",
                           th->list_sel_bg, th->accent_cyan, th->text_main, UIBTN_LOAD_OPEN, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 1, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "改名" : "Ren",
                           th->box_bg, th->box_border, th->text_main, UIBTN_LOAD_RENAME, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 2, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "削除" : "Del",
                           th->box_bg, th->accent_red, th->accent_red, UIBTN_LOAD_DELETE, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 3, ld_by, bw, ld_btn_h },
                           "IME",
                           th->box_bg, th->box_border, th->text_main, UIBTN_LOAD_IME, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 4, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "閉じる" : "Close",
                           th->box_bg, th->box_border, th->text_sub, UIBTN_LOAD_CANCEL, 0);
#else
            int nbtns = 4;
            int bw = (panel_w - gap * (nbtns - 1)) / nbtns;
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 0, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "読込" : "Load",
                           th->list_sel_bg, th->accent_cyan, th->text_main, UIBTN_LOAD_OPEN, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 1, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "改名" : "Rename",
                           th->box_bg, th->box_border, th->text_main, UIBTN_LOAD_RENAME, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 2, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "削除" : "Delete",
                           th->box_bg, th->accent_red, th->accent_red, UIBTN_LOAD_DELETE, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + (bw + gap) * 3, ld_by, bw, ld_btn_h },
                           ui_lang == LANG_JA ? "閉じる" : "Close",
                           th->box_bg, th->box_border, th->text_sub, UIBTN_LOAD_CANCEL, 0);
#endif
        }
#ifdef __EMSCRIPTEN__
    } else if (header_adjust_mode) {
        const char *ha_title = (ui_lang == LANG_JA)
            ? "[ヘッダー高さ・上部余白の調整]"
            : "[Adjust Header Height / Top Padding]";
        draw_text(ren, font_sm, ha_title, sx, sy, th->accent_yellow);
        sy += line_sm + 4;

        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "現在のオフセット: %+d px  (範囲: -60 〜 +160 px)", header_top_pad);
        } else {
            snprintf(line, sizeof(line), "Current Offset  : %+d px  (Range: -60 to +160 px)", header_top_pad);
        }
        draw_text(ren, font_sm, line, sx, sy, th->accent_cyan);
        sy += line_sm + 6;

        int bh = line_sm + 8;
        int bw = (panel_w - 8) / 2;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, bw, bh },
                       ui_lang == LANG_JA ? "-4px (上へ)" : "-4px (Up)",
                       th->box_bg, th->accent_cyan, th->text_main, UIBTN_HDR_MINUS, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + bw + 8, sy, bw, bh },
                       ui_lang == LANG_JA ? "+4px (下へ)" : "+4px (Down)",
                       th->box_bg, th->accent_cyan, th->text_main, UIBTN_HDR_PLUS, 0);
        sy += bh + 6;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, bw, bh },
                       ui_lang == LANG_JA ? "0px リセット" : "Reset (0px)",
                       th->box_bg, th->box_border, th->text_main, UIBTN_HDR_RESET, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + bw + 8, sy, bw, bh },
                       ui_lang == LANG_JA ? "完了" : "Done",
                       th->list_sel_bg, th->accent_green, th->text_main, UIBTN_HDR_DONE, 0);
        sy += bh + 8;
#endif
    } else if (clip_mode == CLIP_SELECT) {
        const char *cs_title = (ui_lang == LANG_JA)
            ? (clip_is_cut ? "[矩形カット範囲の選択中]" : "[矩形コピー範囲の選択中]")
            : (clip_is_cut ? "[Select Cut Rectangle]" : "[Select Copy Rectangle]");
        draw_text(ren, font_sm, cs_title, sx, sy, clip_is_cut ? th->accent_orange : th->accent_cyan);
        sy += line_sm + 4;

        const char *guide = clip_select_waiting_first
            ? (ui_lang == LANG_JA ? "マップ上の始点セルをクリック／ドラッグしてください"
                                  : "Click or drag the start cell on the map")
            : (ui_lang == LANG_JA ? "終点セルをクリック／ドラッグ後「範囲決定」を押してください"
                                  : "Adjust end cell by click/drag, then confirm");
        draw_text(ren, font_xs, guide, sx, sy, th->text_main);
        sy += line_sm + 4;

        int bh = line_sm + 8;
        if (!clip_select_waiting_first) {
            int bw = (panel_w - 8) / 2;
            draw_ui_button(ren, (SDL_Rect){ sx, sy, bw, bh },
                           ui_lang == LANG_JA ? "範囲決定" : "Confirm Area",
                           th->list_sel_bg, th->accent_green, th->text_main, UIBTN_CLIP_SEL_CONFIRM, 0);
            draw_ui_button(ren, (SDL_Rect){ sx + bw + 8, sy, bw, bh },
                           ui_lang == LANG_JA ? "始点再選択" : "Re-pick Start",
                           th->box_bg, th->box_border, th->text_main, UIBTN_CLIP_SEL_RESET, 0);
            sy += bh + 6;
        }
        draw_ui_button(ren, (SDL_Rect){ sx, sy, panel_w, bh },
                       ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                       th->box_bg, th->box_border, th->text_sub, UIBTN_CLIP_CANCEL, 0);
        sy += bh + 6;
    } else if (clip_mode == CLIP_PASTE) {
        const char *cp_title = (ui_lang == LANG_JA)
            ? "[貼り付け先の選択中]"
            : "[Select Paste Position]";
        draw_text(ren, font_sm, cp_title, sx, sy, clip_is_cut ? th->accent_orange : th->accent_yellow);
        sy += line_sm + 4;

        const char *guide = (ui_lang == LANG_JA)
            ? "マップをクリック／ドラッグして位置を合わせてください"
            : "Click or drag on the map to position";
        draw_text(ren, font_xs, guide, sx, sy, th->text_main);
        sy += line_sm + 4;

        int bh = line_sm + 8;
        int bw = (panel_w - 8) / 2;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, bw, bh },
                       ui_lang == LANG_JA ? "左90°回転" : "Rotate CCW",
                       th->box_bg, th->accent_cyan, th->text_main, UIBTN_CLIP_ROT_CCW, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + bw + 8, sy, bw, bh },
                       ui_lang == LANG_JA ? "右90°回転" : "Rotate CW",
                       th->box_bg, th->accent_cyan, th->text_main, UIBTN_CLIP_ROT_CW, 0);
        sy += bh + 6;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, bw, bh },
                       ui_lang == LANG_JA ? "貼付実行" : "Paste Here",
                       th->list_sel_bg, th->accent_green, th->text_main, UIBTN_CLIP_PASTE_EXEC, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + bw + 8, sy, bw, bh },
                       ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                       th->box_bg, th->box_border, th->text_sub, UIBTN_CLIP_CANCEL, 0);
        sy += bh + 6;
    } else if (warp_select_mode) {
        const char *ws_title = (ui_lang == LANG_JA)
            ? "[ワープ先座標の選択 (同一階層限定)]"
            : "[Select Warp Destination (Same Floor)]";
        draw_text(ren, font_sm, ws_title, sx, sy, th->accent_yellow);
        sy += line_sm + 4;

        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "ワープ元: B%dF (E%02d, N%02d)", f + 1, warp_orig_x, warp_orig_y);
        } else {
            snprintf(line, sizeof(line), "Origin  : B%dF (E%02d, N%02d)", f + 1, warp_orig_x, warp_orig_y);
        }
        draw_text(ren, font_sm, line, sx, sy, th->text_main);
        sy += line_sm;

        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "ワープ先: B%dF (E%02d, N%02d)", f + 1, map.cx, map.cy);
        } else {
            snprintf(line, sizeof(line), "Dest    : B%dF (E%02d, N%02d)", f + 1, map.cx, map.cy);
        }
        draw_text(ren, font_sm, line, sx, sy, th->accent_cyan);
        sy += line_sm + 6;

        int bh = line_sm + 8;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, panel_w, bh },
                       ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                       th->box_bg, th->box_border, th->text_sub, UIBTN_WARP_CANCEL, 0);
        sy += bh + 6;

        const char *ws_k1 = (ui_lang == LANG_JA)
            ? "マップ上のワープ先セルをクリックで確定"
            : "Click a cell on the map to set warp target";
        if (sy + line_sm <= area_bottom) { draw_text(ren, font_xs, ws_k1, sx, sy, th->text_sub); }
    } else if (tp_mode) {
        /* テレポーテーション相対座標計算パネル */
        int dx = calc_shortest_delta(tp_orig_x, map.cx, sz);
        int dy = calc_shortest_delta(tp_orig_y, map.cy, sz);
        int df = map.cur_floor - tp_orig_f;

        const char *tp_title = (ui_lang == LANG_JA)
            ? "[テレポーテーション計測]"
            : "[Teleport Calculator]";
        draw_text(ren, font_sm, tp_title, sx, sy, th->accent_cyan);
        sy += line_sm + 2;

        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "起点: B%dF (E%02d, N%02d)  ->  目的: B%dF (E%02d, N%02d)",
                     tp_orig_f + 1, tp_orig_x, tp_orig_y, f + 1, map.cx, map.cy);
        } else {
            snprintf(line, sizeof(line), "Orig: B%dF (E%02d, N%02d)  ->  Dest: B%dF (E%02d, N%02d)",
                     tp_orig_f + 1, tp_orig_x, tp_orig_y, f + 1, map.cx, map.cy);
        }
        draw_text(ren, font_xs, line, sx, sy, th->text_sub);
        sy += line_sm;

        /* 相対座標ボックス (左: 負数なし・方向反転 / 右: 負数あり・方向固定) */
        int tp_box_h = line_md * 3 + 12;
        SDL_Rect tp_box = {sx, sy, panel_w, tp_box_h};
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &tp_box);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &tp_box);

        int mid_x = sx + panel_w / 2;
        SDL_SetRenderDrawColor(ren, th->box_border.r, th->box_border.g, th->box_border.b, 255);
        SDL_RenderDrawLine(ren, mid_x, sy + 4, mid_x, sy + tp_box_h - 4);

        const char *pos_ja[3] = { "下", "東", "北" };
        const char *neg_ja[3] = { "上", "西", "南" };
        const char *pos_en[3] = { "Down", "East", "North" };
        const char *neg_en[3] = { "Up", "West", "South" };
        int tp_vals[3] = { df, dx, dy };

        for (int i = 0; i < 3; i++) {
            int row_y = sy + 6 + i * line_md;
            int val = tp_vals[i];
            int vw = 0, vh = 0;

            /* 左列: 負数なし (負のとき方向反転 + 絶対値) */
            const char *lbl_l = (ui_lang == LANG_JA)
                ? (val < 0 ? neg_ja[i] : pos_ja[i])
                : (val < 0 ? neg_en[i] : pos_en[i]);
            draw_text(ren, font_md, lbl_l, sx + 12, row_y, th->text_main);

            snprintf(line, sizeof(line), "%d", abs(val));
            if (font_md) TTF_SizeUTF8(font_md, line, &vw, &vh);
            draw_text(ren, font_md, line, mid_x - 14 - vw, row_y, th->accent_yellow);

            /* 右列: 既存の負数あり (方向固定 + 符号付き) */
            const char *lbl_r = (ui_lang == LANG_JA) ? pos_ja[i] : pos_en[i];
            draw_text(ren, font_md, lbl_r, mid_x + 12, row_y, th->text_sub);

            snprintf(line, sizeof(line), "%+d", val);
            vw = 0;
            if (font_md) TTF_SizeUTF8(font_md, line, &vw, &vh);
            draw_text(ren, font_md, line, sx + panel_w - 14 - vw, row_y, th->text_main);
        }
        sy += tp_box_h + line_sm / 2;

        /* 着地予定マスの安全性表示 (未踏破警告) */
        if (!cur_c->visited) {
            const char *warn = (ui_lang == LANG_JA)
                ? "警告: 未踏破セルです (石の中・壁内の危険あり)"
                : "WARNING: Unvisited cell (Risk of solid rock!)";
            draw_text(ren, font_sm, warn, sx, sy, th->accent_red);
        } else {
            const char *safe = (ui_lang == LANG_JA)
                ? "安全確認: 踏破済みセル"
                : "Status: Visited cell";
            draw_text(ren, font_sm, safe, sx, sy, th->accent_green);
        }
        sy += line_sm;

        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "着地床: %s", TILE_NAMES_JA[cur_c->tile]);
        } else {
            snprintf(line, sizeof(line), "Tile  : %s", TILE_NAMES_EN[cur_c->tile]);
        }
        draw_text(ren, font_sm, line, sx, sy, th->text_main);
        sy += line_sm + 4;

        int tbh = line_sm + 6;
        int tbw = (panel_w - 8) / 2;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, tbw, tbh },
                       ui_lang == LANG_JA ? "上の階へ" : "Floor Up",
                       th->box_bg, th->accent_cyan, th->text_main, UIBTN_TP_FLOOR_UP, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + tbw + 8, sy, tbw, tbh },
                       ui_lang == LANG_JA ? "下の階へ" : "Floor Down",
                       th->box_bg, th->accent_cyan, th->text_main, UIBTN_TP_FLOOR_DN, 0);
        sy += tbh + 4;
        draw_ui_button(ren, (SDL_Rect){ sx, sy, tbw, tbh },
                       ui_lang == LANG_JA ? "転送先へ移動" : "Move Here",
                       th->list_sel_bg, th->accent_green, th->text_main, UIBTN_TP_CONFIRM, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + tbw + 8, sy, tbw, tbh },
                       ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                       th->box_bg, th->box_border, th->text_sub, UIBTN_TP_CANCEL, 0);
        sy += tbh + 4;
    } else if (!fp_show_help && area_h > 60) {
        /* 縦画面で3Dビューが縦長になりすぎないよう Pomera(1280x768) 相当の比率を上限にする */
        int fp_h = area_h;
        int max_fp_h = (panel_w * 94) / 100;
        if (fp_h > max_fp_h) fp_h = max_fp_h;
        last_fp_rect = (SDL_Rect){ sx, sy, panel_w, fp_h };
        last_fp_visible = true;
        render_first_person_view(ren, sx, sy, panel_w, fp_h);
    } else if (view_mode == MODE_FIRSTPERSON && fp_show_help) {
        int help_bottom_limit = portrait ? (win_h - (line_md + line_sm + 10)) : (win_h - line_sm - 12);
        const char *help_fp_en[] = {
            "[1st-Person Controls] (3: Back to 3D)",
            (fp_down_mode == FP_DOWN_STRAFE_BACK) ? "Up/Dn / L/R     : Move Fwd/Back / Turn L,R"
            : (fp_down_mode == FP_DOWN_TURN_BACK) ? "Up/Dn / L/R     : Fwd/Turn&Back / Turn L,R"
                                                  : "Up/Dn / L/R     : Move Fwd/180 / Turn L,R",
            "Ctrl+Arr,/ \\,x  : Strafe / DnMode (3-way)",
            "Shift+Arrows    : Wall ON / Any Wall OFF",
            "d b l o i c->Arr: Door/Bar/Lock/1Way/Grate/Conv",
            "PgUp/Dn / < >   : Go Floor Up / Floor Down",
            "f / p / e       : Stairs+EV/Pit+Cht/Lair+Evt",
            "w z r a s m     : Warp/Dark/Rock/Anti/Rot/Msg",
            "Spc/Ent/BS/Del  : Visit/Note/ClrFloor/ClrAll",
            "Ctrl+z/y/c/x/v/p: Undo/Redo/Cpy/Cut/Pst/PNG",
#ifdef __EMSCRIPTEN__
            "n / v / h / t   : NoClip / Visit / Hdr / Calc",
#else
            "n / v / g / t   : NoClip / Visit / Dir / Calc",
#endif
            "1 / 2 / 3       : Lang / Dungeons / 3D View",
            "4 / 5 / 6       : Save As / Save / Load",
            "7 / 8 / 9       : Theme / Reset / Map Size",
            "0 / Tab / Esc   : FullScr / Mode / Cancel",
            NULL
        };
        const char *help_fp_ja[] = {
            "[主観モード操作] (3: 3D画面へ戻る)",
            (fp_down_mode == FP_DOWN_STRAFE_BACK) ? "上下 / 左右     : 前進・後退(維持) / 旋回"
            : (fp_down_mode == FP_DOWN_TURN_BACK) ? "上下 / 左右     : 前進・反転後退 / 旋回"
                                                  : "上下 / 左右     : 前進・反転 / 左・右旋回",
            "Ctrl+矢,/ \\,x   : 蟹歩き / ↓動作切替(3種)",
            "Shift+矢印      : 通常壁ON / 各種壁OFF",
            "d b l o i c->矢 : 扉/閂扉/鍵扉/一通/鉄格/ｺﾝﾍﾞｱ",
            "PgUp/Dn / < >   : 上の階層 / 下の階層へ移動",
            "f / p / e       : 階段+EV/ﾋﾟｯﾄ+ｼｭｰﾄ/玄室+ｲﾍﾞﾝﾄ",
            "w z r a s m     : ﾜｰﾌﾟ/闇/石/禁呪/回転+SW/Msg",
            "Spc/Ent/BS/Del  : 踏破色/ﾒﾓ/床消去/全消去",
            "Ctrl+z/y/c/x/v/p: 戻/再/複/切/貼/PNG出力",
#ifdef __EMSCRIPTEN__
            "n / v / h / t   : すり抜け/踏破/ﾍｯﾀﾞ/計算",
#else
            "n / v / g / t   : すり抜け/踏破/ﾌｫﾙﾀﾞ/計算",
#endif
            "1 / 2 / 3       : 言語 / ﾀﾞﾝｼﾞｮﾝ管理 / 3D",
            "4 / 5 / 6       : 別名保存 / 上書保存 / 読込",
            "7 / 8 / 9       : 色切替 / 初期化 / ﾏｯﾌﾟ変更",
            "0 / Tab / Esc   : 全画面 / ﾓｰﾄﾞ切替 / ｷｬﾝｾﾙ",
            NULL
        };
        const char **help = (ui_lang == LANG_JA) ? help_fp_ja : help_fp_en;
        draw_help_lines(ren, help, sx, &sy, help_bottom_limit, panel_w, line_sm,
                        th->accent_orange, th->text_main, th->text_sub);
    } else {
        int help_bottom_limit = portrait ? (win_h - (line_md + line_sm + 10)) : (win_h - line_sm - 12);
        const char *help_en[] = {
            "[Overview Controls] (Tab: 1st-Person)",
            "Arrows  / \\     : Move Cursor / Turn L,R",
            "Shift+Arrows    : Wall ON / Any Wall OFF",
            "d b l o i c->Arr: Door/Bar/Lock/1Way/Grate/Conv",
            "PgUp/Dn / < >   : Go Floor Up / Floor Down",
            "f / p / e       : Stairs+EV/Pit+Cht/Lair+Evt",
            "w z r a s m     : Warp/Dark/Rock/Anti/Rot/Msg",
            "Spc/Ent/BS/Del  : Visit/Note/ClrFloor/ClrAll",
            "Ctrl+z/y/c/x/v/p: Undo/Redo/Cpy/Cut/Pst/PNG",
#ifdef __EMSCRIPTEN__
            "h / t           : Header / Teleport Calc",
#else
            "g / t           : Dir / Teleport Calc",
#endif
            "1 / 2 / 3       : Lang / Dungeons / 3D View",
            "4 / 5 / 6       : Save As / Save / Load",
            "7 / 8 / 9       : Theme / Reset / Map Size",
            "0 / Tab / Esc   : FullScr / Mode / Cancel",
            NULL
        };
        const char *help_ja[] = {
            "[俯瞰モード操作] (Tab: 主観モード)",
            "矢印   / \\      : ｶｰｿﾙ移動 / 左・右旋回",
            "Shift+矢印      : 通常壁ON / 各種壁OFF",
            "d b l o i c->矢 : 扉/閂扉/鍵扉/一通/鉄格/ｺﾝﾍﾞｱ",
            "PgUp/Dn / < >   : 上の階層 / 下の階層へ移動",
            "f / p / e       : 階段+EV/ﾋﾟｯﾄ+ｼｭｰﾄ/玄室+ｲﾍﾞﾝﾄ",
            "w z r a s m     : ﾜｰﾌﾟ/闇/石/禁呪/回転+SW/Msg",
            "Spc/Ent/BS/Del  : 踏破色/ﾒﾓ/床消去/全消去",
            "Ctrl+z/y/c/x/v/p: 戻/再/複/切/貼/PNG出力",
#ifdef __EMSCRIPTEN__
            "h / t           : ﾍｯﾀﾞ調整 / ﾃﾚﾎﾟｰﾄ座標計算",
#else
            "g / t           : ﾌｫﾙﾀﾞ変更 / ﾃﾚﾎﾟｰﾄ座標計算",
#endif
            "1 / 2 / 3       : 言語 / ﾀﾞﾝｼﾞｮﾝ管理 / 3D",
            "4 / 5 / 6       : 別名保存 / 上書保存 / 読込",
            "7 / 8 / 9       : 色切替 / 初期化 / ﾏｯﾌﾟ変更",
            "0 / Tab / Esc   : 全画面 / ﾓｰﾄﾞ切替 / ｷｬﾝｾﾙ",
            NULL
        };

        const char **help = (ui_lang == LANG_JA) ? help_ja : help_en;
        draw_help_lines(ren, help, sx, &sy, help_bottom_limit, panel_w, line_sm,
                        th->accent_green, th->text_main, th->text_sub);
    }

    if (portrait) {
        int foot_y = win_h - (line_md + line_sm + 6);
        snprintf(line, sizeof(line), "%s  [2]", map.dungeon_name);
        draw_text(ren, font_md, line, sx, foot_y, th->accent_yellow);
        foot_y += line_md - 2;

        snprintf(line, sizeof(line), "%s (%s%s) [%s/%s/%s]",
                 APP_TITLE, disp_file, dirty_mark, mode_tag,
                 ui_lang == LANG_JA ? "JA" : "EN",
                 ui_lang == LANG_JA ? th->name_ja : th->name_en);
        draw_text(ren, font_xs, line, sx, foot_y,
                  warp_select_mode ? th->accent_yellow
                                   : (tp_mode ? th->accent_cyan
                                              : th->accent_orange));
    } else {
        draw_text(ren, font_sm, status_msg, sx, win_h - line_sm - 8, th->accent_cyan);
    }

    /* y/n 確認ダイアログを画面中央の最前面にモーダル表示 */
    if (input_mode == INPUT_CONFIRM_LOCKED ||
        input_mode == INPUT_CONFIRM_WARP ||
        input_mode == INPUT_CONFIRM_TP ||
        input_mode == INPUT_CONFIRM_QUIT ||
        input_mode == INPUT_CONFIRM_RESET_CUR_MAP ||
        input_mode == INPUT_CONFIRM_RESET_CUR_VISITED ||
        input_mode == INPUT_CONFIRM_RESET_MAP ||
        input_mode == INPUT_CONFIRM_RESET_VISITED ||
        input_mode == INPUT_CONFIRM_DELETE_DUNGEON ||
        input_mode == INPUT_CONFIRM_DELETE_FILE) {
        const char *m_title = "";
        const char *m_keys  = "";
        char m_title_buf[256] = "";
        SDL_Color m_col = th->accent_cyan;

        if (input_mode == INPUT_CONFIRM_LOCKED) {
            m_title = (ui_lang == LANG_JA)
                ? "鍵がかかっています。進みますか？"
                : "This door is locked. Proceed?";
            m_keys = (ui_lang == LANG_JA)
                ? "[y / Enter] 進む   [n / Esc] キャンセル"
                : "[y / Enter] Go     [n / Esc] Cancel";
            m_col = th->accent_yellow;
        } else if (input_mode == INPUT_CONFIRM_WARP) {
            if (ui_lang == LANG_JA) {
                snprintf(m_title_buf, sizeof(m_title_buf),
                         "ワープ先 (E%02d, N%02d) に移動しますか？",
                         confirm_warp_x, confirm_warp_y);
            } else {
                snprintf(m_title_buf, sizeof(m_title_buf),
                         "Warp to (E%02d, N%02d)?",
                         confirm_warp_x, confirm_warp_y);
            }
            m_title = m_title_buf;
            m_keys = (ui_lang == LANG_JA)
                ? "[y / Enter] 移動する   [n / Esc] キャンセル"
                : "[y / Enter] Warp       [n / Esc] Cancel";
            m_col = th->accent_cyan;
        } else if (input_mode == INPUT_CONFIRM_TP) {
            if (ui_lang == LANG_JA) {
                snprintf(m_title_buf, sizeof(m_title_buf),
                         "転送先 (B%dF E%02d, N%02d) に移動しますか？",
                         map.cur_floor + 1, map.cx, map.cy);
            } else {
                snprintf(m_title_buf, sizeof(m_title_buf),
                         "Move to target (B%dF E%02d, N%02d)?",
                         map.cur_floor + 1, map.cx, map.cy);
            }
            m_title = m_title_buf;
            m_keys = (ui_lang == LANG_JA)
                ? "[y / Enter] 移動する   [n / Esc] キャンセル"
                : "[y / Enter] Move       [n / Esc] Cancel";
            m_col = th->accent_cyan;
        } else if (input_mode == INPUT_CONFIRM_RESET_CUR_MAP) {
            if (ui_lang == LANG_JA) {
                snprintf(m_title_buf, sizeof(m_title_buf), "現在の階層 (B%dF) のマップ情報を削除しますか？", map.cur_floor + 1);
            } else {
                snprintf(m_title_buf, sizeof(m_title_buf), "Clear map data on B%dF?", map.cur_floor + 1);
            }
            m_title = m_title_buf;
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 削除する   [n / Esc] キャンセル"
                : "[y] Clear      [n / Esc] Cancel";
            m_col = th->accent_red;
        } else if (input_mode == INPUT_CONFIRM_RESET_CUR_VISITED) {
            if (ui_lang == LANG_JA) {
                snprintf(m_title_buf, sizeof(m_title_buf), "現在の階層 (B%dF) の踏破済み情報を削除しますか？", map.cur_floor + 1);
            } else {
                snprintf(m_title_buf, sizeof(m_title_buf), "Clear visited data on B%dF?", map.cur_floor + 1);
            }
            m_title = m_title_buf;
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 削除する   [n / Esc] キャンセル"
                : "[y] Clear      [n / Esc] Cancel";
            m_col = th->accent_yellow;
        } else if (input_mode == INPUT_CONFIRM_RESET_MAP) {
            m_title = (ui_lang == LANG_JA)
                ? "マップを全消去しますか？"
                : "Clear entire map?";
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 消去する   [n / Esc] キャンセル"
                : "[y] Clear      [n / Esc] Cancel";
            m_col = th->accent_red;
        } else if (input_mode == INPUT_CONFIRM_RESET_VISITED) {
            m_title = (ui_lang == LANG_JA)
                ? "全階層の踏破色を消去しますか？"
                : "Clear all visited colors?";
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 消去する   [n / Esc] キャンセル"
                : "[y] Clear      [n / Esc] Cancel";
            m_col = th->accent_yellow;
        } else if (input_mode == INPUT_CONFIRM_DELETE_DUNGEON) {
            const char *dname = (confirm_del_dungeon_idx >= 0 && confirm_del_dungeon_idx < dungeon_count)
                ? dungeon_headers[confirm_del_dungeon_idx].name : "";
            if (ui_lang == LANG_JA) {
                snprintf(m_title_buf, sizeof(m_title_buf), "ダンジョン #%d (%s) を削除しますか？",
                         confirm_del_dungeon_idx + 1, dname);
            } else {
                snprintf(m_title_buf, sizeof(m_title_buf), "Delete dungeon #%d (%s)?",
                         confirm_del_dungeon_idx + 1, dname);
            }
            m_title = m_title_buf;
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 削除する   [n / Esc] キャンセル"
                : "[y] Delete     [n / Esc] Cancel";
            m_col = th->accent_red;
        } else if (input_mode == INPUT_CONFIRM_DELETE_FILE) {
            if (ui_lang == LANG_JA) {
                snprintf(m_title_buf, sizeof(m_title_buf), "ファイル \"%s\" を削除しますか？",
                         confirm_del_file_disp);
            } else {
                snprintf(m_title_buf, sizeof(m_title_buf), "Delete file \"%s\"?",
                         confirm_del_file_disp);
            }
            m_title = m_title_buf;
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 削除する   [n / Esc] キャンセル"
                : "[y] Delete     [n / Esc] Cancel";
            m_col = th->accent_red;
        } else if (input_mode == INPUT_CONFIRM_QUIT) {
            m_title =
#ifdef __EMSCRIPTEN__
                map_dirty
                    ? (ui_lang == LANG_JA ? "変更を保存して終了しますか？" : "Save changes and quit?")
                    : (ui_lang == LANG_JA ? "アプリを終了しますか？" : "Quit application?");
#else
                map_dirty
                    ? (ui_lang == LANG_JA ? "未保存の変更があります。終了しますか？" : "Unsaved changes exist. Quit?")
                    : (ui_lang == LANG_JA ? "アプリを終了しますか？" : "Quit application?");
#endif
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 終了する   [n / Esc] キャンセル"
                : "[y] Quit       [n / Esc] Cancel";
            m_col = th->accent_red;
        }

        /* 背景を半透明で暗転 */
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 145);
        SDL_Rect dim = { 0, 0, win_w, win_h };
        SDL_RenderFillRect(ren, &dim);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

        int tw = 0, kw = 0, th_px = 0;
        if (font_md) TTF_SizeUTF8(font_md, m_title, &tw, &th_px);
        if (font_sm) TTF_SizeUTF8(font_sm, m_keys, &kw, NULL);
        int content_w = (tw > kw) ? tw : kw;
        int mw = content_w + 48;
        int min_w = (win_w * 42) / 100;
        if (mw < min_w) mw = min_w;
        if (mw > win_w - 24) mw = win_w - 24;
        int mbh = line_sm + 10;
        int mh = line_md + line_sm + mbh + 44;
        int mx = (win_w - mw) / 2;
        int my = (win_h - mh) / 2;

        /* モーダル表示中は背面UIボタンを無効化 */
        ui_btns_clear();

        /* ダイアログ本体と二重枠 */
        SDL_Rect mbox = { mx, my, mw, mh };
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &mbox);
        SDL_SetRenderDrawColor(ren, m_col.r, m_col.g, m_col.b, 255);
        SDL_RenderDrawRect(ren, &mbox);
        SDL_Rect mbox_in = { mx + 2, my + 2, mw - 4, mh - 4 };
        SDL_RenderDrawRect(ren, &mbox_in);

        draw_text_centered(ren, font_md, m_title, mx, my + 12, mw, line_md, m_col);
        draw_text_centered(ren, font_sm, m_keys,  mx, my + 16 + line_md, mw, line_sm, th->text_sub);

        int btn_gap = 16;
        int btn_w = (mw - 48 - btn_gap) / 2;
        if (btn_w < 72) btn_w = 72;
        int bx0 = mx + (mw - (btn_w * 2 + btn_gap)) / 2;
        int by0 = my + mh - mbh - 12;
        draw_ui_button(ren, (SDL_Rect){ bx0, by0, btn_w, mbh },
                       ui_lang == LANG_JA ? "はい" : "Yes",
                       th->list_sel_bg, m_col, th->text_main, UIBTN_MODAL_YES, 0);
        draw_ui_button(ren, (SDL_Rect){ bx0 + btn_w + btn_gap, by0, btn_w, mbh },
                       ui_lang == LANG_JA ? "いいえ" : "No",
                       th->box_bg, th->box_border, th->text_sub, UIBTN_MODAL_NO, 0);
    }

    /* 特殊壁サブメニュー描画 */
    if (wall_menu_open) {
        const char *labels_ja[WMENU_COUNT] = {
            "扉", "鍵付き扉", "隠し扉", "鉄格子", "閂扉  ▶", "一方通行 ▶"
        };
        const char *labels_en[WMENU_COUNT] = {
            "Door", "Locked Door", "Secret Door", "Grate", "Barred ▶", "One-Way ▶"
        };
        const char **labels = (ui_lang == LANG_JA) ? labels_ja : labels_en;
        int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
        SDL_Rect mr = get_wall_menu_rect();

        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &mr);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &mr);

        for (int i = 0; i < WMENU_COUNT; i++) {
            SDL_Rect ir = { mr.x + 2, mr.y + 4 + i * item_h, mr.w - 4, item_h };
            if (i == wall_menu_hover) {
                SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                SDL_RenderFillRect(ren, &ir);
            }
            draw_text(ren, font_sm, labels[i], ir.x + 8, ir.y + 4,
                      (i == wall_menu_hover) ? th->accent_yellow : th->text_main);
        }

        /* 閂扉 / 一方通行のホバー時サブ選択肢 */
        if (wall_menu_hover == WMENU_BARRED || wall_menu_hover == WMENU_ONEWAY) {
            SDL_Rect sr = get_wall_submenu_rect(wall_menu_hover);
            SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
            SDL_RenderFillRect(ren, &sr);
            SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 255);
            SDL_RenderDrawRect(ren, &sr);

            bool is_horiz = (wall_menu_dir == DIR_N || wall_menu_dir == DIR_S);
            const char *sub_ja_bh[2] = { "↑ 側に閂", "↓ 側に閂" };
            const char *sub_ja_bv[2] = { "→ 側に閂", "← 側に閂" };
            const char *sub_en_bh[2] = { "Bar on ↑ side", "Bar on ↓ side" };
            const char *sub_en_bv[2] = { "Bar on → side", "Bar on ← side" };
            const char *sub_ja_oh[2] = { "↑ へ通過可", "↓ へ通過可" };
            const char *sub_ja_ov[2] = { "→ へ通過可", "← へ通過可" };
            const char *sub_en_oh[2] = { "Pass to ↑", "Pass to ↓" };
            const char *sub_en_ov[2] = { "Pass to →", "Pass to ←" };
            const char **slabels = (wall_menu_hover == WMENU_BARRED)
                ? (ui_lang == LANG_JA ? (is_horiz ? sub_ja_bh : sub_ja_bv)
                                      : (is_horiz ? sub_en_bh : sub_en_bv))
                : (ui_lang == LANG_JA ? (is_horiz ? sub_ja_oh : sub_ja_ov)
                                      : (is_horiz ? sub_en_oh : sub_en_ov));

            for (int si = 0; si < 2; si++) {
                SDL_Rect sir = { sr.x + 2, sr.y + 4 + si * item_h, sr.w - 4, item_h };
                if (si == wall_menu_sub_hover) {
                    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                    SDL_RenderFillRect(ren, &sir);
                }
                draw_text(ren, font_sm, slabels[si], sir.x + 8, sir.y + 4,
                          (si == wall_menu_sub_hover) ? th->accent_yellow : th->text_main);
            }
        }
    }

    /* 床サブメニュー描画 */
    if (floor_menu_open) {
        const char *labels_ja[FMENU_COUNT] = {
            "消去       ▶", "玄室", "イベント",
            "フロア移動 ▶", "トラップ   ▶", "特殊エリア ▶", "コンベア   ▶", "その他     ▶",
            "メモ入力"
        };
        const char *labels_en[FMENU_COUNT] = {
            "Clear      ▶", "Enemy Room", "Event",
            "Floor Move ▶", "Trap       ▶", "Special    ▶", "Conveyor   ▶", "Other      ▶",
            "Memo"
        };
        const char **labels = (ui_lang == LANG_JA) ? labels_ja : labels_en;
        int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
        SDL_Rect mr = get_floor_menu_rect();

        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &mr);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &mr);

        for (int i = 0; i < FMENU_COUNT; i++) {
            SDL_Rect ir = { mr.x + 2, mr.y + 4 + i * item_h, mr.w - 4, item_h };
            if (i == floor_menu_hover) {
                SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                SDL_RenderFillRect(ren, &ir);
            }
            draw_text(ren, font_sm, labels[i], ir.x + 8, ir.y + 4,
                      (i == floor_menu_hover) ? th->accent_yellow : th->text_main);
        }

        int sub_cnt = get_floor_sub_count(floor_menu_hover);
        if (sub_cnt > 0) {
            SDL_Rect sr = get_floor_submenu_rect(floor_menu_hover);
            SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
            SDL_RenderFillRect(ren, &sr);
            SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 255);
            SDL_RenderDrawRect(ren, &sr);

            static const char *s_ja_cl[3] = { "消去（床のみ）", "消去（床・壁）", "消去（踏破色）" };
            static const char *s_en_cl[3] = { "Clear (Floor)", "Clear (Floor+Walls)", "Clear (Visited)" };
            static const char *s_ja_fl[3] = { "上り階段", "下り階段", "エレベーター" };
            static const char *s_en_fl[3] = { "Stairs Up", "Stairs Down", "Elevator" };
            static const char *s_ja_tr[4] = { "ピット", "シュート", "回転床", "ワープ" };
            static const char *s_en_tr[4] = { "Pit", "Chute", "Spinner", "Warp" };
            static const char *s_ja_sp[2] = { "ダークゾーン", "魔法禁止" };
            static const char *s_en_sp[2] = { "Dark Zone", "Anti-Magic" };
            static const char *s_ja_cv[4] = { "↑ 北", "→ 東", "↓ 南", "← 西" };
            static const char *s_en_cv[4] = { "↑ North", "→ East", "↓ South", "← West" };
            static const char *s_ja_ot[3] = { "スイッチ", "メッセージ床", "石" };
            static const char *s_en_ot[3] = { "Switch", "Message", "Rock" };

            const char **slabels = NULL;
            if (floor_menu_hover == FMENU_CLEAR)         slabels = (ui_lang == LANG_JA) ? s_ja_cl : s_en_cl;
            else if (floor_menu_hover == FMENU_FLOOR)    slabels = (ui_lang == LANG_JA) ? s_ja_fl : s_en_fl;
            else if (floor_menu_hover == FMENU_TRAP)     slabels = (ui_lang == LANG_JA) ? s_ja_tr : s_en_tr;
            else if (floor_menu_hover == FMENU_SPECIAL)  slabels = (ui_lang == LANG_JA) ? s_ja_sp : s_en_sp;
            else if (floor_menu_hover == FMENU_CONVEYOR) slabels = (ui_lang == LANG_JA) ? s_ja_cv : s_en_cv;
            else                                         slabels = (ui_lang == LANG_JA) ? s_ja_ot : s_en_ot;

            for (int si = 0; si < sub_cnt; si++) {
                SDL_Rect sir = { sr.x + 2, sr.y + 4 + si * item_h, sr.w - 4, item_h };
                if (si == floor_menu_sub_hover) {
                    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                    SDL_RenderFillRect(ren, &sir);
                }
                draw_text(ren, font_sm, slabels[si], sir.x + 8, sir.y + 4,
                          (si == floor_menu_sub_hover) ? th->accent_yellow : th->text_main);
            }
        }
    }

    /* その他メニュー描画 (キー表記なし・▶右揃え・幅自動調整) */
    if (other_menu_open) {
        const char **labels = get_other_menu_labels();
        int item_h = (loaded_font_base > 0 ? loaded_font_base : 14) + 10;
        SDL_Rect mr = get_other_menu_rect();
        int arrow_w = 0;
        if (font_sm) TTF_SizeUTF8(font_sm, "▶", &arrow_w, NULL);

        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &mr);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &mr);

        for (int i = 0; i < OMENU_COUNT; i++) {
            SDL_Rect ir = { mr.x + 2, mr.y + 4 + i * item_h, mr.w - 4, item_h };
            SDL_Color col = (i == other_menu_hover) ? th->accent_yellow : th->text_main;
            if (i == other_menu_hover) {
                SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                SDL_RenderFillRect(ren, &ir);
            }
            draw_text(ren, font_sm, labels[i], ir.x + 8, ir.y + 4, col);
            if (get_other_sub_count(i) > 0) {
                draw_text(ren, font_sm, "▶", ir.x + ir.w - arrow_w - 8, ir.y + 4, col);
            }
        }

        int sub_cnt = get_other_sub_count(other_menu_hover);
        if (sub_cnt > 0) {
            SDL_Rect sr = get_other_submenu_rect(other_menu_hover);
            const char **slabels = get_other_submenu_labels(other_menu_hover);
            SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
            SDL_RenderFillRect(ren, &sr);
            SDL_SetRenderDrawColor(ren, th->accent_yellow.r, th->accent_yellow.g, th->accent_yellow.b, 255);
            SDL_RenderDrawRect(ren, &sr);

            for (int si = 0; si < sub_cnt; si++) {
                SDL_Rect sir = { sr.x + 2, sr.y + 4 + si * item_h, sr.w - 4, item_h };
                if (si == other_menu_sub_hover) {
                    SDL_SetRenderDrawColor(ren, th->list_sel_bg.r, th->list_sel_bg.g, th->list_sel_bg.b, 255);
                    SDL_RenderFillRect(ren, &sir);
                }
                draw_text(ren, font_sm, slabels[si], sir.x + 8, sir.y + 4,
                          (si == other_menu_sub_hover) ? th->accent_yellow : th->text_main);
            }
        }
    }

    /* マウス・タッチ操作方法一覧モーダル (幅自動計算・: 縦揃え) */
    if (mouse_help_open) {
        ui_btns_clear();
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 155);
        SDL_Rect dim = { 0, 0, win_w, win_h };
        SDL_RenderFillRect(ren, &dim);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

        const char *m_title = (ui_lang == LANG_JA)
            ? "マウス・タッチ操作方法一覧"
            : "Mouse & Touch Controls";
        static const char *m_keys_ja[] = {
            "・床をクリック / タップ",
            "・床をダブルクリック / 長押し / 右クリック",
            "・壁をクリック / タップ",
            "・壁をダブルクリック / 長押し / 右クリック",
            "・ワープ設定中に床をクリック",
            "・マップ外をクリック / タップ",
            NULL
        };
        static const char *m_desc_ja[] = {
            ": 踏破色ON・現在地移動 ／ 選択中のパレットを適用",
            ": 床情報を削除（壁は保持）",
            ": 通常壁ON ／ 各種壁OFF ／ 選択中のパレットを適用",
            ": 壁を削除",
            ": ワープ先座標を確定",
            ": その他メニュー（パレット表示など）",
            NULL
        };
        static const char *m_keys_en[] = {
            "- Click / Tap Floor",
            "- Double-click / Hold / Right-click Floor",
            "- Click / Tap Wall",
            "- Double-click / Hold / Right-click Wall",
            "- Click Floor in Warp Mode",
            "- Click / Tap Outside Map",
            NULL
        };
        static const char *m_desc_en[] = {
            ": Visited ON & Move / Apply selected palette",
            ": Delete floor data (keep walls)",
            ": Toggle solid wall / Clear / Apply selected palette",
            ": Delete wall",
            ": Set warp destination",
            ": Open Other Menu (Palettes, etc.)",
            NULL
        };
        const char **mkeys = (ui_lang == LANG_JA) ? m_keys_ja : m_keys_en;
        const char **mdesc = (ui_lang == LANG_JA) ? m_desc_ja : m_desc_en;
        int nlines = 0;
        while (mkeys[nlines] && mdesc[nlines]) nlines++;

        int row_h = line_sm + 4;
        int btn_h = line_sm + 10;
        int col_gap = 10;
        int max_kw = 0, max_dw = 0, title_w = 0;
        if (font_md) TTF_SizeUTF8(font_md, m_title, &title_w, NULL);
        if (font_sm) {
            for (int i = 0; i < nlines; i++) {
                int kw = 0, dw = 0;
                TTF_SizeUTF8(font_sm, mkeys[i], &kw, NULL);
                TTF_SizeUTF8(font_sm, mdesc[i], &dw, NULL);
                if (kw > max_kw) max_kw = kw;
                if (dw > max_dw) max_dw = dw;
            }
        }
        int mw = max_kw + col_gap + max_dw + 36;
        if (mw < title_w + 48) mw = title_w + 48;
        if (mw > win_w - 24) mw = win_w - 24;
        int mh = line_md + nlines * row_h + btn_h + 44;
        if (mh > win_h - 24) mh = win_h - 24;
        int mx = (win_w - mw) / 2;
        int my = (win_h - mh) / 2;

        SDL_Rect mbox = { mx, my, mw, mh };
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &mbox);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &mbox);
        SDL_Rect mbox_in = { mx + 2, my + 2, mw - 4, mh - 4 };
        SDL_RenderDrawRect(ren, &mbox_in);

        draw_text_centered(ren, font_md, m_title, mx, my + 10, mw, line_md, th->accent_yellow);

        int ly = my + 14 + line_md;
        int btn_y = my + mh - btn_h - 12;
        int desc_x = mx + 16 + max_kw + col_gap;
        for (int i = 0; i < nlines; i++) {
            if (ly + row_h > btn_y - 4) break;
            draw_text(ren, font_sm, mkeys[i], mx + 16, ly, th->text_main);
            draw_text(ren, font_sm, mdesc[i], desc_x, ly, th->text_sub);
            ly += row_h;
        }

        int bw = 140;
        if (bw > mw - 32) bw = mw - 32;
        draw_ui_button(ren, (SDL_Rect){ mx + (mw - bw) / 2, btn_y, bw, btn_h },
                       ui_lang == LANG_JA ? "閉じる" : "Close",
                       th->list_sel_bg, th->accent_cyan, th->text_main,
                       UIBTN_MOUSE_HELP_CLOSE, 0);
    }

    draw_floor_palette(ren);
    draw_wall_palette(ren);
    draw_move_pad(ren);

    SDL_RenderPresent(ren);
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
static SDL_Renderer *g_ren = NULL;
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
        floor_palette_open = !floor_palette_open;
        floor_pal_hover = -1;
    } else if (main_idx == OMENU_WALL_PAL) {
        wall_palette_open = !wall_palette_open;
        wall_pal_hover = -1;
    } else if (main_idx == OMENU_MOVE_PAD) {
        move_pad_open = !move_pad_open;
        move_pad_hover = -1;
    } else if (main_idx == OMENU_VIEW) {
        if (sub_idx == 0) {
            view_mode = (view_mode == MODE_OVERVIEW) ? MODE_FIRSTPERSON : MODE_OVERVIEW;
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
                    dispatch_synthetic_key(SDLK_ESCAPE, 0);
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
        } else if (fp_down_mode == FP_DOWN_TURN_BACK) {
            map.dir = (map.dir + 2) % 4;
            step_forward(1);
        } else {
            map.dir = (map.dir + 2) % 4;
        }
    } else if (fpz == FPZ_TURN_L) {
        map.dir = (map.dir + 3) % 4;
    } else if (fpz == FPZ_TURN_R) {
        map.dir = (map.dir + 1) % 4;
    } else if (fpz == FPZ_PLACE_FLOOR) {
        apply_floor_action_at(map.cur_floor, map.cx, map.cy, floor_brush_kind, floor_brush_tile);
        if (!floor_brush_pinned &&
            floor_brush_kind != FBRUSH_VISITED &&
            floor_brush_kind != FBRUSH_MOVE) {
            reset_floor_brush_to_default();
        }
    } else if (fpz == FPZ_PLACE_WALL_F || fpz == FPZ_PLACE_WALL_L || fpz == FPZ_PLACE_WALL_R) {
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
        } else if (ev.type == SDL_MOUSEMOTION) {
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
                update_hover_from_mouse(ev.motion.x, ev.motion.y);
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
                    uint8_t wt = WALL_PAL_ITEMS[wi];
                    if (wt != WALL_SOLID) {
                        set_wall_brush_mode(wt, true);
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
                    FloorPalItem hit = FLOOR_PAL_ITEMS[fi];
                    if (hit.kind != FBRUSH_VISITED) {
                        set_floor_brush_mode(hit.kind, hit.tile, true);
                        needs_redraw = true;
                    }
                    g_running = running;
                    return;
                }
            }
            update_hover_from_mouse(ev.button.x, ev.button.y);
            if (hover_kind == HOVER_CELL && hover_x >= 0 && hover_x < map.size && hover_y >= 0 && hover_y < map.size) {
                clear_floor_only(map.cur_floor, hover_x, hover_y);
                needs_redraw = true;
            } else if (hover_kind == HOVER_WALL && hover_x >= 0 && hover_x < map.size && hover_y >= 0 && hover_y < map.size) {
                if (get_cell_wall(&map.grid[map.cur_floor][hover_y][hover_x], hover_dir) != WALL_NONE) {
                    history_push();
                    set_wall_edge(map.cur_floor, hover_x, hover_y, hover_dir, WALL_NONE);
                    snprintf(status_msg, sizeof(status_msg),
                             ui_lang == LANG_JA ? "壁を削除しました" : "Wall deleted");
                    needs_redraw = true;
                }
            }
            g_running = running;
            return;
        } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
            if (mouse_help_open) {
                mouse_help_open = false;
                needs_redraw = true;
                return;
            }
            if (other_menu_open) {
                handle_other_menu_click(ev.button.x, ev.button.y);
                return;
            }
            if (move_pad_open && !wall_menu_open && !floor_menu_open) {
                SDL_Rect mbox, mtitle, mclose;
                get_move_pad_rect(&mbox, &mtitle, &mclose, NULL);
                if (point_in_rect(ev.button.x, ev.button.y, mclose)) {
                    move_pad_open = false;
                    move_pad_hover = -1;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, mtitle)) {
                    move_pad_dragging = true;
                    move_pad_drag_ox = ev.button.x - move_pad_x;
                    move_pad_drag_oy = ev.button.y - move_pad_y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, mbox)) {
                    int bi = hit_move_pad_btn(ev.button.x, ev.button.y);
                    if (bi >= 0) {
                        execute_move_pad_btn(bi);
                    }
                    g_running = running;
                    return;
                }
            }
            if (wall_palette_open && !wall_menu_open && !floor_menu_open) {
                SDL_Rect wbox, wtitle, wclose;
                get_wall_pal_rect(&wbox, &wtitle, &wclose, NULL, NULL, NULL, NULL);
                if (point_in_rect(ev.button.x, ev.button.y, wclose)) {
                    wall_palette_open = false;
                    wall_pal_hover = -1;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, wtitle)) {
                    wall_pal_dragging = true;
                    wall_pal_drag_ox = ev.button.x - wall_pal_x;
                    wall_pal_drag_oy = ev.button.y - wall_pal_y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, wbox)) {
                    int wi = hit_wall_palette_item(ev.button.x, ev.button.y);
                    if (wi >= 0) {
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
            if (floor_palette_open && !wall_menu_open && !floor_menu_open) {
                SDL_Rect fbox, ftitle, fclose_r;
                get_floor_pal_rect(&fbox, &ftitle, &fclose_r, NULL, NULL, NULL, NULL);
                if (point_in_rect(ev.button.x, ev.button.y, fclose_r)) {
                    floor_palette_open = false;
                    floor_pal_hover = -1;
                    needs_redraw = true;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, ftitle)) {
                    floor_pal_dragging = true;
                    floor_pal_drag_ox = ev.button.x - floor_pal_x;
                    floor_pal_drag_oy = ev.button.y - floor_pal_y;
                    g_running = running;
                    return;
                }
                if (point_in_rect(ev.button.x, ev.button.y, fbox)) {
                    int fi = hit_floor_palette_item(ev.button.x, ev.button.y);
                    if (fi >= 0) {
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
            if (hover_kind == HOVER_NONE && input_mode == INPUT_NONE) {
                int fpz = hit_fp_zone(ev.button.x, ev.button.y);
                if (fpz != FPZ_NONE) {
                    fp_hover_zone = fpz;
                    fp_press_active = true;
                    fp_press_zone = fpz;
                    fp_press_x = ev.button.x;
                    fp_press_y = ev.button.y;
                    g_running = running;
                    return;
                }
                open_other_menu(ev.button.x, ev.button.y);
                return;
            }
            if (hover_kind == HOVER_CELL && input_mode == INPUT_NONE) {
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
            if (floor_pal_dragging || wall_pal_dragging || move_pad_dragging) {
                floor_pal_dragging = false;
                wall_pal_dragging = false;
                move_pad_dragging = false;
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
                    reset_menu_sel = (reset_menu_sel + 4) % 5;
                } else if (k == SDLK_DOWN) {
                    reset_menu_sel = (reset_menu_sel + 1) % 5;
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    if (reset_menu_sel == 0) {
                        input_mode = INPUT_CONFIRM_RESET_CUR_MAP;
                    } else if (reset_menu_sel == 1) {
                        input_mode = INPUT_CONFIRM_RESET_CUR_VISITED;
                    } else if (reset_menu_sel == 2) {
                        input_mode = INPUT_CONFIRM_RESET_MAP;
                    } else if (reset_menu_sel == 3) {
                        input_mode = INPUT_CONFIRM_RESET_VISITED;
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
                if (k == SDLK_UP) {
                    size_menu_sel = (size_menu_sel + 2) % 3;
                } else if (k == SDLK_DOWN) {
                    size_menu_sel = (size_menu_sel + 1) % 3;
                } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
                    const int sizes[3] = { 16, 20, 24 };
                    set_map_size(sizes[size_menu_sel]);
                    input_mode = INPUT_NONE;
                } else if (k == SDLK_ESCAPE) {
                    input_mode = INPUT_NONE;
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
                    if (ctrl && (k == SDLK_c || k == SDLK_x)) {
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
                    if (!shift && !ctrl && k == SDLK_r) {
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
                    if (view_mode == MODE_OVERVIEW && !tp_mode && !warp_select_mode) {
                        clip_mode = CLIP_SELECT;
                        clip_is_cut = (k == SDLK_x);
                        clip_orig_f = map.cur_floor;
                        clip_x1 = map.cx;
                        clip_y1 = map.cy;
                        clip_select_waiting_first = false;
                        clip_dragging = false;
                        snprintf(status_msg, sizeof(status_msg),
                                 ui_lang == LANG_JA ? "%s範囲選択: 矢印で終点移動 / Enter:確定 / Esc:取消"
                                                    : "%s select: Arrows to resize / Enter:OK / Esc:Cancel",
                                 clip_is_cut ? (ui_lang == LANG_JA ? "カット" : "Cut") : (ui_lang == LANG_JA ? "コピー" : "Copy"));
                    }
                } else if (k == SDLK_v) {
                    if (!shift && view_mode == MODE_OVERVIEW && !tp_mode && !warp_select_mode) {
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
                                            : (fp_down_mode == FP_DOWN_TURN_BACK) ? "↓動作: 振り返って後退"
                                                                                  : "↓動作: 後ろを向く（反転）")
                                         : ((fp_down_mode == FP_DOWN_STRAFE_BACK) ? "Down mode: Step Back (keep dir)"
                                            : (fp_down_mode == FP_DOWN_TURN_BACK) ? "Down mode: Turn & Back"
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
                            } else if (fp_down_mode == FP_DOWN_TURN_BACK) {
                                map.dir = (map.dir + 2) % 4;
                                step_forward(1);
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

static void main_loop_step(void) {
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
    TTF_Quit();
    SDL_Quit();
#endif
    return 0;
}
