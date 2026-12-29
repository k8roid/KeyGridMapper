#include "kgmap.h"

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

    if (wtype == WALL_INVISIBLE) {
        SDL_Color inv_c = shade_color(th->wall_secret.r, th->wall_secret.g, th->wall_secret.b, depth, 10);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, inv_c.r, inv_c.g, inv_c.b, 50);
        SDL_RenderFillRect(ren, &r);
        SDL_SetRenderDrawColor(ren, inv_c.r, inv_c.g, inv_c.b, 145);
        for (int x = r.x; x < r.x + r.w; x += 6) {
            int ex = (x + 2 < r.x + r.w) ? x + 2 : r.x + r.w - 1;
            SDL_RenderDrawLine(ren, x, r.y, ex, r.y);
            SDL_RenderDrawLine(ren, x, r.y + r.h - 1, ex, r.y + r.h - 1);
        }
        for (int y = r.y; y < r.y + r.h; y += 6) {
            int ey = (y + 2 < r.y + r.h) ? y + 2 : r.y + r.h - 1;
            SDL_RenderDrawLine(ren, r.x, y, r.x, ey);
            SDL_RenderDrawLine(ren, r.x + r.w - 1, y, r.x + r.w - 1, ey);
        }
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        return;
    }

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
    if (wtype == WALL_INVISIBLE) {
        SDL_Color inv_c = shade_color(th->wall_secret.r, th->wall_secret.g, th->wall_secret.b, depth, 10);
        int x_min = (fx < bx) ? fx : bx;
        int x_max = (fx > bx) ? fx : bx;
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, inv_c.r, inv_c.g, inv_c.b, 42);
        if (x_max > x_min) {
            for (int x = x_min; x <= x_max; x++) {
                float t = (float)(x - fx) / (float)(bx - fx);
                int y1 = (int)(fy1 + (by1 - fy1) * t);
                int y2 = (int)(fy2 + (by2 - fy2) * t);
                SDL_RenderDrawLine(ren, x, y1, x, y2);
            }
        }
        SDL_SetRenderDrawColor(ren, inv_c.r, inv_c.g, inv_c.b, 130);
        SDL_RenderDrawLine(ren, fx, fy1, bx, by1);
        SDL_RenderDrawLine(ren, fx, fy2, bx, by2);
        SDL_RenderDrawLine(ren, bx, by1, bx, by2);
        SDL_RenderDrawLine(ren, fx, fy1, fx, fy2);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE);
        return;
    }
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

void render_first_person_view(SDL_Renderer *ren, int vx, int vy, int vw, int vh) {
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

    if (!view3d_float_open) {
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
            : (ui_lang == LANG_JA ? "↓:回転(180)" : "Dn:Turn180");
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
    }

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

