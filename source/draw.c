#include "draw.h"
#include "font8.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

uint16_t c_lerp565(uint16_t a, uint16_t b, int t) {
    int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    int r = ar + (br - ar) * t / 255;
    int g = ag + (bg - ag) * t / 255;
    int bl = ab + (bb - ab) * t / 255;
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

void c_clear(Canvas *c, uint16_t color) {
    int n = c->w * c->h;
    for (int i = 0; i < n; i++) c->px[i] = color;
}

void c_px(Canvas *c, int x, int y, uint16_t color) {
    if ((unsigned)x < (unsigned)c->w && (unsigned)y < (unsigned)c->h)
        c->px[y * c->w + x] = color;
}

void c_blend(Canvas *c, int x, int y, uint16_t color, int alpha) {
    if (alpha <= 0) return;
    if (alpha >= 255) { c_px(c, x, y, color); return; }
    if ((unsigned)x >= (unsigned)c->w || (unsigned)y >= (unsigned)c->h) return;
    c->px[y * c->w + x] = c_lerp565(c->px[y * c->w + x], color, alpha);
}

void c_rect(Canvas *c, int x, int y, int w, int h, uint16_t color) {
    int x0 = clampi(x, 0, c->w), x1 = clampi(x + w, 0, c->w);
    int y0 = clampi(y, 0, c->h), y1 = clampi(y + h, 0, c->h);
    for (int yy = y0; yy < y1; yy++) {
        uint16_t *row = c->px + yy * c->w;
        for (int xx = x0; xx < x1; xx++) row[xx] = color;
    }
}

void c_rect_blend(Canvas *c, int x, int y, int w, int h, uint16_t color, int alpha) {
    if (alpha <= 0) return;
    if (alpha >= 255) { c_rect(c, x, y, w, h, color); return; }
    int x0 = clampi(x, 0, c->w), x1 = clampi(x + w, 0, c->w);
    int y0 = clampi(y, 0, c->h), y1 = clampi(y + h, 0, c->h);
    for (int yy = y0; yy < y1; yy++)
        for (int xx = x0; xx < x1; xx++)
            c->px[yy * c->w + xx] = c_lerp565(c->px[yy * c->w + xx], color, alpha);
}

void c_round_rect(Canvas *c, int x, int y, int w, int h, int r, uint16_t color) {
    c_round_rect_blend(c, x, y, w, h, r, color, 255);
}

void c_round_rect_blend(Canvas *c, int x, int y, int w, int h, int r, uint16_t color, int alpha) {
    if (w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    c_rect_blend(c, x + r, y, w - 2 * r, h, color, alpha);
    c_rect_blend(c, x, y + r, r, h - 2 * r, color, alpha);
    c_rect_blend(c, x + w - r, y + r, r, h - 2 * r, color, alpha);
    for (int dy = 0; dy < r; dy++) {
        for (int dx = 0; dx < r; dx++) {
            float d = sqrtf((float)((r - dx) * (r - dx) + (r - dy) * (r - dy)));
            if (d <= (float)r) {
                c_blend(c, x + dx, y + dy, color, alpha);
                c_blend(c, x + w - 1 - dx, y + dy, color, alpha);
                c_blend(c, x + dx, y + h - 1 - dy, color, alpha);
                c_blend(c, x + w - 1 - dx, y + h - 1 - dy, color, alpha);
            }
        }
    }
}

void c_outline(Canvas *c, int x, int y, int w, int h, int r, uint16_t color) {
    c_round_rect(c, x, y, w, 2, r, color);
    c_round_rect(c, x, y + h - 2, w, 2, r, color);
    c_round_rect(c, x, y + 2, 2, h - 4, r, color);
    c_round_rect(c, x + w - 2, y + 2, 2, h - 4, r, color);
}

void c_disc(Canvas *c, int cx, int cy, int r, uint16_t color) {
    for (int dy = -r; dy <= r; dy++) {
        int span = (int)(sqrtf((float)(r * r - dy * dy)) + 0.5f);
        c_rect(c, cx - span, cy + dy, span * 2 + 1, 1, color);
    }
}

void c_ring(Canvas *c, int cx, int cy, int r, int thick, uint16_t color) {
    int inner = r - thick;
    for (int dy = -r; dy <= r; dy++) {
        int outer_span = (int)(sqrtf((float)(r * r - dy * dy)) + 0.5f);
        if (inner > 0 && abs(dy) < inner) {
            int inner_span = (int)(sqrtf((float)(inner * inner - dy * dy)) + 0.5f);
            c_rect(c, cx - outer_span, cy + dy, outer_span - inner_span, 1, color);
            c_rect(c, cx + inner_span + 1, cy + dy, outer_span - inner_span, 1, color);
        } else {
            c_rect(c, cx - outer_span, cy + dy, outer_span * 2 + 1, 1, color);
        }
    }
}

void c_arc(Canvas *c, int cx, int cy, int r, int thick, int a0, int a1, uint16_t color) {
    // angles in degrees, 0 = up, clockwise
    float step = 1.0f / (float)(r > 0 ? r : 1);
    for (float a = (float)a0; a <= (float)a1; a += step) {
        float rad = (a - 90.0f) * 3.14159265f / 180.0f;
        for (int t = 0; t < thick; t++) {
            int x = cx + (int)(cosf(rad) * (float)(r - t) + 0.5f);
            int y = cy + (int)(sinf(rad) * (float)(r - t) + 0.5f);
            c_px(c, x, y, color);
        }
    }
}

void c_line(Canvas *c, int x0, int y0, int x1, int y1, uint16_t color) {
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        c_px(c, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void c_grad_v(Canvas *c, int x, int y, int w, int h, uint16_t top, uint16_t bottom) {
    for (int i = 0; i < h; i++) {
        int t = h <= 1 ? 0 : i * 255 / (h - 1);
        c_rect(c, x, y + i, w, 1, c_lerp565(top, bottom, t));
    }
}

void c_grad_h(Canvas *c, int x, int y, int w, int h, uint16_t left, uint16_t right) {
    for (int i = 0; i < w; i++) {
        int t = w <= 1 ? 0 : i * 255 / (w - 1);
        c_rect(c, x + i, y, 1, h, c_lerp565(left, right, t));
    }
}

void c_bitmap(Canvas *c, int x, int y, int size, const uint16_t *src, int src_size) {
    c_bitmap_scaled(c, x, y, size, size, src, src_size);
}

void c_bitmap_scaled(Canvas *c, int x, int y, int w, int h, const uint16_t *src, int src_size) {
    if (w <= 0 || h <= 0) return;
    for (int yy = 0; yy < h; yy++) {
        int sy = yy * src_size / h;
        for (int xx = 0; xx < w; xx++) {
            int sx = xx * src_size / w;
            c_blend(c, x + xx, y + yy, src[sy * src_size + sx], 255);
        }
    }
}

static const uint8_t *glyph(char ch) {
    int i = (unsigned char)ch;
    if (i < 32 || i > 127) i = '?';
    return font8x8[i];
}

void c_text(Canvas *c, int x, int y, const char *s, uint16_t color, int scale) {
    c_text_blend(c, x, y, s, color, scale, 255);
}

void c_text_blend(Canvas *c, int x, int y, const char *s, uint16_t color, int scale, int alpha) {
    if (scale < 1) scale = 1;
    int cx = x;
    for (const char *p = s; *p; p++) {
        const uint8_t *g = glyph(*p);
        for (int row = 0; row < 8; row++) {
            uint8_t bits = g[row];
            for (int col = 0; col < 8; col++) {
                if (bits & (1u << col)) {
                    if (scale == 1) c_blend(c, cx + col, y + row, color, alpha);
                    else c_rect_blend(c, cx + col * scale, y + row * scale, scale, scale, color, alpha);
                }
            }
        }
        cx += 8 * scale;
    }
}

int c_text_w(const char *s, int scale) {
    if (scale < 1) scale = 1;
    return (int)strlen(s) * 8 * scale;
}

void c_text_center(Canvas *c, int cx, int y, const char *s, uint16_t color, int scale) {
    c_text(c, cx - c_text_w(s, scale) / 2, y, s, color, scale);
}

void c_text_clip(Canvas *c, int x, int y, int maxw, const char *s, uint16_t color, int scale) {
    char buf[128];
    int max_chars = maxw / (8 * (scale < 1 ? 1 : scale));
    if (max_chars <= 0) return;
    if (max_chars > 127) max_chars = 127;
    int n = (int)strlen(s);
    if (n <= max_chars) {
        c_text(c, x, y, s, color, scale);
        return;
    }
    memcpy(buf, s, (size_t)(max_chars - 3));
    buf[max_chars - 3] = '.';
    buf[max_chars - 2] = '.';
    buf[max_chars - 1] = '.';
    buf[max_chars] = 0;
    c_text(c, x, y, buf, color, scale);
}

void c_text_wrap(Canvas *c, int x, int y, int maxw, int max_lines, const char *s, uint16_t color, int scale) {
    int max_chars = maxw / (8 * (scale < 1 ? 1 : scale));
    if (max_chars <= 0) return;
    int line = 0, col = 0;
    int cx = x, cy = y;
    char word[64];
    int wi = 0;
    for (const char *p = s;; p++) {
        int end = (*p == 0);
        if (*p == ' ' || end) {
            if (wi > 0) {
                if (col + wi + (col > 0 ? 1 : 0) > max_chars) {
                    line++;
                    col = 0;
                    cx = x;
                    cy += 9 * scale;
                    if (line >= max_lines) return;
                }
                if (col > 0) { cx += 8 * scale; col++; }
                word[wi] = 0;
                c_text(c, cx, cy, word, color, scale);
                cx += wi * 8 * scale;
                col += wi;
                wi = 0;
            }
            if (end) break;
        } else if (wi < 63) {
            word[wi++] = *p;
        }
    }
}

void c_heart(Canvas *c, int cx, int cy, int s, uint16_t color) {
    int r = s / 4;
    c_disc(c, cx - r, cy - r / 2, r, color);
    c_disc(c, cx + r, cy - r / 2, r, color);
    int h = s / 2 + 2;
    for (int i = 0; i < h; i++) {
        int span = s - (i * s) / h;
        if (span < 1) break;
        c_rect(c, cx - span / 2, cy + i, span, 1, color);
    }
}

void c_bubble(Canvas *c, int cx, int cy, int s, uint16_t color) {
    int w = s, h = s * 3 / 4;
    c_round_rect(c, cx - w / 2, cy - h / 2, w, h, 3, color);
    c_rect(c, cx - w / 4, cy + h / 2 - 1, w / 3, 2, color);
    c_rect(c, cx - w / 4 - 1, cy + h / 2 + 1, w / 4, 2, color);
}

void c_share(Canvas *c, int cx, int cy, int s, uint16_t color) {
    int h = s / 2;
    for (int i = 0; i < h; i++) {          // arrow head, tip at the top
        int span = i + 1;
        c_rect(c, cx - span, cy - h / 2 + i, span * 2, 1, color);
    }
    c_rect(c, cx - 1, cy, 3, s / 2 - 2, color);           // stem
    c_rect(c, cx - s / 3, cy + s / 2 - 3, s / 3, 3, color);  // tray
    c_rect(c, cx + 1, cy + s / 2 - 3, s / 3, 3, color);
}

void c_count(char *buf, int buflen, long n) {
    if (n >= 1000000) snprintf(buf, (size_t)buflen, "%.1fM", (double)n / 1000000.0);
    else if (n >= 1000) snprintf(buf, (size_t)buflen, "%.1fK", (double)n / 1000.0);
    else snprintf(buf, (size_t)buflen, "%ld", n);
}
