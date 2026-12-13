// 3DS File Eraser: file browser and delete screens.
// This file has no 3DS headers, so the same code runs in the PC preview.
#pragma once
#include <stdint.h>
#include "draw.h"

#define BTN_UP    0x001
#define BTN_DOWN  0x002
#define BTN_LEFT  0x004
#define BTN_RIGHT 0x008
#define BTN_A     0x010
#define BTN_B     0x020
#define BTN_X     0x040
#define BTN_Y     0x080
#define BTN_L     0x100
#define BTN_R     0x200
#define BTN_START 0x400

// The SD card. The PC preview compiles the same code with another root.
#ifndef ERASER_ROOT
#define ERASER_ROOT "sdmc:/"
#endif

#define ENTRY_MAX 200
#define NAME_MAX_  256
#define PATH_MAX_  768
#define VISIBLE     9

typedef struct {
    char path[PATH_MAX_];
    char name[NAME_MAX_];
    int is_dir;
    int risk;
    unsigned long long size;
} Entry;

enum { SCR_WARN = 0, SCR_BROWSE = 1, SCR_CONFIRM = 2 };

typedef struct {
    char cwd[PATH_MAX_];
    Entry list[ENTRY_MAX];
    int count;
    int sel;
    int top;
    int screen;
    int quit;
    int loaded;
    char status[192];
    int status_ok;
    float status_time;
    char target[PATH_MAX_];
    char target_name[NAME_MAX_];
    int target_dir;
    int target_risk;
} App;

void app_init(App *a);
void app_update(App *a, float dt);
void app_input(App *a, uint32_t pressed);
void app_draw_top(App *a, Canvas *c);
void app_draw_bottom(App *a, Canvas *c);
