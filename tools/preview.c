// PC preview: draws the same screens as the 3DS app and writes PPM frames.
// gcc -DERASER_ROOT='"/tmp/demo/"' -o build/preview tools/preview.c source/app.c source/draw.c -lm
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app.h"

static uint16_t top_px[400 * 240];
static uint16_t bot_px[320 * 240];

static void write_ppm(const char *path, const Canvas *c) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "cannot write %s\n", path);
        return;
    }
    fprintf(f, "P6\n%d %d\n255\n", c->w, c->h);
    for (int i = 0; i < c->w * c->h; i++) {
        uint16_t p = c->px[i];
        int r = (p >> 11) & 31, g = (p >> 5) & 63, b = p & 31;
        unsigned char rgb[3] = {
            (unsigned char)((r * 255 + 15) / 31),
            (unsigned char)((g * 255 + 31) / 63),
            (unsigned char)((b * 255 + 15) / 31),
        };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "out";
    Canvas top = { top_px, 400, 240 };
    Canvas bot = { bot_px, 320, 240 };
    static App app;

    app_init(&app);

    app_draw_top(&app, &top);
    app_draw_bottom(&app, &bot);
    char path[512];
    snprintf(path, sizeof path, "%s/01-warning-top.ppm", out);
    write_ppm(path, &top);
    snprintf(path, sizeof path, "%s/01-warning-bottom.ppm", out);
    write_ppm(path, &bot);

    app_input(&app, BTN_A);   // accept the warning
    app_draw_top(&app, &top);
    app_draw_bottom(&app, &bot);
    snprintf(path, sizeof path, "%s/02-browse-top.ppm", out);
    write_ppm(path, &top);
    snprintf(path, sizeof path, "%s/02-browse-bottom.ppm", out);
    write_ppm(path, &bot);

    // land on a .firm file to show the red SYSTEM row and the confirm screen
    for (int i = 0; i < app.count; i++) {
        if (strcmp(app.list[i].name, "boot.firm") == 0) app.sel = i;
    }
    app_input(&app, BTN_A);
    app_draw_top(&app, &top);
    app_draw_bottom(&app, &bot);
    snprintf(path, sizeof path, "%s/03-confirm-top.ppm", out);
    write_ppm(path, &top);
    snprintf(path, sizeof path, "%s/03-confirm-bottom.ppm", out);
    write_ppm(path, &bot);

    printf("root %s, %d entries, screen %d\n", ERASER_ROOT, app.count, app.screen);
    return 0;
}
