#include "kgmap.h"
extern bool tile_rot_suppressed;

/* ヘッドアップモード用 移動・転回アニメーション状態 */
static int anim_prev_cx = -1, anim_prev_cy = -1, anim_prev_dir = -1, anim_prev_f = -1;
static bool anim_prev_headup = false;
static Uint32 anim_start_ms = 0;
static const Uint32 HEADUP_ANIM_MS = 160;
static float anim_off_sx = 0.0f, anim_off_sy = 0.0f;
static float anim_rot_deg = 0.0f;
static bool headup_anim_active = false;
static SDL_Texture *headup_anim_tex = NULL;
static int headup_anim_tex_sz = 0;

static float headup_ease_out(float t) {
    float u = 1.0f - t;
    return 1.0f - u * u * u;
}

void draw_2d_map_grid_ex(SDL_Renderer *ren, int area_x, int area_y, int area_w, int area_h, bool use_hu) {
    tile_rot_suppressed = !use_hu;
    const ThemePalette *th = cur_theme();
    int sz = map.size;
    int disp_sz = use_hu ? HEADUP_VIEW_SIZE : sz;
    int f = map.cur_floor;
    Cell *cur_c = &map.grid[f][map.cy][map.cx];
    int lbl_off = (loaded_font_base > 0) ? loaded_font_base : 14;
    int left_pad = lbl_off + 8;
    int top_pad = 4;
    int bottom_pad = lbl_off + 10;
    int right_pad = 4;
    int max_w = area_w - left_pad - right_pad;
    int max_h = area_h - top_pad - bottom_pad;
    int avail = (max_h < max_w) ? max_h : max_w;
    int cell_px = (disp_sz > 0) ? (avail / disp_sz) : 12;
    if (cell_px < 8) cell_px = 8;
    int grid_px = cell_px * disp_sz;
    int ox = area_x + left_pad + (max_w - grid_px) / 2;
    int oy = area_y + top_pad + (max_h - grid_px) / 2;
    if (use_hu) {
        last_hu_grid_ox = ox;
        last_hu_grid_oy = oy;
        last_hu_grid_cell_px = cell_px;
    } else {
        last_grid_ox = ox;
        last_grid_oy = oy;
        last_grid_cell_px = cell_px;
    }

    /* ヘッドアップ移動・転回アニメーションのトリガー判定 */
    float cur_off_x = 0.0f, cur_off_y = 0.0f, cur_rot = 0.0f;
    if (use_hu) {
        if (anim_prev_headup && anim_prev_f == f && anim_prev_cx >= 0) {
            int ddx = map.cx - anim_prev_cx;
            int ddy = map.cy - anim_prev_cy;
            /* トーラス最短差分 */
            if (ddx > sz / 2) ddx -= sz;
            if (ddx < -sz / 2) ddx += sz;
            if (ddy > sz / 2) ddy -= sz;
            if (ddy < -sz / 2) ddy += sz;

            int ddir = ((int)map.dir - anim_prev_dir + 4) & 3;
            if (ddir == 3) ddir = -1; /* 左90度 */

            if (ddx != 0 || ddy != 0 || ddir != 0) {
                /* ワールド移動量を現在の画面向き(map.dir)のスクリーン移動量に変換 */
                float sdx = 0.0f, sdy = 0.0f;
                if (map.dir == DIR_N)      { sdx = (float)ddx;  sdy = (float)-ddy; }
                else if (map.dir == DIR_E) { sdx = (float)-ddy; sdy = (float)-ddx; }
                else if (map.dir == DIR_S) { sdx = (float)-ddx; sdy = (float)ddy;  }
                else if (map.dir == DIR_W) { sdx = (float)ddy;  sdy = (float)ddx;  }

                /* 新しい位置に瞬時に切り替わった分だけ逆方向にオフセットを掛けて補間する */
                anim_off_sx = sdx * (float)cell_px;
                anim_off_sy = sdy * (float)cell_px;
                anim_rot_deg = (float)(ddir * 90);
                anim_start_ms = SDL_GetTicks();
                headup_anim_active = true;
            }
        }
        anim_prev_cx = map.cx;
        anim_prev_cy = map.cy;
        anim_prev_dir = (int)map.dir;
        anim_prev_f = f;
        anim_prev_headup = true;

        if (headup_anim_active) {
            Uint32 elapsed = SDL_GetTicks() - anim_start_ms;
            if (elapsed >= HEADUP_ANIM_MS) {
                headup_anim_active = false;
                cur_off_x = cur_off_y = cur_rot = 0.0f;
            } else {
                float t = headup_ease_out((float)elapsed / (float)HEADUP_ANIM_MS);
                float rem = 1.0f - t;
                cur_off_x = anim_off_sx * rem;
                cur_off_y = anim_off_sy * rem;
                cur_rot = anim_rot_deg * rem;
                needs_redraw = true;
            }
        }
    }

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
    for (int i = 0; i < disp_sz; i++) {
        /* 横軸 (画面X = i の列) */
        int gx_lbl = i, gy_dummy = 0;
        if (use_hu) {
            headup9_screen_to_map(i, HEADUP_HALF, map.cx, map.cy, map.dir, &gx_lbl, &gy_dummy);
        }
        int x_val = (use_hu && (map.dir == DIR_E || map.dir == DIR_W)) ? gy_dummy : gx_lbl;
        x_val = wrap_coord(x_val, sz);
        int x_hi  = (use_hu && (map.dir == DIR_E || map.dir == DIR_W)) ? (x_val == map.cy) : (x_val == map.cx);
        snprintf(num, sizeof(num), "%02d", x_val);
        int tx = ox + i * cell_px;
        {
            int tw = 0, th_px = 0;
            if (ax_font && TTF_SizeUTF8(ax_font, num, &tw, &th_px) == 0) {
                int dx = tx + (cell_px - tw) / 2;
                int dy = oy + grid_px + 2 + (lbl_off - th_px) / 2;
                draw_text(ren, ax_font, num, dx, dy, x_hi ? axis_hi : th->text_dim);
            }
        }

        /* 縦軸 (画面Y = sz - 1 - i の行) */
        int gx_dummy = 0, gy_lbl = i;
        if (use_hu) {
            headup9_screen_to_map(HEADUP_HALF, disp_sz - 1 - i, map.cx, map.cy, map.dir, &gx_dummy, &gy_lbl);
        }
        int y_val = (use_hu && (map.dir == DIR_E || map.dir == DIR_W)) ? gx_dummy : gy_lbl;
        y_val = wrap_coord(y_val, sz);
        int y_hi  = (use_hu && (map.dir == DIR_E || map.dir == DIR_W)) ? (y_val == map.cx) : (y_val == map.cy);
        snprintf(num, sizeof(num), "%02d", y_val);
        int ty = oy + (disp_sz - 1 - i) * cell_px;
        {
            int tw = 0, th_px = 0;
            if (ax_font && TTF_SizeUTF8(ax_font, num, &tw, &th_px) == 0) {
                int dy = ty + (cell_px - th_px) / 2;
                int dx = ox - tw - 6;
                draw_text(ren, ax_font, num, dx, dy, y_hi ? axis_hi : th->text_dim);
            }
        }
    }

    /* グリッド描画 (アニメーション中はオフスクリーンへ描画して回転・移動) */
    SDL_Texture *prev_target = NULL;
    int real_ox = ox, real_oy = oy;
    bool use_anim_tex = (use_hu && headup_anim_active && ren == g_ren);
    if (use_anim_tex) {
        if (!headup_anim_tex || headup_anim_tex_sz != grid_px) {
            if (headup_anim_tex) SDL_DestroyTexture(headup_anim_tex);
            headup_anim_tex = SDL_CreateTexture(
                ren, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, grid_px, grid_px
            );
            headup_anim_tex_sz = grid_px;
            if (headup_anim_tex) {
                SDL_SetTextureBlendMode(headup_anim_tex, SDL_BLENDMODE_BLEND);
            }
        }
        if (headup_anim_tex) {
            prev_target = SDL_GetRenderTarget(ren);
            SDL_SetRenderTarget(ren, headup_anim_tex);
            SDL_SetRenderDrawColor(ren, th->bg.r, th->bg.g, th->bg.b, 255);
            SDL_RenderClear(ren);
            ox = 0;
            oy = 0;
        } else {
            use_anim_tex = false;
        }
    }
    for (int sy = 0; sy < disp_sz; sy++) {
        for (int sx = 0; sx < disp_sz; sx++) {
            int x = sx, y = sz - 1 - sy;
            if (use_hu) {
                headup9_screen_to_map(sx, sy, map.cx, map.cy, map.dir, &x, &y);
                x = wrap_coord(x, sz);
                y = wrap_coord(y, sz);
            }
            int px = ox + sx * cell_px;
            int py = oy + sy * cell_px;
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

            int wn_dir = use_hu ? headup_screen_to_dir(DIR_N, map.dir) : DIR_N;
            int we_dir = use_hu ? headup_screen_to_dir(DIR_E, map.dir) : DIR_E;
            int ws_dir = use_hu ? headup_screen_to_dir(DIR_S, map.dir) : DIR_S;
            int ww_dir = use_hu ? headup_screen_to_dir(DIR_W, map.dir) : DIR_W;
            int w_n = (wn_dir == DIR_N) ? c->n : (wn_dir == DIR_E) ? c->e : (wn_dir == DIR_S) ? c->s : c->w;
            int w_e = (we_dir == DIR_N) ? c->n : (we_dir == DIR_E) ? c->e : (we_dir == DIR_S) ? c->s : c->w;
            int w_s = (ws_dir == DIR_N) ? c->n : (ws_dir == DIR_E) ? c->e : (ws_dir == DIR_S) ? c->s : c->w;
            int w_w = (ww_dir == DIR_N) ? c->n : (ww_dir == DIR_E) ? c->e : (ww_dir == DIR_S) ? c->s : c->w;
            draw_wall_segment(ren, px, py, px + cell_px, py, w_n, true, cell_px);
            draw_wall_segment(ren, px, py + cell_px, px + cell_px, py + cell_px, w_s, true, cell_px);
            draw_wall_segment(ren, px, py, px, py + cell_px, w_w, false, cell_px);
            draw_wall_segment(ren, px + cell_px, py, px + cell_px, py + cell_px, w_e, false, cell_px);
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
    if (!use_hu && clip_mode == CLIP_SELECT && !clip_select_waiting_first) {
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
    } else if (!use_hu && clip_mode == CLIP_PASTE) {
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
        int hsx = hover_x, hsy = sz - 1 - hover_y;
        if (use_hu) {
            int dx = hover_x - map.cx;
            int dy = hover_y - map.cy;
            if (dx > sz / 2) dx -= sz;
            if (dx < -sz / 2) dx += sz;
            if (dy > sz / 2) dy -= sz;
            if (dy < -sz / 2) dy += sz;
            int rx = 0, ry = 0;
            if (map.dir == DIR_N)      { rx = dx;  ry = -dy; }
            else if (map.dir == DIR_E) { rx = -dy; ry = -dx; }
            else if (map.dir == DIR_S) { rx = -dx; ry = dy;  }
            else if (map.dir == DIR_W) { rx = dy;  ry = dx;  }
            hsx = HEADUP_HALF + rx;
            hsy = HEADUP_HALF + ry;
        }
        if (hsx < 0 || hsx >= disp_sz || hsy < 0 || hsy >= disp_sz) {
            /* 画面外ならホバー描画をスキップ */
        } else {
        int hpx = ox + hsx * cell_px;
        int hpy = oy + hsy * cell_px;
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
            int draw_dir = use_hu ? ((hover_dir - map.dir + 4) & 3) : hover_dir;
            SDL_Rect wr = { 0, 0, 0, 0 };
            if (draw_dir == DIR_N)      wr = (SDL_Rect){ hpx, hpy - half_t, cell_px, thick };
            else if (draw_dir == DIR_S) wr = (SDL_Rect){ hpx, hpy + cell_px - half_t, cell_px, thick };
            else if (draw_dir == DIR_W) wr = (SDL_Rect){ hpx - half_t, hpy, thick, cell_px };
            else                        wr = (SDL_Rect){ hpx + cell_px - half_t, hpy, thick, cell_px };
            SDL_RenderFillRect(ren, &wr);
        }
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
    }

        }
    if (use_anim_tex && headup_anim_tex) {
        SDL_SetRenderTarget(ren, prev_target);
        ox = real_ox;
        oy = real_oy;
        SDL_Rect clip_r = { ox, oy, grid_px, grid_px };
        SDL_RenderSetClipRect(ren, &clip_r);
        SDL_Rect dst_r = {
            ox + (int)cur_off_x,
            oy + (int)cur_off_y,
            grid_px,
            grid_px
        };
        SDL_RenderCopyEx(ren, headup_anim_tex, NULL, &dst_r, (double)cur_rot, NULL, SDL_FLIP_NONE);
        SDL_RenderSetClipRect(ren, NULL);
    }

    /* カーソル描画 */
    int cur_scx = map.cx, cur_scy = sz - 1 - map.cy;
    if (use_hu) {
        cur_scx = HEADUP_HALF;
        cur_scy = HEADUP_HALF;
    }
    int cur_px = ox + cur_scx * cell_px;
    int cur_py = oy + cur_scy * cell_px;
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
    } else if (use_hu || (view_mode == MODE_OVERVIEW && !fp_show_help)) {
        SDL_Color cc = (pending_wall != PENDING_NONE) ? th->accent_orange : th->accent_green;
        SDL_SetRenderDrawColor(ren, cc.r, cc.g, cc.b, 255);
        SDL_Rect cur_r1 = {cur_px + 2, cur_py + 2, cell_px - 4, cell_px - 4};
        SDL_Rect cur_r2 = {cur_px + 3, cur_py + 3, cell_px - 6, cell_px - 6};
        SDL_RenderDrawRect(ren, &cur_r1);
        SDL_RenderDrawRect(ren, &cur_r2);

        int mcx = cur_px + cell_px / 2;
        int mcy = cur_py + cell_px / 2;
        if (use_hu) {
            /* ヘッドアップ専用: 上向きシェブロン(二重線)＋中央ドット */
            int r = cell_px / 3;
            if (r < 6) r = 6;
            SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
            SDL_RenderDrawLine(ren, mcx, mcy - r, mcx - r, mcy + r / 2);
            SDL_RenderDrawLine(ren, mcx, mcy - r, mcx + r, mcy + r / 2);
            SDL_RenderDrawLine(ren, mcx, mcy - r + 1, mcx - r, mcy + r / 2 + 1);
            SDL_RenderDrawLine(ren, mcx, mcy - r + 1, mcx + r, mcy + r / 2 + 1);
            SDL_RenderDrawLine(ren, mcx - r, mcy + r / 2, mcx, mcy + r / 6);
            SDL_RenderDrawLine(ren, mcx + r, mcy + r / 2, mcx, mcy + r / 6);
            SDL_Rect core = { mcx - 2, mcy - 1, 4, 4 };
            SDL_SetRenderDrawColor(ren, th->accent_green.r, th->accent_green.g, th->accent_green.b, 255);
            SDL_RenderFillRect(ren, &core);
        } else {
            int eq_r = cell_px / 4;
            if (eq_r < 3) eq_r = 3;
            char arrow_c = 'U';
            if (map.dir == DIR_E) arrow_c = 'R';
            else if (map.dir == DIR_S) arrow_c = 'D';
            else if (map.dir == DIR_W) arrow_c = 'L';
            draw_equilateral_triangle(ren, mcx, mcy, arrow_c, eq_r);
        }
    } else {
        SDL_SetRenderDrawColor(ren, th->accent_orange.r, th->accent_orange.g, th->accent_orange.b, 255);
        SDL_Rect cur_r1 = {cur_px + 2, cur_py + 2, cell_px - 4, cell_px - 4};
        SDL_RenderDrawRect(ren, &cur_r1);

        int mcx = cur_px + cell_px / 2;
        int mcy = cur_py + cell_px / 2;
        int p_sz = cell_px / 3;
        if (p_sz < 4) p_sz = 4;
        char arrow_c = 'U';
        if (!use_hu) {
            if (map.dir == DIR_E) arrow_c = 'R';
            else if (map.dir == DIR_S) arrow_c = 'D';
            else if (map.dir == DIR_W) arrow_c = 'L';
        }
        SDL_SetRenderDrawColor(ren, th->accent_green.r, th->accent_green.g, th->accent_green.b, 255);
        draw_arrow_triangle(ren, mcx, mcy, arrow_c, p_sz);
    }

    /* 情報・操作パネル (横長:右側 / 縦長全画面:下部) */

}

int draw_info_panel_contents(SDL_Renderer *ren, int sx, int sy, int panel_w, int panel_bottom) {
    const ThemePalette *th = cur_theme();
    int win_h = panel_bottom;
    bool portrait = false;
    int sz = map.size;
    int f = map.cur_floor;
    Cell *cur_c = &map.grid[f][map.cy][map.cx];
    uint32_t mask = info_float_open ? info_panel_hidden_mask : 0;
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

    if (!portrait && ((mask & (1u << 0)) == 0)) {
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
        if ((mask & (1u << 1)) == 0) draw_text(ren, font_md, line, sx, sy, pos_col);
        sy += line_md;
    } else if ((mask & (1u << 1)) == 0) {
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

    if ((mask & (1u << 2)) == 0) {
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
    }

    if ((mask & (1u << 3)) == 0) {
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
            ? "計測中: 矢印 / PgUp,PgDn,< >,ホイール で移動 (編集ロック中)"
            : "TP Mode: Arrows / PgUp,PgDn,< >,Wheel to move (Edit locked)";
        draw_text(ren, font_sm, tp_hint, sx, sy, th->accent_cyan);
    } else if (pending_wall != PENDING_NONE) {
        if (ui_lang == LANG_JA) {
            snprintf(line, sizeof(line), "配置待機: %s -> 矢印キー", PENDING_NAMES_JA[pending_wall]);
        } else {
            snprintf(line, sizeof(line), "Pending: %s -> Arrow", PENDING_NAMES_EN[pending_wall]);
        }
        draw_text(ren, font_sm, line, sx, sy, th->accent_orange);
    }

    }

    /* 入力・確認・メモ表示ボックス */
    char memo_wrap_lines[8][256];
    int memo_wrap_count = 0;
    bool memo_float_compact = (info_float_open && !tp_mode && !warp_select_mode);
    if (memo_float_compact && font_sm) {
        const char *empty_lbl = (ui_lang == LANG_JA) ? "(なし)" : "(none)";
        const char *src = cur_c->memo[0] ? cur_c->memo : empty_lbl;
        int max_text_w = panel_w - 12;
        if (max_text_w < 32) max_text_w = 32;
        const char *p = src;
        while (*p && memo_wrap_count < 8) {
            int len = 0;
            int last_fit = 0;
            while (p[len]) {
                int step = 1;
                unsigned char uc = (unsigned char)p[len];
                if ((uc & 0xE0) == 0xC0) step = 2;
                else if ((uc & 0xF0) == 0xE0) step = 3;
                else if ((uc & 0xF8) == 0xF0) step = 4;
                if (len + step >= 255) break;
                char tmp[256];
                memcpy(tmp, p, (size_t)(len + step));
                tmp[len + step] = '\0';
                int tw = 0, th_px = 0;
                if (TTF_SizeUTF8(font_sm, tmp, &tw, &th_px) == 0 && tw <= max_text_w) {
                    len += step;
                    last_fit = len;
                } else {
                    if (last_fit == 0) {
                        len += step;
                        last_fit = len;
                    }
                    break;
                }
            }
            if (last_fit == 0) break;
            memcpy(memo_wrap_lines[memo_wrap_count], p, (size_t)last_fit);
            memo_wrap_lines[memo_wrap_count][last_fit] = '\0';
            memo_wrap_count++;
            p += last_fit;
        }
        if (memo_wrap_count < 1) memo_wrap_count = 1;
    }
    int box_h = memo_float_compact ? (line_sm * memo_wrap_count + 8) : (line_sm * 2 + 8);
    SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
    SDL_Rect memo_box = {sx, sy, panel_w, box_h};
    if ((mask & (1u << 3)) == 0) {
    SDL_RenderFillRect(ren, &memo_box);

    SDL_Color border_col = th->box_border;
    if (input_mode == INPUT_CONFIRM_RESET || input_mode == INPUT_CONFIRM_RESET_CUR_MAP || input_mode == INPUT_CONFIRM_RESET_CUR_VISITED || input_mode == INPUT_CONFIRM_RESET_MAP || input_mode == INPUT_CONFIRM_RESET_VISITED || input_mode == INPUT_CONFIRM_RESET_LAYOUT || input_mode == INPUT_CONFIRM_DELETE_DUNGEON || input_mode == INPUT_CONFIRM_DELETE_FILE || input_mode == INPUT_CONFIRM_QUIT) {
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
        const char *empty_lbl = (ui_lang == LANG_JA) ? "(なし)" : "(none)";
        if (memo_float_compact) {
            SDL_Color mcol = cur_c->memo[0] ? th->accent_yellow : th->text_dim;
            for (int mi = 0; mi < memo_wrap_count; mi++) {
                draw_text(ren, font_sm, memo_wrap_lines[mi], sx + 6, sy + 4 + mi * line_sm, mcol);
            }
        } else {
            const char *memo_hdr = (tp_mode || warp_select_mode)
                ? (ui_lang == LANG_JA ? "選択先メモ:" : "Target Memo:")
                : (ui_lang == LANG_JA ? "メモ [Enterキーで編集]:" : "Memo [Enter to edit]:");
            draw_text(ren, font_xs, memo_hdr, sx + 6, sy + 4, th->text_sub);
            draw_text(ren, font_sm, cur_c->memo[0] ? cur_c->memo : empty_lbl, sx + 6, sy + line_sm,
                      cur_c->memo[0] ? th->accent_yellow : th->text_dim);
        }
    }
    sy += box_h + (info_float_open ? 4 : (line_sm / 2));

/* text OK/Cancel buttons moved to centered modal */

    if (portrait) {
    }
        /* status_msg はフッター(bit 6)でのみ描画して二重表示を防ぐ */
        if (!info_float_open) {
            sy += line_sm + 4;
        }
    }

    int bottom_reserved = portrait ? (line_md + line_sm + 10) : (line_sm + 12);
    int area_bottom = win_h - bottom_reserved;
    int area_h = area_bottom - sy;

    if (0) {
        /* moved to centered foreground modal below */#ifdef __EMSCRIPTEN__
    } else if (0 && header_adjust_mode) {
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
                       ui_lang == LANG_JA ? "転送先へ移動" : "Move Here",
                       th->list_sel_bg, th->accent_green, th->text_main, UIBTN_TP_CONFIRM, 0);
        draw_ui_button(ren, (SDL_Rect){ sx + tbw + 8, sy, tbw, tbh },
                       ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                       th->box_bg, th->box_border, th->text_sub, UIBTN_TP_CANCEL, 0);
        sy += tbh + 4;
    } else if (!info_float_open && !fp_show_help) {
        /* 縦画面で3Dビューが縦長になりすぎないよう Pomera(1280x768) 相当の比率を上限にする */
        int fp_h = (panel_w * 94) / 100;
        if (fp_h < 160) fp_h = 160;
        if (!view3d_float_open) {
            last_fp_rect = (SDL_Rect){ sx, sy, panel_w, fp_h };
            last_fp_visible = true;
            render_first_person_view(ren, sx, sy, panel_w, fp_h);
        } else {
            last_fp_visible = false;
        }
        sy += fp_h + 4;
    } else if (!info_float_open && view_mode == MODE_FIRSTPERSON && fp_show_help) {
        int help_bottom_limit = sy + line_sm * 16;
        const char *help_fp_en[] = {
            "[1st-Person Controls] (3: Back to 3D)",
            (fp_down_mode == FP_DOWN_STRAFE_BACK) ? "Up/Dn / L/R     : Move Fwd/Back / Turn L,R"
                                                  : "Up/Dn / L/R     : Move Fwd/180 / Turn L,R",
            "Ctrl+Arr,/ \\,x  : Strafe/Swap / DnMode(2)",
            "Shift+Arrows    : Wall ON / Any Wall OFF",
            "d b l o->Arr    : Door+Secret/Bar/Lock/1Way",
            "i c->Arr        : InvisWall+Grate/Conv",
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
                                                  : "上下 / 左右     : 前進・回転(180) / 旋回",
            "Ctrl+矢,/ \\,x   : 蟹歩き・↓入替 / ↓切替(2種)",
            "Shift+矢印      : 通常壁ON / 各種壁OFF",
            "d b l o->矢印   : 扉+隠し扉/閂扉/鍵扉/一通",
            "i c->矢印       : 見えない壁+鉄格子/ｺﾝﾍﾞｱ",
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
        if (!info_float_open) draw_help_lines(ren, help, sx, &sy, help_bottom_limit, panel_w, line_sm,
                        th->accent_orange, th->text_main, th->text_sub);
    } else {
        int help_bottom_limit = sy + line_sm * 16;
        const char *help_en[] = {
            "[Overview Controls] (Tab: 1st-Person)",
            "Arrows  / \\     : Move Cursor / Turn L,R",
            "Shift+Arrows    : Wall ON / Any Wall OFF",
            "d b l o->Arr    : Door+Secret/Bar/Lock/1Way",
            "i c->Arr        : InvisWall+Grate/Conv",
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
            "d b l o->矢印   : 扉+隠し扉/閂扉/鍵扉/一通",
            "i c->矢印       : 見えない壁+鉄格子/ｺﾝﾍﾞｱ",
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
        if (!info_float_open) draw_help_lines(ren, help, sx, &sy, help_bottom_limit, panel_w, line_sm,
                        th->accent_green, th->text_main, th->text_sub);
    }

    if (portrait) {
        if ((mask & (1u << 4)) == 0) {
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
        }
    } else if ((mask & (1u << 4)) == 0) {
        draw_text(ren, font_sm, status_msg, sx, sy + 2, th->accent_cyan);
        sy += line_sm + 4;
    }
    return sy;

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
    bool use_hu = false;
    int disp_sz = use_hu ? HEADUP_VIEW_SIZE : sz;
    int f = map.cur_floor;
    Cell *cur_c = &map.grid[f][map.cy][map.cx];

    int lbl_off = (loaded_font_base > 0) ? (portrait ? loaded_font_base + 3 : loaded_font_base) : 14;
    int cell_px, grid_px, ox, oy;

    if (portrait) {
        int left_pad = lbl_off + 8;
        int right_pad = 2;
        int top_margin = 8;
        int max_grid_w = win_w - (left_pad + right_pad);
        int max_grid_h = (win_h * 58) / 100 - (top_margin + lbl_off + 6);
        int avail_px = (max_grid_h < max_grid_w) ? max_grid_h : max_grid_w;
        cell_px = avail_px / disp_sz;
        if (cell_px < 12) cell_px = 12;
        grid_px = cell_px * disp_sz;
        ox = left_pad + (max_grid_w - grid_px) / 2;
        oy = top_margin;
    } else {
        int margin_left = lbl_off + 10;
        int margin_top = 4;
        int margin_bottom = lbl_off + 6;
        int max_grid_h = win_h - margin_top - margin_bottom;
        int max_grid_w = (win_w * 66) / 100 - margin_left;
        int avail_px = (max_grid_h < max_grid_w) ? max_grid_h : max_grid_w;
        cell_px = avail_px / disp_sz;
        if (cell_px < 14) cell_px = 14;
        grid_px = cell_px * disp_sz;
        ox = margin_left;
        oy = margin_top + (max_grid_h - grid_px) / 2;
    }
    last_grid_ox = ox;
    last_grid_oy = oy;
    last_grid_cell_px = cell_px;
    last_fp_visible = false;

    if (!map2d_float_open) {
        draw_2d_map_grid(ren, ox - (lbl_off + 8), oy - 4, grid_px + lbl_off + 12, grid_px + lbl_off + 14);
    }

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
    if (!info_float_open) {
        draw_info_panel_contents(ren, sx, sy, panel_w, win_h);
    }

    /* y/n 確認ダイアログを画面中央の最前面にモーダル表示 */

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

    int drag_top_win = -1;
    if (map2d_float_dragging)       drag_top_win = FWIN_2D;
    else if (view3d_float_dragging) drag_top_win = FWIN_3D;
    else if (headup_float_dragging) drag_top_win = FWIN_HEADUP;
    else if (move_pad_dragging)     drag_top_win = FWIN_MOVE_PAD;
    else if (floor_pal_dragging)    drag_top_win = FWIN_FLOOR_PAL;
    else if (wall_pal_dragging)     drag_top_win = FWIN_WALL_PAL;

    for (int zi = 0; zi < FWIN_COUNT; zi++) {
        int id = float_z_order[zi];
        if (id == drag_top_win) continue;
        switch (id) {
            case FWIN_2D:        draw_floating_2d_window(ren); break;
            case FWIN_3D:        draw_floating_3d_window(ren); break;
            case FWIN_FLOOR_PAL: draw_floor_palette(ren); break;
            case FWIN_WALL_PAL:  draw_wall_palette(ren); break;
            case FWIN_MOVE_PAD:  draw_move_pad(ren); break;
            case FWIN_HEADUP:    draw_floating_headup_window(ren); break;
            case FWIN_INFO:      draw_floating_info_window(ren); break;
            default: break;
        }
    }
    if (drag_top_win >= 0) {
        switch (drag_top_win) {
            case FWIN_2D:        draw_floating_2d_window(ren); break;
            case FWIN_3D:        draw_floating_3d_window(ren); break;
            case FWIN_FLOOR_PAL: draw_floor_palette(ren); break;
            case FWIN_WALL_PAL:  draw_wall_palette(ren); break;
            case FWIN_MOVE_PAD:  draw_move_pad(ren); break;
            case FWIN_HEADUP:    draw_floating_headup_window(ren); break;
            case FWIN_INFO:      draw_floating_info_window(ren); break;
            default: break;
        }
    }

    if (info_menu_open) draw_info_menu(ren);

    if (input_mode == INPUT_DUNGEON_MENU ||
        input_mode == INPUT_SELECT_SIZE ||
        input_mode == INPUT_LOAD_AS ||
        input_mode == INPUT_MEMO ||
        input_mode == INPUT_DUNGEON_NAME ||
        input_mode == INPUT_SAVE_AS ||
        input_mode == INPUT_RENAME_FILE ||
        input_mode == INPUT_CHANGE_DIR ||
        input_mode == INPUT_CONFIRM_RESET) {
        /* 背景を半透明で暗転 */
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 155);
        SDL_Rect dim = { 0, 0, win_w, win_h };
        SDL_RenderFillRect(ren, &dim);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);

        /* モーダル表示中は背面UIボタンを無効化 */
        ui_btns_clear();

        int pad = 18;
        int mw = (win_w * 68) / 100;
        if (mw < 420) mw = 420;
        if (mw > win_w - 32) mw = win_w - 32;
        int mh = (input_mode == INPUT_MEMO || input_mode == INPUT_DUNGEON_NAME ||
                  input_mode == INPUT_SAVE_AS || input_mode == INPUT_RENAME_FILE ||
                  input_mode == INPUT_CHANGE_DIR)
                 ? (line_md + line_sm * 2 + 96)
                 : (win_h * 72) / 100;
        if (mh < 220) mh = 220;
        if (mh > win_h - 32) mh = win_h - 32;
        int mx = (win_w - mw) / 2;
        int my = (win_h - mh) / 2;

        SDL_Color bcol = th->accent_green;
        if (input_mode == INPUT_DUNGEON_MENU || input_mode == INPUT_SELECT_SIZE) bcol = th->accent_yellow;
        if (input_mode == INPUT_LOAD_AS) bcol = th->accent_cyan;
        if (input_mode == INPUT_CONFIRM_RESET) bcol = th->accent_red;

        SDL_Rect mbox = { mx, my, mw, mh };
        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &mbox);
        SDL_SetRenderDrawColor(ren, bcol.r, bcol.g, bcol.b, 255);
        SDL_RenderDrawRect(ren, &mbox);
        SDL_Rect mbox_in = { mx + 2, my + 2, mw - 4, mh - 4 };
        SDL_RenderDrawRect(ren, &mbox_in);

        /* モーダル内部座標として sx, sy, panel_w, area_bottom, area_h を再定義 */
        int m_sx = mx + pad;
        int m_sy = my + pad;
        int m_pw = mw - pad * 2;
        int m_ab = my + mh - pad;
        int m_ah = m_ab - m_sy;

        {
            int sx = m_sx;
            int sy = m_sy;
            int panel_w = m_pw;
            int area_bottom = m_ab;
            int area_h = m_ah;
            (void)area_bottom;
            (void)area_h;

            if (input_mode == INPUT_MEMO || input_mode == INPUT_DUNGEON_NAME ||
                input_mode == INPUT_SAVE_AS || input_mode == INPUT_RENAME_FILE ||
                input_mode == INPUT_CHANGE_DIR) {
                const char *prompt = "";
                if (input_mode == INPUT_MEMO) {
                    prompt = (ui_lang == LANG_JA) ? "メモ入力 (Enter:確定 / Esc:取消):" : "Memo (Enter:OK / Esc:Cancel):";
                } else if (input_mode == INPUT_DUNGEON_NAME) {
                    prompt = (ui_lang == LANG_JA) ? "ダンジョン名入力 (Enter:確定 / Esc:取消):" : "Dungeon Name (Enter:OK / Esc:Cancel):";
                } else if (input_mode == INPUT_SAVE_AS) {
                    prompt = (ui_lang == LANG_JA) ? "別名保存ファイル名 (Enter:保存 / Esc:取消):" : "Save As name (Enter:Save / Esc:Cancel):";
                } else if (input_mode == INPUT_RENAME_FILE) {
                    prompt = (ui_lang == LANG_JA) ? "ファイル名変更 (Enter:確定 / Esc:戻る):" : "Rename file (Enter:OK / Esc:Back):";
                } else if (input_mode == INPUT_CHANGE_DIR) {
                    prompt = (ui_lang == LANG_JA) ? "保存/読込フォルダ指定 (.で初期 / Enter:確定 / Esc:取消):" : "Data Folder (. for default / Enter:OK / Esc:Cancel):";
                }
                draw_text(ren, font_md, prompt, sx, sy, th->accent_green);
                sy += line_md + 10;

                SDL_Rect ibox = { sx, sy, panel_w, line_sm + 14 };
                SDL_SetRenderDrawColor(ren, 12, 16, 22, 255);
                SDL_RenderFillRect(ren, &ibox);
                SDL_SetRenderDrawColor(ren, th->accent_green.r, th->accent_green.g, th->accent_green.b, 255);
                SDL_RenderDrawRect(ren, &ibox);
                SDL_SetTextInputRect(&ibox);

                if (composition_buf[0] != '\0') {
                    snprintf(line, sizeof(line), "%s[%s]_", input_buf, composition_buf);
                } else {
                    snprintf(line, sizeof(line), "%s_", input_buf);
                }
                draw_text(ren, font_sm, line, sx + 8, sy + 6, th->text_main);
                sy += ibox.h + 14;

#ifndef __EMSCRIPTEN__
                int tbh = line_sm + 10;
                int tbw = (panel_w - 10) / 2;
                draw_ui_button(ren, (SDL_Rect){ sx, sy, tbw, tbh },
                               ui_lang == LANG_JA ? "確定" : "OK",
                               th->list_sel_bg, th->accent_green, th->text_main,
                               UIBTN_TEXT_OK, 0);
                draw_ui_button(ren, (SDL_Rect){ sx + tbw + 10, sy, tbw, tbh },
                               ui_lang == LANG_JA ? "キャンセル" : "Cancel",
                               th->box_bg, th->box_border, th->text_sub,
                               UIBTN_TEXT_CANCEL, 0);
#endif
            } else {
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

        const char *opts_ja[6] = {
            "現在の階層のマップ情報削除",
            "現在の階層の踏破済み情報削除",
            "全階層のマップ情報削除",
            "全階層の踏破済み情報削除",
            "レイアウトを初期状態に戻す",
            "キャンセル"
        };
        const char *opts_en[6] = {
            "Clear Current Floor Map",
            "Clear Current Floor Visited",
            "Clear All Floors Map",
            "Clear All Floors Visited",
            "Reset UI Layout to Default",
            "Cancel"
        };
        const char **opts = (ui_lang == LANG_JA) ? opts_ja : opts_en;

        for (int i = 0; i < 6; i++) {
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
        const char *hdr = (size_menu_stage == 0)
            ? ((ui_lang == LANG_JA)
                ? "[マップサイズ選択] (↑/↓:選択 / Enter:決定 / Esc:取消)"
                : "[Select Map Size] (Up/Down:Select / Enter:OK / Esc:Cancel)")
            : ((ui_lang == LANG_JA)
                ? "[ヘッドアップサイズ選択] (↑/↓:選択 / Enter:決定 / Esc:戻る)"
                : "[Head-Up Map Size] (Up/Down:Select / Enter:OK / Esc:Back)");
        draw_text(ren, font_sm, hdr, sx, sy, th->accent_cyan);
        sy += line_sm + 4;

        const int sizes[3] = { 16, 20, 24 };
        int item_cnt = 3;
        for (int i = 0; i < item_cnt; i++) {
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

                }
            }
        }
    }

    if (input_mode == INPUT_CONFIRM_LOCKED ||
        input_mode == INPUT_CONFIRM_WARP ||
        input_mode == INPUT_CONFIRM_TP ||
        input_mode == INPUT_CONFIRM_QUIT ||
        input_mode == INPUT_CONFIRM_RESET_CUR_MAP ||
        input_mode == INPUT_CONFIRM_RESET_CUR_VISITED ||
        input_mode == INPUT_CONFIRM_RESET_MAP ||
        input_mode == INPUT_CONFIRM_RESET_VISITED ||
        input_mode == INPUT_CONFIRM_RESET_LAYOUT ||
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
        } else if (input_mode == INPUT_CONFIRM_RESET_LAYOUT) {
            m_title = (ui_lang == LANG_JA)
                ? "レイアウトを初期状態に戻しますか？"
                : "Reset UI layout to default?";
            m_keys = (ui_lang == LANG_JA)
                ? "[y] 初期化する   [n / Esc] キャンセル"
                : "[y] Reset        [n / Esc] Cancel";
            m_col = th->accent_yellow;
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

#ifdef __EMSCRIPTEN__
    /* ヘッダー調整モーダル (最前面オーバーレイ) */
    if (header_adjust_mode) {
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 155);
        SDL_Rect dim = { 0, 0, win_w, win_h };
        SDL_RenderFillRect(ren, &dim);

        int mw = 420;
        int mh = 180;
        if (mw > win_w - 24) mw = win_w - 24;
        int mx = (win_w - mw) / 2;
        int my = (win_h - mh) / 2;
        SDL_Rect box = { mx, my, mw, mh };

        SDL_SetRenderDrawColor(ren, th->box_bg.r, th->box_bg.g, th->box_bg.b, 255);
        SDL_RenderFillRect(ren, &box);
        SDL_SetRenderDrawColor(ren, th->accent_cyan.r, th->accent_cyan.g, th->accent_cyan.b, 255);
        SDL_RenderDrawRect(ren, &box);

        const char *title = (ui_lang == LANG_JA)
            ? "[ヘッダー高さ・上部余白の調整]"
            : "[Adjust Header Height / Top Padding]";
        draw_text_centered(ren, font_md, title, mx, my + 12, mw, 26, th->accent_yellow);

        char cur_buf[128];
        if (ui_lang == LANG_JA) {
            snprintf(cur_buf, sizeof(cur_buf), "現在のオフセット: %d px  (範囲: -60 〜 +160 px)", header_top_pad);
        } else {
            snprintf(cur_buf, sizeof(cur_buf), "Current offset: %d px  (Range: -60 to +160 px)", header_top_pad);
        }
        draw_text_centered(ren, font_sm, cur_buf, mx, my + 46, mw, 24, th->text_main);

        int bw = (mw - 36) / 2;
        int bh = 32;
        int bx1 = mx + 12;
        int bx2 = bx1 + bw + 12;
        int by1 = my + 84;
        int by2 = by1 + bh + 10;

        draw_ui_button(ren, (SDL_Rect){ bx1, by1, bw, bh },
                       ui_lang == LANG_JA ? "-4px (上へ)" : "-4px (Up)",
                       th->list_sel_bg, th->accent_cyan, th->text_main, UIBTN_HDR_MINUS, 0);
        draw_ui_button(ren, (SDL_Rect){ bx2, by1, bw, bh },
                       ui_lang == LANG_JA ? "+4px (下へ)" : "+4px (Down)",
                       th->list_sel_bg, th->accent_cyan, th->text_main, UIBTN_HDR_PLUS, 0);
        draw_ui_button(ren, (SDL_Rect){ bx1, by2, bw, bh },
                       ui_lang == LANG_JA ? "0px リセット" : "0px Reset",
                       th->box_bg, th->box_border, th->text_sub, UIBTN_HDR_RESET, 0);
        draw_ui_button(ren, (SDL_Rect){ bx2, by2, bw, bh },
                       ui_lang == LANG_JA ? "完了" : "Done",
                       th->list_sel_bg, th->accent_yellow, th->accent_yellow, UIBTN_HDR_DONE, 0);
    }
#endif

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
            "・マップ上でドラッグ / スワイプ",
            "・現在位置上で中クリック",
            "・床をダブルクリック / 長押し / 右クリック",
            "・壁をクリック / タップ",
            "・壁をダブルクリック / 長押し / 右クリック",
            "・マウスホイール上下",
            "・ウィンドウのタイトルバーをドラッグ",
            "・ワープ設定中に床をクリック",
            "・マップ外をクリック / タップ",
            NULL
        };
        static const char *m_desc_ja[] = {
            ": 踏破色ON・現在地移動 ／ 選択中のパレットを適用",
            ": 移動方向に合わせて向き変更・連続移動",
            ": 180度回転（方向反転）",
            ": スポイト（床パレットを選択／右クリックは非固定）",
            ": 通常壁ON ／ 各種壁OFF ／ 選択中のパレットを適用",
            ": スポイト（壁パレットを選択／右クリックは非固定）",
            ": 階層移動（転送計測・コピー/移動中も可）",
            ": 移動（ドラッグ中のみ最前面表示）",
            ": ワープ先座標を確定",
            ": その他メニュー（パレット表示など）",
            NULL
        };
        static const char *m_keys_en[] = {
            "- Click / Tap Floor",
            "- Drag / Swipe on Map",
            "- Middle-click Current Cell",
            "- Double-click / Hold / Right-click Floor",
            "- Click / Tap Wall",
            "- Double-click / Hold / Right-click Wall",
            "- Mouse Wheel Up / Down",
            "- Drag Window Title Bar",
            "- Click Floor in Warp Mode",
            "- Click / Tap Outside Map",
            NULL
        };
        static const char *m_desc_en[] = {
            ": Visited ON & Move / Apply selected palette",
            ": Turn toward move direction & move",
            ": Turn 180 degrees",
            ": Eyedropper (pick floor / R-click: unpinned)",
            ": Toggle solid wall / Clear / Apply selected palette",
            ": Eyedropper (pick wall / R-click: unpinned)",
            ": Change floor (also in TP / Copy / Move)",
            ": Move window (brought to front while dragging)",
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



    SDL_RenderPresent(ren);
}


void draw_2d_map_grid(SDL_Renderer *ren, int area_x, int area_y, int area_w, int area_h) {
    draw_2d_map_grid_ex(ren, area_x, area_y, area_w, area_h, false);
}
