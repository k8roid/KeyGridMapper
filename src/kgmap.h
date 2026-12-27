#ifndef KGMAP_H
#define KGMAP_H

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
    INPUT_CONFIRM_RESET_LAYOUT,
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
    WALL_INVISIBLE,
    WALL_MAX
};

/* 2タッチ配置待機中の種別 */
enum {
    PENDING_NONE = 0,
    PENDING_DOOR,       /* d -> 矢印 (扉 / 隠し扉循環) */
    PENDING_ONEWAY,     /* o -> 矢印 (一方通行 / 反転) */
    PENDING_GRATE,      /* i -> 矢印 (鉄格子 / 見えない壁循環) */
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

enum {
    FP_DOWN_STRAFE_BACK = 0, /* 前方を向いたまま後退 */
    FP_DOWN_TURN_ONLY   = 1, /* その場で後ろを向く（回転/反転） */
    FP_DOWN_MODE_COUNT  = 2
};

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


/* 共有ステート (定義: src/kgmap.c) */
extern MapData map;
extern TTF_Font *font_xs;
extern TTF_Font *font_sm;
extern TTF_Font *font_md;
extern int loaded_font_base;
extern int ui_lang;
extern int view_mode;
extern bool fp_noclip;
extern bool fp_autovisit;
extern int fp_down_mode;
extern bool tp_mode;
extern bool warp_select_mode;
extern char current_file[512];
extern char status_msg[256];
extern int input_mode;
extern SDL_Rect last_fp_frame0;
extern SDL_Rect last_fp_frame1;
extern int fp_hover_zone;
extern int fp_drag_flash_zone;
extern Uint32 fp_drag_flash_until;
extern bool other_menu_open;
extern bool mouse_help_open;
extern bool wall_menu_open;
extern bool floor_menu_open;
extern const char *DIR_CHARS;
extern const char *DIR_NAMES_JA[4];
extern const char *DIR_NAMES_EN[4];

/* 共有関数プロトタイプ (定義: src/kgmap.c) */
const ThemePalette *cur_theme(void);
int calc_shortest_delta(int from, int to, int sz);
int get_conveyor_dir(uint8_t tile);
bool has_valid_warp_dest(int f, int x, int y);
const TileIconDef *get_tile_icon(uint8_t tile);
uint8_t sample_icon_pixel(const TileIconDef *icon, int spr_n, int rot, int r, int c);
void draw_tile_sprite_direct(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile);
void extract_display_name(const char *filepath, char *out, size_t out_sz);
void get_save_dir(char *out_dir, size_t out_sz);
uint8_t get_cell_wall(const Cell *c, int abs_dir);
TTF_Font *get_shrunk_font_cached(int ptsize);
void draw_text(SDL_Renderer *ren, TTF_Font *f, const char *str, int x, int y, SDL_Color col);
void draw_text_centered(SDL_Renderer *ren, TTF_Font *f, const char *str,
                        int bx, int by, int bw, int bh, SDL_Color col);
void draw_arrow_triangle(SDL_Renderer *ren, int mx, int my, char dir, int sz);
void draw_wall_segment(SDL_Renderer *ren, int x1, int y1, int x2, int y2, uint8_t type, bool horiz, int cell_px);
void draw_move_pad_icon(SDL_Renderer *ren, int id, SDL_Rect r, SDL_Color col);

#ifdef __EMSCRIPTEN__
void web_trigger_binary_export(const char *path_ptr, const char *filename_ptr, const char *mime_ptr);
#endif

/* 分割モジュール公開関数 */
void render_first_person_view(SDL_Renderer *ren, int vx, int vy, int vw, int vh);
void export_floor_png(void);


/* io_file.c 用 共有ステート・構造体 */
#ifndef MAX_DUNGEONS
#define MAX_DUNGEONS 20
#endif
extern bool map_dirty;
extern bool needs_redraw;
extern int ui_theme;
extern bool fp_show_help;
extern char input_buf[256];
extern char composition_buf[MEMO_LEN];
extern char rename_src_path[512];
extern char rename_src_disp[128];
extern FileListItem file_list[MAX_FILE_LIST];
extern int file_list_count;
extern int file_list_sel;
typedef struct {
    char name[DUNGEON_NAME_LEN];
    int size;
    int cur_floor;
} DungeonHeader;

extern DungeonHeader dungeon_headers[MAX_DUNGEONS];
extern int dungeon_count;
extern int active_dungeon_idx;

#ifdef __EMSCRIPTEN__
extern bool g_exiting_web;
extern bool web_ime_active;
extern bool header_adjust_mode;
extern int header_top_pad;
void save_web_prefs(void);
void load_web_last_file(void);
void load_web_prefs(void);
void web_open_text_input(const char *label, const char *initial);
#else
extern char custom_save_dir[512];
extern char last_used_file[512];
void save_dir_config(void);
void load_dir_config(void);
void record_last_used_file(const char *filepath);
bool is_valid_directory(const char *path);
void expand_dir_path(const char *raw, char *out, size_t out_sz);
#endif
void save_layout_config(void);
void load_layout_config(void);

/* kgmap.c -> io_file.c */
void init_map(int size);
void mark_clean(void);
void history_clear(void);
void history_push(void);

/* io_file.c 公開関数 */
void normalize_filepath(const char *raw_name, char *out, size_t out_sz);
void scan_saved_files(void);
void reset_dungeon_headers_single(void);
void sync_active_dungeon_header(void);
int scan_file_dungeon_headers(const char *filename, DungeonHeader *out_hdrs, int max_hdrs, int *out_active);
bool load_single_dungeon_from_file(const char *filename, int target_idx, MapData *out_map);
bool rewrite_multi_dungeon_file(const char *src_filename, const char *dst_filename,
                                int new_count, const int *order_map, int new_active_idx,
                                int override_slot, const MapData *override_data);
void save_map(const char *filename);
void load_map(const char *filename);
void perform_file_rename(const char *new_raw);


/* ui_widgets.c 用 定数・enum・共有ステート */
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

enum {
    OMENU_UNDO = 0,
    OMENU_REDO,
    OMENU_FLOOR_PAL,
    OMENU_DETACH_2D,
    OMENU_DETACH_3D,
    OMENU_DETACH_INFO,
    OMENU_HEADUP,
    OMENU_MOVE_PAD,
    OMENU_VIEW,
    OMENU_FLOOR,
    OMENU_EDIT,
    OMENU_FILE,
    OMENU_MOUSE_HELP,
    OMENU_COUNT
};

typedef struct {
    SDL_Rect rect;
    int action;
    int arg;
} UiBtn;

enum {
    FBRUSH_VISITED = 0,
    FBRUSH_CLEAR,
    FBRUSH_CLEAR_ALL,
    FBRUSH_CLEAR_VISITED,
    FBRUSH_MEMO,
    FBRUSH_MOVE,
    FBRUSH_TILE
};

typedef struct {
    int kind;
    uint8_t tile;
} FloorPalItem;

extern UiBtn ui_btns[MAX_UI_BTNS];
extern int ui_btn_count;
extern const FloorPalItem FLOOR_PAL_ITEMS[];
#define FLOOR_PAL_COUNT 23
extern const uint8_t WALL_PAL_ITEMS[];
#define WALL_PAL_COUNT 10

extern SDL_Renderer *g_ren;
extern bool clip_select_waiting_first;
extern bool clip_dragging;
extern Uint32 last_load_click_tick;
extern int last_load_click_idx;
extern int other_menu_hover;
extern int other_menu_sub_hover;
extern bool floor_palette_open;
extern int floor_pal_x, floor_pal_y;
extern int floor_pal_hover;
extern bool floor_pal_dragging;
extern int floor_pal_drag_ox, floor_pal_drag_oy;
extern bool wall_palette_open;
extern bool floor_pal_ghost;
extern bool info_float_ghost;
extern bool wall_pal_ghost;
extern bool move_pad_ghost;
void set_all_pal_ghost(bool v);
bool is_point_over_floor_pal_box(int mx, int my);
bool is_point_over_floor_pal_icons(int mx, int my);
bool is_point_over_wall_pal_box(int mx, int my);
bool is_point_over_wall_pal_icons(int mx, int my);
bool is_point_over_move_pad_box(int mx, int my);
bool is_point_over_move_pad_icons(int mx, int my);

extern int wall_pal_x, wall_pal_y;
extern int wall_pal_hover;
extern bool wall_pal_dragging;
extern int wall_pal_drag_ox, wall_pal_drag_oy;
extern bool move_pad_open;
extern int move_pad_x, move_pad_y;
extern int move_pad_hover;
extern bool move_pad_dragging;
extern int move_pad_drag_ox, move_pad_drag_oy;
extern int move_pad_btn_sz;
extern bool move_pad_resizing;
extern SDL_Rect move_pad_resize_rect;
extern SDL_Rect move_pad_resize_l_rect;
extern bool move_pad_resizing_left;
extern int move_pad_resize_ox, move_pad_resize_oy;
extern int floor_brush_kind;
extern uint8_t floor_brush_tile;
extern bool floor_brush_pinned;
extern bool wall_brush_pinned;
extern uint8_t wall_brush_type;

/* kgmap.c -> ui_widgets.c */
const char *get_floor_brush_label(int kind, uint8_t tile);
const char *get_wall_brush_label(uint8_t wtype);
void draw_tile_sprite(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile);
void draw_equilateral_triangle(SDL_Renderer *ren, int mx, int my, char dir, int r);

/* ui_widgets.c 公開関数 */
void ui_btns_clear(void);
void ui_btn_add(SDL_Rect r, int action, int arg);
void draw_ui_button(SDL_Renderer *ren, SDL_Rect r, const char *label,
                    SDL_Color bg, SDL_Color border, SDL_Color txt,
                    int action, int arg);
int get_other_sub_count(int main_idx);
const char **get_other_menu_labels(void);
const char **get_other_submenu_labels(int main_idx);
SDL_Rect get_other_menu_rect(void);
SDL_Rect get_other_submenu_rect(int main_idx);
void open_other_menu(int px, int py);
void close_other_menu(void);
void update_other_menu_hover(int mx, int my);
void get_floor_pal_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close,
                        int *out_cell, int *out_cols, int *out_gx, int *out_gy);
void get_wall_pal_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close,
                       int *out_cell, int *out_cols, int *out_gx, int *out_gy);
bool point_in_rect(int px, int py, SDL_Rect r);
int hit_floor_palette_item(int mx, int my);
int hit_wall_palette_item(int mx, int my);
void draw_floor_palette(SDL_Renderer *ren);
void draw_wall_palette(SDL_Renderer *ren);
void get_move_pad_rect(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect out_btns[MPAD_COUNT]);
int hit_move_pad_btn(int mx, int my);
void toggle_autovisit_and_sync_brush(void);
void execute_move_pad_btn(int id);
void draw_move_pad(SDL_Renderer *ren);


/* render_common.c 公開関数 */
void clear_tile_tex_cache(void);
void draw_tile_sprite_alpha(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile, Uint8 alpha);
void update_fonts_for_size(int win_w, int win_h, bool portrait);
void free_shrunk_font_cache(void);
void draw_help_lines(SDL_Renderer *ren, const char **help, int sx, int *sy_ptr,
                     int help_bottom_limit, int panel_w, int line_sm,
                     SDL_Color hdr_col, SDL_Color key_col, SDL_Color desc_col);
void draw_warp_link_2d(SDL_Renderer *ren, int ox, int oy, int cell_px,
                       int src_x, int src_y, int dst_x, int dst_y);


/* render_main.c 用 共有プロトタイプ */
void render(SDL_Renderer *ren);


/* render_main.c 用 enum・共有ステート・関数宣言 */
enum { CLIP_NONE = 0, CLIP_SELECT = 1, CLIP_PASTE = 2 };

enum { HOVER_NONE = 0, HOVER_CELL = 1, HOVER_WALL = 2 };

enum {
    WMENU_DOOR = 0,
    WMENU_LOCKED,
    WMENU_SECRET,
    WMENU_GRATE,
    WMENU_BARRED,
    WMENU_ONEWAY,
    WMENU_COUNT
};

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


extern int fullscreen_stage;
extern int last_grid_ox, last_grid_oy, last_grid_cell_px;
extern int last_hu_grid_ox, last_hu_grid_oy, last_hu_grid_cell_px;
extern SDL_Rect last_fp_rect;
extern bool last_fp_visible;
extern int clip_mode;
extern bool clip_is_cut;
extern int clip_x1, clip_y1;
extern int clip_rot;
extern int warp_orig_x, warp_orig_y;
extern int tp_orig_f, tp_orig_x, tp_orig_y;
extern int hover_kind;
extern int hover_x, hover_y;
extern int hover_dir;
extern int pending_wall;
extern int confirm_warp_x, confirm_warp_y;
extern int confirm_del_dungeon_idx;
extern char confirm_del_file_disp[128];
extern int dmenu_stage;
extern int dmenu_sel;
extern int dmenu_reorder_step;
extern bool dmenu_reorder_used[MAX_DUNGEONS];
extern int reset_menu_sel;
extern int size_menu_sel;
extern int wall_menu_dir;
extern int wall_menu_hover;
extern int wall_menu_sub_hover;
extern int floor_menu_hover;
extern int floor_menu_sub_hover;

extern const char *PENDING_NAMES_EN[];
extern const char *PENDING_NAMES_JA[];
extern const char *TILE_NAMES_EN[];
extern const char *TILE_NAMES_JA[];

int wrap_coord(int v, int sz);
void get_clip_rotated_dims(int *rw, int *rh);
void get_clip_rotated_cell(int rdx, int rdy, Cell *out_c, WarpDest *out_w);
SDL_Rect get_wall_menu_rect(void);
SDL_Rect get_wall_submenu_rect(int main_idx);
SDL_Rect get_floor_menu_rect(void);
SDL_Rect get_floor_submenu_rect(int main_idx);
int get_floor_sub_count(int main_idx);


/* パレット拡大縮小 & 2D/3D 別ウィンドウ化 */
extern float floor_pal_scale;
extern float wall_pal_scale;
extern int floor_pal_w, floor_pal_h;
extern int wall_pal_w, wall_pal_h;
extern bool floor_pal_resizing;
extern bool wall_pal_resizing;
extern int pal_resize_start_x, pal_resize_start_y;
extern float pal_resize_start_scale;
extern SDL_Rect floor_pal_resize_rect;
extern SDL_Rect wall_pal_resize_rect;
extern SDL_Rect floor_pal_resize_l_rect;
extern SDL_Rect wall_pal_resize_l_rect;
extern bool floor_pal_resizing_left;
extern bool wall_pal_resizing_left;
extern SDL_Rect floor_pal_cfg_rect;
extern SDL_Rect wall_pal_cfg_rect;
extern SDL_Rect floor_pal_ok_rect;
extern SDL_Rect wall_pal_ok_rect;
extern uint32_t floor_pal_mask_backup;
extern uint32_t wall_pal_mask_backup;
extern bool floor_pal_edit_mode;
extern bool wall_pal_edit_mode;
extern uint32_t floor_pal_hidden_mask;
extern uint32_t wall_pal_hidden_mask;
void save_pal_visibility_cfg(void);
void load_pal_visibility_cfg(void);

/* アプリ内フローティング窓 (2Dマップ / 3Dビュー) */
extern bool map2d_float_open;
extern int map2d_float_x, map2d_float_y, map2d_float_w, map2d_float_h;
extern bool map2d_float_dragging, map2d_float_resizing;
extern int map2d_float_drag_ox, map2d_float_drag_oy;
extern SDL_Rect map2d_float_resize_rect;
extern SDL_Rect map2d_float_resize_l_rect;
extern bool map2d_float_resizing_left;

extern bool view3d_float_open;
extern int view3d_float_x, view3d_float_y, view3d_float_w, view3d_float_h;
extern bool view3d_float_dragging, view3d_float_resizing;
extern int view3d_float_drag_ox, view3d_float_drag_oy;
extern SDL_Rect view3d_float_resize_rect;
extern SDL_Rect view3d_float_resize_l_rect;
extern bool view3d_float_resizing_left;

void get_map2d_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body);
void get_view3d_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body);
void draw_floating_3d_window(SDL_Renderer *ren);
void draw_2d_map_grid_ex(SDL_Renderer *ren, int area_x, int area_y, int area_w, int area_h, bool use_hu);
void draw_2d_map_grid(SDL_Renderer *ren, int area_x, int area_y, int area_w, int area_h);
void draw_floating_2d_window(SDL_Renderer *ren);
extern bool headup_float_open;
extern bool headup_float_dragging, headup_float_resizing, headup_float_resizing_left;
extern int headup_float_x, headup_float_y, headup_float_w, headup_float_h;
extern int headup_float_drag_ox, headup_float_drag_oy;
extern SDL_Rect headup_float_resize_rect, headup_float_resize_l_rect;
void get_headup_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body);
void draw_floating_headup_window(SDL_Renderer *ren);
extern bool info_float_open;
extern bool info_float_dragging, info_float_resizing, info_float_resizing_left;
extern int info_float_x, info_float_y, info_float_w, info_float_h;
extern int info_float_drag_ox, info_float_drag_oy;
extern SDL_Rect info_float_resize_rect, info_float_resize_l_rect;
void get_info_float_rects(SDL_Rect *out_box, SDL_Rect *out_title, SDL_Rect *out_close, SDL_Rect *out_body);
void draw_floating_info_window(SDL_Renderer *ren);
int draw_info_panel_contents(SDL_Renderer *ren, int sx, int sy, int panel_w, int panel_bottom);
extern uint32_t info_panel_hidden_mask;
extern bool info_menu_open;
extern int info_menu_x, info_menu_y, info_menu_hover;
#define INFO_MENU_COUNT 5
SDL_Rect get_info_menu_rect(void);
void draw_info_menu(SDL_Renderer *ren);

enum {
    FWIN_2D = 0,
    FWIN_3D,
    FWIN_FLOOR_PAL,
    FWIN_WALL_PAL,
    FWIN_MOVE_PAD,
    FWIN_HEADUP,
    FWIN_INFO,
    FWIN_COUNT
};
extern int float_z_order[FWIN_COUNT];
void bring_float_to_front(int id);
void ensure_float_visible_on_open(int id);

#endif /* KGMAP_H */

/* ヘッドアップモード (進行方向を上にする2D表示) */
extern bool map2d_headup;
extern int headup_view_size;
extern int size_menu_stage;
#define HEADUP_VIEW_SIZE (headup_view_size)
#define HEADUP_HALF ((headup_view_size) / 2)

/* 9x9 ヘッドアップ: 画面相対 (sx, sy: 0..8, 中心=4,4) -> マップ絶対 (gx, gy) */
static inline void headup9_screen_to_map(int sx, int sy, int cx, int cy, int dir, int *gx, int *gy) {
    int right = sx - HEADUP_HALF;
    int fwd   = HEADUP_HALF - sy;
    if (dir == DIR_N)      { *gx = cx + right; *gy = cy + fwd; }
    else if (dir == DIR_E) { *gx = cx + fwd;   *gy = cy - right; }
    else if (dir == DIR_S) { *gx = cx - right; *gy = cy - fwd; }
    else /* DIR_W */       { *gx = cx - fwd;   *gy = cy + right; }
}

/* 9x9 ヘッドアップ: マップ絶対 (gx, gy) -> 画面相対 (sx, sy: 0..8) */
static inline void headup9_map_to_screen(int gx, int gy, int cx, int cy, int dir, int *sx, int *sy) {
    int dx = gx - cx;
    int dy = gy - cy;
    int right = 0, fwd = 0;
    if (dir == DIR_N)      { right = dx;  fwd = dy; }
    else if (dir == DIR_E) { right = -dy; fwd = dx; }
    else if (dir == DIR_S) { right = -dx; fwd = -dy; }
    else /* DIR_W */       { right = dy;  fwd = -dx; }
    *sx = HEADUP_HALF + right;
    *sy = HEADUP_HALF - fwd;
}

static inline void headup_map_to_screen(int gx, int gy, int sz, int dir, int *sx, int *sy) {
    (void)sz;
    if (!map2d_headup || dir == DIR_N) { *sx = gx; *sy = sz - 1 - gy; return; }
    if (dir == DIR_E) { *sx = sz - 1 - gy; *sy = sz - 1 - gx; return; }
    if (dir == DIR_S) { *sx = sz - 1 - gx; *sy = gy; return; }
    /* DIR_W */       { *sx = gy; *sy = gx; return; }
}
static inline void headup_screen_to_map(int sx, int sy, int sz, int dir, int *gx, int *gy) {
    (void)sz;
    if (!map2d_headup || dir == DIR_N) { *gx = sx; *gy = sz - 1 - sy; return; }
    if (dir == DIR_E) { *gx = sz - 1 - sy; *gy = sz - 1 - sx; return; }
    if (dir == DIR_S) { *gx = sz - 1 - sx; *gy = sy; return; }
    /* DIR_W */       { *gx = sy; *gy = sx; return; }
}
static inline int headup_dir_to_screen(int world_dir, int facing_dir) {
    if (!map2d_headup) return world_dir;
    return (world_dir - facing_dir + 4) & 3;
}
static inline int headup_screen_to_dir(int screen_dir, int facing_dir) {
    if (!map2d_headup) return screen_dir;
    return (screen_dir + facing_dir) & 3;
}
