#include <3ds.h>
#include <stdint.h>

#include "app.h"
#include "draw.h"

static uint16_t top_px[400 * 240];
static uint16_t bot_px[320 * 240];

// The 3DS screens are portrait panels turned 90 degrees: the framebuffer is
// 240 pixels wide and 400 (top) or 320 (bottom) tall. Each screen column
// goes into one buffer row, bottom pixel first.
static void blit_rotated(const uint16_t *src, int w, int h, uint16_t *fb) {
    for (int x = 0; x < w; x++) {
        const uint16_t *col = src + x;
        uint16_t *dst = fb + x * 240;
        for (int y = 0; y < h; y++)
            dst[239 - y] = col[y * w];
    }
}

static uint16_t *lock_fb(gfxScreen_t screen, gfx3dSide_t side) {
    uint16_t *fb = NULL;
    for (int attempt = 0; attempt < 3 && !fb; attempt++) {
        fb = (uint16_t *)gfxGetFramebuffer(screen, side, NULL, NULL);
        if (!fb) gspWaitForVBlank();
    }
    return fb;
}

static void present(const Canvas *top, const Canvas *bot) {
    uint16_t *tfb = lock_fb(GFX_TOP, GFX_LEFT);
    uint16_t *bfb = lock_fb(GFX_BOTTOM, GFX_LEFT);
    if (tfb) blit_rotated(top->px, top->w, top->h, tfb);
    if (bfb) blit_rotated(bot->px, bot->w, bot->h, bfb);
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();
}

static App app;

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    gfxInitDefault();
    gfxSetScreenFormat(GFX_TOP, GSP_RGB565_OES);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_RGB565_OES);
    gfxSwapBuffersGpu();
    gspWaitForVBlank();

    Canvas top = { top_px, 400, 240 };
    Canvas bot = { bot_px, 320, 240 };

    app_init(&app);

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();

        uint32_t pressed = 0;
        if (down & KEY_DUP) pressed |= BTN_UP;
        if (down & KEY_DDOWN) pressed |= BTN_DOWN;
        if (down & KEY_DLEFT) pressed |= BTN_LEFT;
        if (down & KEY_DRIGHT) pressed |= BTN_RIGHT;
        if (down & KEY_A) pressed |= BTN_A;
        if (down & KEY_B) pressed |= BTN_B;
        if (down & KEY_X) pressed |= BTN_X;
        if (down & KEY_Y) pressed |= BTN_Y;
        if (down & KEY_L) pressed |= BTN_L;
        if (down & KEY_R) pressed |= BTN_R;
        if (down & KEY_START) pressed |= BTN_START;

        app_input(&app, pressed);
        if (app.quit) break;
        app_update(&app, 1.0f / 60.0f);

        app_draw_top(&app, &top);
        app_draw_bottom(&app, &bot);
        present(&top, &bot);
    }

    gfxExit();
    return 0;
}
