#include "window.h"

#include <stdbool.h>

#include "utils.h"

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

void window_init(Window* window, int width, int height, const char* title) {
    window->should_quit = false;

    const char* CLASS_NAME = "ZAWINDOW";
    HINSTANCE hinstance = GetModuleHandle(NULL);
    
    WNDCLASSEX wc = {0};

    wc.lpfnWndProc = window_proc;
    wc.hInstance = hinstance;
    wc.lpszClassName = CLASS_NAME;
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;

    RegisterClassEx(&wc);

    RECT rect = {0, 0, width, height};
    AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, false, 0);

    HWND hwnd = CreateWindowEx(
        0,
        CLASS_NAME,
        title,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        NULL,
        NULL,
        hinstance,
        window
    );

    if (hwnd == NULL) {
        return;
    }

    ShowWindow(hwnd, SW_SHOW);

    SetTimer(hwnd, 1, 16, NULL);
}

void window_deinit(Window* window) {
    DestroyWindow(window->hwnd);
}

void window_process_events(Window* window) {
    MSG msg = {0};
    while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    if (msg.message == WM_QUIT) {
        window->should_quit = true;
    }
}

void rb_init(RenderBuffer* rb, int width, int height) {
    rb->width = width;
    rb->height = height;

    rb->pixels = calloc(width * height, sizeof(uint32_t));

    ZeroMemory(&rb->bmi, sizeof(BITMAPINFO));
    rb->bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    rb->bmi.bmiHeader.biWidth = width;
    rb->bmi.bmiHeader.biHeight = -height;  // Negative for top-down bitmap
    rb->bmi.bmiHeader.biPlanes = 1;
    rb->bmi.bmiHeader.biBitCount = 32;
    rb->bmi.bmiHeader.biCompression = BI_RGB;
}

void rb_deinit(RenderBuffer* rb) {
    free(rb->pixels);
}

void rb_draw(RenderBuffer* rb, HWND hwnd) {
    HDC hdc = GetDC(hwnd);
    
    SetDIBitsToDevice(hdc,
                      0, 0,                    // Destination x, y
                      rb->width, rb->height,   // Width, height
                      0, 0,                    // Source x, y
                      0,                       // Start scan line
                      rb->height,              // Number of scan lines
                      rb->pixels,
                      &rb->bmi,
                      DIB_RGB_COLORS);
    
    ReleaseDC(hwnd, hdc);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    Window* window = NULL;
    
    if (msg == WM_CREATE) {
        CREATESTRUCT* cs = (CREATESTRUCT*)lparam;
        window = (Window*)(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)window);
    } else {
        window = (Window*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    switch (msg) {
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
        case WM_TIMER: {
            InvalidateRect(hwnd, NULL, false);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps = {0};
            BeginPaint(hwnd, &ps);
            rb_draw(&window->rb, hwnd);
            EndPaint(hwnd, &ps);
            return 0;
        }
        default: {
            return DefWindowProc(hwnd, msg, wparam, lparam);
        }
    }
}

