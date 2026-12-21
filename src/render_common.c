#include "kgmap.h"

#include "tile_icons.h"

const TileIconDef *get_tile_icon(uint8_t tile) {
    if (tile >= TILE_MAX || !TILE_ICONS[tile].active) return NULL;
    return &TILE_ICONS[tile];
}

uint8_t sample_icon_pixel(const TileIconDef *icon, int spr_n, int rot, int r, int c) {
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

static SDL_Texture *tile_tex_cache[TILE_MAX][4];
static int tile_tex_cache_px = 0;

void clear_tile_tex_cache(void) {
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

void draw_tile_sprite_direct(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile) {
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

void draw_tile_sprite(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile) {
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

void draw_tile_sprite_alpha(SDL_Renderer *ren, int cell_x, int cell_y, int cell_px, uint8_t tile, Uint8 alpha) {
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

void update_fonts_for_size(int win_w, int win_h, bool portrait) {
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


#define SHRUNK_FONT_MIN_PT 8
#define SHRUNK_FONT_MAX_PT 32
static TTF_Font *shrunk_font_cache[SHRUNK_FONT_MAX_PT + 1] = { NULL };

void free_shrunk_font_cache(void) {
    for (int pt = SHRUNK_FONT_MIN_PT; pt <= SHRUNK_FONT_MAX_PT; pt++) {
        if (shrunk_font_cache[pt]) {
            TTF_CloseFont(shrunk_font_cache[pt]);
            shrunk_font_cache[pt] = NULL;
        }
    }
}

TTF_Font *get_shrunk_font_cached(int ptsize) {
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

void draw_text_centered(SDL_Renderer *ren, TTF_Font *f, const char *str,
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

void draw_help_lines(SDL_Renderer *ren, const char **help, int sx, int *sy_ptr,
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

void draw_equilateral_triangle(SDL_Renderer *ren, int mx, int my, char dir, int r) {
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

void draw_arrow_triangle(SDL_Renderer *ren, int mx, int my, char dir, int sz) {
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
void draw_warp_link_2d(SDL_Renderer *ren, int ox, int oy, int cell_px,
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
    } else if (type == WALL_INVISIBLE) {
        SDL_SetRenderDrawColor(ren, th->wall_secret.r, th->wall_secret.g, th->wall_secret.b, 255);
        if (horiz) {
            for (int x = x1; x < x2; x += 4) SDL_RenderDrawLine(ren, x, y1, (x + 1 < x2) ? x + 1 : x2, y1);
        } else {
            for (int y = y1; y < y2; y += 4) SDL_RenderDrawLine(ren, x1, y, x1, (y + 1 < y2) ? y + 1 : y2);
        }
    }
}

