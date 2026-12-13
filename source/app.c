// 3DS File Eraser: browse the SD card and delete one file at a time.
// No 3DS headers here, so the PC preview can draw the same screens.
#include "app.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define C_BG     rgb565(13, 17, 23)
#define C_CARD   rgb565(22, 27, 34)
#define C_FG     rgb565(230, 237, 243)
#define C_MUTED  rgb565(139, 148, 158)
#define C_LINE   rgb565(48, 54, 61)
#define C_RED    rgb565(248, 81, 73)
#define C_RED_D  rgb565(58, 18, 21)
#define C_YEL    rgb565(210, 153, 34)
#define C_GRN    rgb565(63, 185, 80)
#define C_BLUE   rgb565(88, 166, 255)
#define C_DIM    rgb565(80, 86, 94)

#define ROW_H 23

static const char *g_risky[] = {
    "Nintendo 3DS",
    "Nintendo DSiWare",
    "luma",
    "boot9strap",
    NULL,
};

static int is_root(const App *a) {
    return strcmp(a->cwd, ERASER_ROOT) == 0;
}

static int is_risky(const App *a, const Entry *e) {
    if (!is_root(a)) return 0;
    for (int i = 0; g_risky[i]; i++)
        if (strcmp(e->name, g_risky[i]) == 0) return 1;
    size_t n = strlen(e->name);
    if (!e->is_dir && n > 5 && strcmp(e->name + n - 5, ".firm") == 0) return 1;
    return 0;
}

static void status_set(App *a, int ok, const char *msg) {
    snprintf(a->status, sizeof a->status, "%s", msg);
    a->status_ok = ok;
    a->status_time = ok ? 2.5f : 5.0f;
}

static void path_join(char *dst, size_t cap, const char *dir, const char *name) {
    size_t dl = strlen(dir);
    if (dl >= cap) dl = cap - 1;
    memcpy(dst, dir, dl);
    size_t room = cap - 1 - dl;
    size_t nl = strlen(name);
    if (nl > room) nl = room;
    memcpy(dst + dl, name, nl);
    dst[dl + nl] = 0;
}

static int cmp_entry(const void *pa, const void *pb) {
    const Entry *a = (const Entry *)pa;
    const Entry *b = (const Entry *)pb;
    if (a->is_dir != b->is_dir) return b->is_dir - a->is_dir;
    return strcmp(a->name, b->name);
}

static void reload(App *a) {
    a->count = 0;
    a->loaded = 1;

    DIR *d = opendir(a->cwd);
    if (!d) {
        status_set(a, 0, "Cannot open this folder. Is the SD card in?");
        return;
    }

    struct dirent *de;
    while ((de = readdir(d)) != NULL && a->count < ENTRY_MAX) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;

        Entry *e = &a->list[a->count];
        memset(e, 0, sizeof *e);
        snprintf(e->name, sizeof e->name, "%s", de->d_name);
        path_join(e->path, sizeof e->path, a->cwd, de->d_name);
        e->size = 0;
        e->is_dir = 0;

        struct stat st;
        if (stat(e->path, &st) == 0) {
            e->is_dir = ((st.st_mode & S_IFMT) == S_IFDIR) ? 1 : 0;
            e->size = (unsigned long long)st.st_size;
        }
        e->risk = is_risky(a, e);
        a->count++;
    }
    closedir(d);

    qsort(a->list, (size_t)a->count, sizeof(Entry), cmp_entry);
    if (a->sel >= a->count) a->sel = a->count > 0 ? a->count - 1 : 0;
    if (a->sel < 0) a->sel = 0;
}

static void keep_visible(App *a) {
    if (a->top < 0) a->top = 0;
    if (a->sel < a->top) a->top = a->sel;
    if (a->sel >= a->top + VISIBLE) a->top = a->sel - VISIBLE + 1;
    if (a->count <= VISIBLE) a->top = 0;
}

static void enter_dir(App *a, int i) {
    char next[PATH_MAX_];
    snprintf(next, sizeof next, "%s/", a->list[i].path);
    snprintf(a->cwd, sizeof a->cwd, "%s", next);
    a->sel = 0;
    a->top = 0;
    a->status_time = 0;
    reload(a);
    keep_visible(a);
}

static void go_up(App *a) {
    if (is_root(a)) {
        status_set(a, 1, "You are at the top folder.");
        return;
    }

    char parent[PATH_MAX_];
    char child[NAME_MAX_];
    snprintf(parent, sizeof parent, "%s", a->cwd);

    size_t n = strlen(parent);
    while (n > 0 && parent[n - 1] == '/') parent[--n] = 0;

    char *slash = strrchr(parent, '/');
    if (!slash) return;
    snprintf(child, sizeof child, "%s", slash + 1);
    slash[1] = 0;

    snprintf(a->cwd, sizeof a->cwd, "%s", parent);
    a->sel = 0;
    a->top = 0;
    a->status_time = 0;
    reload(a);

    for (int i = 0; i < a->count; i++) {
        if (strcmp(a->list[i].name, child) == 0) {
            a->sel = i;
            break;
        }
    }
    keep_visible(a);
}

static void start_confirm(App *a) {
    Entry *e = &a->list[a->sel];
    snprintf(a->target, sizeof a->target, "%s", e->path);
    snprintf(a->target_name, sizeof a->target_name, "%s", e->name);
    a->target_dir = e->is_dir;
    a->target_risk = e->risk;
    a->screen = SCR_CONFIRM;
}

static void do_delete(App *a) {
    int ok;
    if (a->target_dir) ok = (rmdir(a->target) == 0);
    else ok = (remove(a->target) == 0);
    int e = errno;

    char msg[sizeof a->status];
    if (ok) {
        snprintf(msg, sizeof msg, "Deleted: %.120s", a->target_name);
    } else if (e == ENOTEMPTY || e == EEXIST) {
        snprintf(msg, sizeof msg, "Folder is not empty: %.100s", a->target_name);
    } else if (e == EACCES || e == EPERM) {
        snprintf(msg, sizeof msg, "No permission to delete: %.100s", a->target_name);
    } else if (e == ENOENT) {
        snprintf(msg, sizeof msg, "Already gone: %.120s", a->target_name);
    } else if (e == EROFS) {
        snprintf(msg, sizeof msg, "The SD card is read-only.");
    } else {
        snprintf(msg, sizeof msg, "Cannot delete: %.120s", a->target_name);
    }

    a->screen = SCR_BROWSE;
    status_set(a, ok, msg);
    reload(a);
    keep_visible(a);
}

void app_init(App *a) {
    memset(a, 0, sizeof *a);
    snprintf(a->cwd, sizeof a->cwd, "%s", ERASER_ROOT);
    a->screen = SCR_WARN;
    a->sel = 0;
    a->top = 0;
    a->status_time = 0;
}

void app_update(App *a, float dt) {
    if (a->status_time > 0.0f) {
        a->status_time -= dt;
        if (a->status_time < 0.0f) a->status_time = 0.0f;
    }
}

void app_input(App *a, uint32_t p) {
    if (p & BTN_START) {
        a->quit = 1;
        return;
    }

    if (a->screen == SCR_WARN) {
        if (p & BTN_A) {
            a->screen = SCR_BROWSE;
            reload(a);
            keep_visible(a);
        } else if (p & BTN_B) {
            a->quit = 1;
        }
        return;
    }

    if (a->screen == SCR_CONFIRM) {
        if (p & BTN_Y) do_delete(a);
        else if (p & BTN_B) a->screen = SCR_BROWSE;
        return;
    }

    // browse
    if (!a->loaded) reload(a);

    if (p & BTN_UP) a->sel--;
    if (p & BTN_DOWN) a->sel++;
    if (p & BTN_L) a->sel -= VISIBLE;
    if (p & BTN_R) a->sel += VISIBLE;
    if (a->sel < 0) a->sel = 0;
    if (a->sel > a->count - 1) a->sel = a->count > 0 ? a->count - 1 : 0;

    if ((p & BTN_A) && a->count > 0) {
        if (a->list[a->sel].is_dir) enter_dir(a, a->sel);
        else start_confirm(a);
    }

    if (p & BTN_B) go_up(a);
    if (p & BTN_X) {
        reload(a);
        a->status_time = 0;
        keep_visible(a);
    }
    keep_visible(a);
}

// ---------------------------------------------------------------- drawing

static void tri(Canvas *c, int cx, int top, int h, uint16_t col) {
    int half = h * 6 / 10;
    for (int i = 0; i < h; i++) {
        int span = i * half / (h - 1);
        c_rect(c, cx - span, top + i, span * 2 + 1, 1, col);
    }
}

static void warn_mark(Canvas *c, int cx, int top, int h, uint16_t col) {
    tri(c, cx, top, h, col);
    int bh = h * 15 / 100;
    int by = top + h * 38 / 100;
    c_rect(c, cx - 2, by, 4, bh, C_BG);
    c_rect(c, cx - 2, by + bh + 5, 4, 4, C_BG);
}

static void trash_icon(Canvas *c, int x, int y, int s, uint16_t col) {
    int w = s * 3 / 4;
    c_rect(c, x + w / 4, y, w / 2, 2, col);
    c_rect(c, x, y + 2, w, 2, col);
    c_rect(c, x + 2, y + 5, 2, s - 5, col);
    c_rect(c, x + w - 4, y + 5, 2, s - 5, col);
    c_rect(c, x + 2, y + s - 2, w - 4, 2, col);
}

static void folder_icon(Canvas *c, int x, int y, uint16_t col) {
    c_rect(c, x + 1, y + 1, 7, 3, col);
    c_round_rect(c, x, y + 3, 16, 11, 2, col);
    c_rect(c, x + 2, y + 6, 12, 6, C_BG);
}

static void file_icon(Canvas *c, int x, int y, uint16_t col) {
    c_round_rect(c, x + 2, y, 12, 15, 2, col);
    c_rect(c, x + 4, y + 2, 8, 11, C_BG);
    c_rect(c, x + 4, y + 5, 8, 1, col);
    c_rect(c, x + 4, y + 8, 6, 1, col);
    c_rect(c, x + 4, y + 11, 7, 1, col);
}

static void size_text(char *buf, size_t cap, unsigned long long n) {
    if (n >= 1024ULL * 1024ULL * 1024ULL) snprintf(buf, cap, "%.1f GB", (double)n / (1024.0 * 1024.0 * 1024.0));
    else if (n >= 1024ULL * 1024ULL) snprintf(buf, cap, "%.1f MB", (double)n / (1024.0 * 1024.0));
    else if (n >= 1024ULL) snprintf(buf, cap, "%.0f KB", (double)n / 1024.0);
    else snprintf(buf, cap, "%llu B", n);
}

static void text_right(Canvas *c, int right, int y, const char *s, uint16_t col) {
    c_text(c, right - c_text_w(s, 1), y, s, col, 1);
}

static void text_center_clip(Canvas *c, int cx, int y, int maxw, const char *s, uint16_t col) {
    int w = c_text_w(s, 1);
    if (w > maxw) {
        int x = cx - maxw / 2;
        c_text_clip(c, x, y, maxw, s, col, 1);
    } else {
        c_text(c, cx - w / 2, y, s, col, 1);
    }
}

static void draw_header(Canvas *c, App *a) {
    c_rect(c, 0, 0, c->w, 28, C_CARD);
    c_rect(c, 0, 28, c->w, 1, C_LINE);
    trash_icon(c, 10, 7, 15, C_RED);
    c_text(c, 34, 10, "3DS FILE ERASER", C_FG, 1);

    char buf[32];
    if (a->count == 1) snprintf(buf, sizeof buf, "1 item");
    else snprintf(buf, sizeof buf, "%d items", a->count);
    text_right(c, c->w - 10, 10, buf, C_MUTED);
}

static void draw_browse_top(App *a, Canvas *c) {
    c_clear(c, C_BG);
    draw_header(c, a);

    int rows = a->count < VISIBLE ? a->count : VISIBLE;
    for (int i = 0; i < rows; i++) {
        int idx = a->top + i;
        if (idx >= a->count) break;
        Entry *e = &a->list[idx];
        int y = 29 + i * ROW_H;

        if (idx == a->sel) {
            c_rect(c, 0, y, c->w, ROW_H, C_CARD);
            c_rect(c, 0, y, 3, ROW_H, C_RED);
        }
        c_rect(c, 8, y + ROW_H - 1, c->w - 16, 1, C_LINE);

        if (e->is_dir) folder_icon(c, 10, y + 4, idx == a->sel ? C_BLUE : C_MUTED);
        else file_icon(c, 10, y + 4, idx == a->sel ? C_FG : C_MUTED);

        c_text_clip(c, 34, y + 8, 272, e->name, e->risk ? C_RED : C_FG, 1);

        char buf[32];
        if (e->risk) {
            text_right(c, c->w - 12, y + 8, "SYSTEM", C_RED);
        } else if (e->is_dir) {
            text_right(c, c->w - 12, y + 8, "folder", C_MUTED);
        } else {
            size_text(buf, sizeof buf, e->size);
            text_right(c, c->w - 12, y + 8, buf, C_MUTED);
        }
    }

    if (a->count == 0) {
        c_text_center(c, c->w / 2, 110, "This folder is empty.", C_MUTED, 1);
        c_text_center(c, c->w / 2, 126, "Press B to go up.", C_MUTED, 1);
    }

    if (a->count > VISIBLE) {
        int track_y = 29, track_h = VISIBLE * ROW_H - 1;
        c_rect(c, c->w - 5, track_y, 4, track_h, C_LINE);
        int th = track_h * VISIBLE / a->count;
        if (th < 14) th = 14;
        int denom = a->count - VISIBLE;
        int ty = track_y + (track_h - th) * a->top / (denom > 0 ? denom : 1);
        c_rect(c, c->w - 5, ty, 4, th, C_MUTED);
    }
}

static void draw_browse_bottom(App *a, Canvas *c) {
    c_clear(c, C_BG);

    c_rect(c, 0, 0, c->w, 48, C_CARD);
    c_text(c, 10, 6, "YOU ARE HERE", C_MUTED, 1);
    c_text_clip(c, 10, 19, c->w - 20, a->cwd, C_FG, 1);
    c_text(c, 10, 34, "SD card only. Not the system memory.", C_MUTED, 1);
    c_rect(c, 0, 48, c->w, 1, C_LINE);

    // warning card
    c_round_rect(c, 6, 54, c->w - 12, 50, 6, C_RED_D);
    warn_mark(c, 26, 62, 33, C_RED);
    c_text(c, 48, 60, "WARNING", C_RED, 1);
    c_text(c, 48, 72, "Do not delete important", C_FG, 1);
    c_text(c, 48, 84, "files. It can mess up", C_FG, 1);
    c_text(c, 48, 96, "your Nintendo 3DS.", C_RED, 1);

    // selection card
    c_round_rect(c, 6, 110, c->w - 12, 68, 6, C_CARD);
    c_text(c, 14, 116, "SELECTED", C_MUTED, 1);
    if (a->count > 0) {
        Entry *e = &a->list[a->sel];
        char info[64];
        text_center_clip(c, c->w / 2, 130, c->w - 32, e->name, e->risk ? C_RED : C_FG);
        if (e->is_dir) snprintf(info, sizeof info, "folder");
        else size_text(info, sizeof info, e->size);
        text_center_clip(c, c->w / 2, 144, c->w - 32, info, C_MUTED);
        if (e->risk) {
            text_center_clip(c, c->w / 2, 160, c->w - 32, "System folder. Your games live here.", C_YEL);
        } else if (e->is_dir) {
            text_center_clip(c, c->w / 2, 160, c->w - 32, "A opens this folder.", C_MUTED);
        } else {
            text_center_clip(c, c->w / 2, 160, c->w - 32, "A asks before it deletes.", C_MUTED);
        }
    } else {
        c_text_center(c, c->w / 2, 136, "Nothing to select here.", C_MUTED, 1);
    }

    c_text(c, 10, 184, "B  one folder up", C_MUTED, 1);
    c_text(c, c->w - 10 - c_text_w("START  quit", 1), 184, "START  quit", C_MUTED, 1);
    c_text(c, 10, 196, "L / R  jump a page", C_MUTED, 1);

    if (a->status_time > 0.0f) {
        c_round_rect(c, 6, 210, c->w - 12, 26, 5, a->status_ok ? rgb565(18, 46, 28) : C_RED_D);
        c_text(c, 14, 218, a->status_ok ? "OK" : "NOT DELETED", a->status_ok ? C_GRN : C_RED, 1);
        c_text_clip(c, 54, 218, c->w - 66, a->status, C_FG, 1);
    } else {
        c_text_center(c, c->w / 2, 220, "Make a copy of your SD card today.", C_DIM, 1);
    }
}

static void draw_warn_top(Canvas *c) {
    c_clear(c, C_BG);
    warn_mark(c, c->w / 2, 22, 56, C_RED);
    c_text_center(c, c->w / 2, 90, "WARNING", C_RED, 2);

    c_text_center(c, c->w / 2, 118, "Make sure you're not deleting", C_FG, 1);
    c_text_center(c, c->w / 2, 130, "important files. It might mess", C_FG, 1);
    c_text_center(c, c->w / 2, 142, "up your Nintendo 3DS.", C_FG, 1);

    c_text_center(c, c->w / 2, 160, "Deleted files do not come back.", C_MUTED, 1);
    c_text_center(c, c->w / 2, 172, "Keep a copy of your SD card.", C_MUTED, 1);

    c_rect(c, 80, 192, c->w - 160, 1, C_LINE);
    c_text_center(c, c->w / 2, 204, "A  I understand        B  quit", C_FG, 1);
}

static void draw_warn_bottom(Canvas *c) {
    c_clear(c, C_BG);
    trash_icon(c, c->w / 2 - 62, 18, 22, C_RED);
    c_text(c, c->w / 2 - 34, 22, "3DS FILE ERASER", C_FG, 1);
    c_text_center(c, c->w / 2, 50, "This app deletes files on the SD card.", C_MUTED, 1);
    c_text_center(c, c->w / 2, 62, "It cannot change the system memory.", C_MUTED, 1);

    c_round_rect(c, 20, 86, c->w - 40, 92, 8, C_RED_D);
    c_text_center(c, c->w / 2, 96, "The warning:", C_RED, 1);
    c_text_center(c, c->w / 2, 112, "Do not delete important files.", C_FG, 1);
    c_text_center(c, c->w / 2, 124, "It can mess up your 3DS.", C_FG, 1);
    c_text_center(c, c->w / 2, 144, "A  I understand", C_FG, 1);
    c_text_center(c, c->w / 2, 158, "B  quit", C_FG, 1);

    c_text_center(c, c->w / 2, 202, "Needs a CFW, for example Luma3DS.", C_MUTED, 1);
    c_text_center(c, c->w / 2, 216, "v1.0", C_DIM, 1);
}

static void draw_confirm_top(App *a, Canvas *c) {
    draw_browse_top(a, c);

    int x = 24, y = 30, w = c->w - 48, h = 180;
    c_round_rect(c, x, y, w, h, 10, C_CARD);
    c_outline(c, x, y, w, h, 10, C_RED);

    c_text_center(c, c->w / 2, y + 12, "Delete this?", C_FG, 2);
    text_center_clip(c, c->w / 2, y + 40, w - 32, a->target_name, C_FG);

    c_text_center(c, c->w / 2, y + 62, a->target_dir ? "This folder goes away." : "This file goes away.",
                  C_MUTED, 1);
    c_text_center(c, c->w / 2, y + 76, "It cannot be undone.", C_MUTED, 1);

    if (a->target_risk) {
        c_text_center(c, c->w / 2, y + 96, a->target_dir ? "This is a system folder." : "This is a system file.",
                      C_RED, 1);
        c_text_center(c, c->w / 2, y + 108, a->target_dir ? "Your games and saves are inside." : "The system needs this file to start.",
                      C_RED, 1);
    } else {
        c_text_center(c, c->w / 2, y + 102, "Check the name. Then press Y.", C_MUTED, 1);
    }

    c_round_rect(c, x + 20, y + 120, w - 40, 30, 6, C_RED_D);
    c_text_center(c, c->w / 2, y + 131, "Y  DELETE", C_RED, 1);

    c_text_center(c, c->w / 2, y + 158, "B  cancel", C_MUTED, 1);
}

static void draw_confirm_bottom(App *a, Canvas *c) {
    c_clear(c, C_RED_D);
    c_text_center(c, c->w / 2, 14, "DELETE?", C_RED, 1);
    text_center_clip(c, c->w / 2, 40, c->w - 24, a->target_name, C_FG);
    c_text_center(c, c->w / 2, 62, a->target_dir ? "folder" : "file", C_MUTED, 1);

    c_text_center(c, c->w / 2, 92, "Make sure you're not deleting", C_FG, 1);
    c_text_center(c, c->w / 2, 104, "important files. It might mess", C_FG, 1);
    c_text_center(c, c->w / 2, 116, "up your Nintendo 3DS.", C_FG, 1);

    c_round_rect(c, 20, 140, c->w - 40, 26, 6, C_BG);
    c_text_center(c, c->w / 2, 150, "Y  delete          B  cancel", C_FG, 1);

    c_text_center(c, c->w / 2, 190, "Files do not go to a bin.", C_MUTED, 1);
    c_text_center(c, c->w / 2, 202, "A backup on a PC is the only way back.", C_MUTED, 1);
}

void app_draw_top(App *a, Canvas *c) {
    if (a->screen == SCR_WARN) draw_warn_top(c);
    else if (a->screen == SCR_CONFIRM) draw_confirm_top(a, c);
    else draw_browse_top(a, c);
}

void app_draw_bottom(App *a, Canvas *c) {
    if (a->screen == SCR_WARN) draw_warn_bottom(c);
    else if (a->screen == SCR_CONFIRM) draw_confirm_bottom(a, c);
    else draw_browse_bottom(a, c);
}
