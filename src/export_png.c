#include "kgmap.h"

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

void export_floor_png(void) {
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

