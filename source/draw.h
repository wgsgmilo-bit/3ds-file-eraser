// Tiny software drawing layer. Works on both the 3DS and the desktop preview.
#pragma once
#include <stdint.h>

typedef struct {
    uint16_t *px;
    int w, h;
} Canvas;

static inline uint16_t rgb565(int r, int g, int b) {
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

#define C_BLACK   rgb565(10, 10, 12)
#define C_WHITE   rgb565(255, 255, 255)
#define C_CYAN    rgb565(37, 244, 238)
#define C_PINK    rgb565(254, 44, 85)
#define C_GREY    rgb565(150, 150, 158)
#define C_DARK    rgb565(26, 26, 30)
#define C_PANEL   rgb565(20, 20, 24)

void c_clear(Canvas *c, uint16_t color);
void c_px(Canvas *c, int x, int y, uint16_t color);
void c_blend(Canvas *c, int x, int y, uint16_t color, int alpha);
void c_rect(Canvas *c, int x, int y, int w, int h, uint16_t color);
void c_rect_blend(Canvas *c, int x, int y, int w, int h, uint16_t color, int alpha);
void c_round_rect(Canvas *c, int x, int y, int w, int h, int r, uint16_t color);
void c_round_rect_blend(Canvas *c, int x, int y, int w, int h, int r, uint16_t color, int alpha);
void c_outline(Canvas *c, int x, int y, int w, int h, int r, uint16_t color);
void c_disc(Canvas *c, int cx, int cy, int r, uint16_t color);
void c_ring(Canvas *c, int cx, int cy, int r, int thick, uint16_t color);
void c_arc(Canvas *c, int cx, int cy, int r, int thick, int a0, int a1, uint16_t color);
void c_line(Canvas *c, int x0, int y0, int x1, int y1, uint16_t color);
void c_grad_v(Canvas *c, int x, int y, int w, int h, uint16_t top, uint16_t bottom);
void c_grad_h(Canvas *c, int x, int y, int w, int h, uint16_t left, uint16_t right);
void c_bitmap(Canvas *c, int x, int y, int size, const uint16_t *src, int src_size);
void c_bitmap_scaled(Canvas *c, int x, int y, int w, int h, const uint16_t *src, int src_size);

void c_text(Canvas *c, int x, int y, const char *s, uint16_t color, int scale);
void c_text_blend(Canvas *c, int x, int y, const char *s, uint16_t color, int scale, int alpha);
int c_text_w(const char *s, int scale);
void c_text_center(Canvas *c, int cx, int y, const char *s, uint16_t color, int scale);
void c_text_clip(Canvas *c, int x, int y, int maxw, const char *s, uint16_t color, int scale);
void c_text_wrap(Canvas *c, int x, int y, int maxw, int max_lines, const char *s, uint16_t color, int scale);

void c_heart(Canvas *c, int cx, int cy, int s, uint16_t color);
void c_bubble(Canvas *c, int cx, int cy, int s, uint16_t color);
void c_share(Canvas *c, int cx, int cy, int s, uint16_t color);

uint16_t c_lerp565(uint16_t a, uint16_t b, int t);
void c_count(char *buf, int buflen, long n);
