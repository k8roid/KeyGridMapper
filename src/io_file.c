#include "kgmap.h"

#ifndef __EMSCRIPTEN__
char custom_save_dir[512] = "";

static void get_dir_config_path(char *out, size_t out_sz) {
    char *base_path = SDL_GetBasePath();
    if (base_path) {
        snprintf(out, out_sz, "%skgmap_dir.cfg", base_path);
        SDL_free(base_path);
    } else {
        snprintf(out, out_sz, "kgmap_dir.cfg");
    }
}

bool is_valid_directory(const char *path) {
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

void expand_dir_path(const char *raw, char *out, size_t out_sz) {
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

char last_used_file[512] = "";

void save_dir_config(void) {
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

void record_last_used_file(const char *filepath) {
    if (!filepath || !filepath[0]) return;
    snprintf(last_used_file, sizeof(last_used_file), "%s", filepath);
    save_dir_config();
}

void load_dir_config(void) {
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
            fp_down_mode = (v == 2 || v == 1) ? FP_DOWN_TURN_ONLY : FP_DOWN_STRAFE_BACK;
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

void get_save_dir(char *out_dir, size_t out_sz) {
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

void normalize_filepath(const char *raw_name, char *out, size_t out_sz) {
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

void scan_saved_files(void) {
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

void reset_dungeon_headers_single(void) {
    dungeon_count = 1;
    active_dungeon_idx = 0;
    snprintf(dungeon_headers[0].name, DUNGEON_NAME_LEN, "%s", map.dungeon_name);
    dungeon_headers[0].size = map.size;
    dungeon_headers[0].cur_floor = map.cur_floor;
}

void sync_active_dungeon_header(void) {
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
int scan_file_dungeon_headers(const char *filename, DungeonHeader *out_hdrs, int max_hdrs, int *out_active) {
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
bool load_single_dungeon_from_file(const char *filename, int target_idx, MapData *out_map) {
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
bool rewrite_multi_dungeon_file(const char *src_filename, const char *dst_filename,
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
    web_trigger_binary_export(current_file, dl_name, "application/octet-stream");
    snprintf(status_msg, sizeof(status_msg),
             ui_lang == LANG_JA ? "エクスポートしました: %s" : "Exported: %s", dl_name);
}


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

void web_open_text_input(const char *label, const char *initial) {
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
    load_layout_config();
    needs_redraw = true;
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

void perform_file_rename(const char *new_raw) {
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



static void get_layout_config_path(char *out, size_t out_sz) {
#ifdef __EMSCRIPTEN__
    snprintf(out, out_sz, "/save/kgmap_layout.cfg");
#else
    char *base_path = SDL_GetBasePath();
    if (base_path) {
        snprintf(out, out_sz, "%skgmap_layout.cfg", base_path);
        SDL_free(base_path);
    } else {
        snprintf(out, out_sz, "kgmap_layout.cfg");
    }
#endif
}

void save_layout_config(void) {
    char cfg_path[512];
    get_layout_config_path(cfg_path, sizeof(cfg_path));
    FILE *fp = fopen(cfg_path, "w");
    if (!fp) return;
    fprintf(fp, "floor_pal_open=%d\n", floor_palette_open ? 1 : 0);
    fprintf(fp, "floor_pal_ghost=%d\n", floor_pal_ghost ? 1 : 0);
    fprintf(fp, "floor_pal_x=%d\n", floor_pal_x);
    fprintf(fp, "floor_pal_y=%d\n", floor_pal_y);
    fprintf(fp, "floor_pal_scale=%.4f\n", floor_pal_scale);
    fprintf(fp, "floor_pal_w=%d\n", floor_pal_w);
    fprintf(fp, "floor_pal_h=%d\n", floor_pal_h);
    fprintf(fp, "floor_pal_hidden_mask=%08X\n", (unsigned int)floor_pal_hidden_mask);
    fprintf(fp, "wall_pal_open=%d\n", wall_palette_open ? 1 : 0);
    fprintf(fp, "wall_pal_ghost=%d\n", wall_pal_ghost ? 1 : 0);
    fprintf(fp, "wall_pal_x=%d\n", wall_pal_x);
    fprintf(fp, "wall_pal_y=%d\n", wall_pal_y);
    fprintf(fp, "wall_pal_scale=%.4f\n", wall_pal_scale);
    fprintf(fp, "wall_pal_w=%d\n", wall_pal_w);
    fprintf(fp, "wall_pal_h=%d\n", wall_pal_h);
    fprintf(fp, "wall_pal_hidden_mask=%08X\n", (unsigned int)wall_pal_hidden_mask);
    fprintf(fp, "move_pad_open=%d\n", move_pad_open ? 1 : 0);
    fprintf(fp, "move_pad_ghost=%d\n", move_pad_ghost ? 1 : 0);
    fprintf(fp, "move_pad_x=%d\n", move_pad_x);
    fprintf(fp, "move_pad_y=%d\n", move_pad_y);
    fprintf(fp, "map2d_float_open=%d\n", map2d_float_open ? 1 : 0);
    fprintf(fp, "map2d_float_x=%d\n", map2d_float_x);
    fprintf(fp, "map2d_float_y=%d\n", map2d_float_y);
    fprintf(fp, "map2d_float_w=%d\n", map2d_float_w);
    fprintf(fp, "map2d_float_h=%d\n", map2d_float_h);
    fprintf(fp, "headup_float_open=%d\n", headup_float_open ? 1 : 0);
    fprintf(fp, "headup_float_x=%d\n", headup_float_x);
    fprintf(fp, "headup_float_y=%d\n", headup_float_y);
    fprintf(fp, "headup_float_w=%d\n", headup_float_w);
    fprintf(fp, "headup_float_h=%d\n", headup_float_h);
    fprintf(fp, "view3d_float_open=%d\n", view3d_float_open ? 1 : 0);
    fprintf(fp, "view3d_float_x=%d\n", view3d_float_x);
    fprintf(fp, "view3d_float_y=%d\n", view3d_float_y);
    fprintf(fp, "view3d_float_w=%d\n", view3d_float_w);
    fprintf(fp, "view3d_float_h=%d\n", view3d_float_h);
    fprintf(fp, "info_float_open=%d\n", info_float_open ? 1 : 0);
    fprintf(fp, "info_float_x=%d\n", info_float_x);
    fprintf(fp, "info_float_y=%d\n", info_float_y);
    fprintf(fp, "info_float_w=%d\n", info_float_w);
    fprintf(fp, "info_float_h=%d\n", info_float_h);
    fprintf(fp, "info_panel_hidden_mask=%08X\n", (unsigned int)info_panel_hidden_mask);
    fclose(fp);
#ifdef __EMSCRIPTEN__
    EM_ASM({
        if (typeof FS !== 'undefined' && FS.syncfs) {
            FS.syncfs(false, function(err) { if (err) console.error('IDBFS layout save error:', err); });
        }
    });
#endif
}

void load_layout_config(void) {
    char cfg_path[512];
    get_layout_config_path(cfg_path, sizeof(cfg_path));
    FILE *fp = fopen(cfg_path, "r");
    if (!fp) return;
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        int val = 0;
        float fval = 0.0f;
        unsigned int uval = 0;
        if (sscanf(line, "floor_pal_open=%d", &val) == 1) floor_palette_open = (val != 0);
        else if (sscanf(line, "floor_pal_ghost=%d", &val) == 1) floor_pal_ghost = (val != 0);
        else if (sscanf(line, "floor_pal_x=%d", &val) == 1) floor_pal_x = val;
        else if (sscanf(line, "floor_pal_y=%d", &val) == 1) floor_pal_y = val;
        else if (sscanf(line, "floor_pal_scale=%f", &fval) == 1 && fval > 0.2f) floor_pal_scale = fval;
        else if (sscanf(line, "floor_pal_w=%d", &val) == 1 && val > 20) floor_pal_w = val;
        else if (sscanf(line, "floor_pal_h=%d", &val) == 1 && val > 20) floor_pal_h = val;
        else if (sscanf(line, "floor_pal_hidden_mask=%x", &uval) == 1) floor_pal_hidden_mask = (uint32_t)uval;
        else if (sscanf(line, "wall_pal_open=%d", &val) == 1) wall_palette_open = (val != 0);
        else if (sscanf(line, "wall_pal_ghost=%d", &val) == 1) wall_pal_ghost = (val != 0);
        else if (sscanf(line, "wall_pal_x=%d", &val) == 1) wall_pal_x = val;
        else if (sscanf(line, "wall_pal_y=%d", &val) == 1) wall_pal_y = val;
        else if (sscanf(line, "wall_pal_scale=%f", &fval) == 1 && fval > 0.2f) wall_pal_scale = fval;
        else if (sscanf(line, "wall_pal_w=%d", &val) == 1 && val > 20) wall_pal_w = val;
        else if (sscanf(line, "wall_pal_h=%d", &val) == 1 && val > 20) wall_pal_h = val;
        else if (sscanf(line, "wall_pal_hidden_mask=%x", &uval) == 1) wall_pal_hidden_mask = (uint32_t)uval;
        else if (sscanf(line, "move_pad_open=%d", &val) == 1) move_pad_open = (val != 0);
        else if (sscanf(line, "move_pad_ghost=%d", &val) == 1) move_pad_ghost = (val != 0);
        else if (sscanf(line, "move_pad_x=%d", &val) == 1) move_pad_x = val;
        else if (sscanf(line, "move_pad_y=%d", &val) == 1) move_pad_y = val;
        else if (sscanf(line, "map2d_float_open=%d", &val) == 1) map2d_float_open = (val != 0);
        else if (sscanf(line, "map2d_float_x=%d", &val) == 1) map2d_float_x = val;
        else if (sscanf(line, "map2d_float_y=%d", &val) == 1) map2d_float_y = val;
        else if (sscanf(line, "map2d_float_w=%d", &val) == 1 && val > 80) map2d_float_w = val;
        else if (sscanf(line, "map2d_float_h=%d", &val) == 1 && val > 80) map2d_float_h = val;
        else if (sscanf(line, "headup_float_open=%d", &val) == 1) { headup_float_open = (val != 0); map2d_headup = headup_float_open; }
        else if (sscanf(line, "headup_float_x=%d", &val) == 1) headup_float_x = val;
        else if (sscanf(line, "headup_float_y=%d", &val) == 1) headup_float_y = val;
        else if (sscanf(line, "headup_float_w=%d", &val) == 1 && val > 80) headup_float_w = val;
        else if (sscanf(line, "headup_float_h=%d", &val) == 1 && val > 80) headup_float_h = val;
        else if (sscanf(line, "view3d_float_open=%d", &val) == 1) view3d_float_open = (val != 0);
        else if (sscanf(line, "view3d_float_x=%d", &val) == 1) view3d_float_x = val;
        else if (sscanf(line, "view3d_float_y=%d", &val) == 1) view3d_float_y = val;
        else if (sscanf(line, "view3d_float_w=%d", &val) == 1 && val > 80) view3d_float_w = val;
        else if (sscanf(line, "view3d_float_h=%d", &val) == 1 && val > 80) view3d_float_h = val;
        else if (sscanf(line, "info_float_open=%d", &val) == 1) info_float_open = (val != 0);
        else if (sscanf(line, "info_float_x=%d", &val) == 1) info_float_x = val;
        else if (sscanf(line, "info_float_y=%d", &val) == 1) info_float_y = val;
        else if (sscanf(line, "info_float_w=%d", &val) == 1 && val > 120) info_float_w = val;
        else if (sscanf(line, "info_float_h=%d", &val) == 1 && val >= 48) info_float_h = val;
        else if (sscanf(line, "info_panel_hidden_mask=%x", &uval) == 1) info_panel_hidden_mask = (uint32_t)uval;
    }
    fclose(fp);
}
