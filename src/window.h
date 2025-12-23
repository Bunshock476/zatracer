#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <cglm/cglm.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

typedef struct RenderBuffer {
    BITMAPINFO bmi;
    uint32_t* pixels;  // ARGB format: 0xAARRGGBB
    int width;
    int height;
} RenderBuffer;

void rb_init(RenderBuffer* rb, int width, int height);
void rb_deinit(RenderBuffer* rb);
void rb_draw(RenderBuffer* rb, HWND hwnd);

typedef struct Window {
    HWND hwnd;
    bool should_quit;
    RenderBuffer rb;
} Window;

void window_init(Window* window, int width, int height, const char* title);
void window_deinit(Window* window);
void window_process_events(Window* window);

