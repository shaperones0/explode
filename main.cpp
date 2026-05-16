#ifndef UNICODE
#define UNICODE
#endif 

#pragma comment(lib, "winmm.lib")

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "resource.h"

const int g_imageCount = 17;
const int g_imageWidth = 71;
const int g_imageHeight = 100;
HBITMAP g_bitmaps[g_imageCount];
HBRUSH  g_hbgBrush;
int g_drawW, g_drawH, g_offsetX, g_offsetY;
int g_currentStep = 0;
const int g_frameStart = 1, g_frameEnd = g_imageCount + 5;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow) {
    for (int i = 0; i < g_imageCount; i++) {
        g_bitmaps[i] = (HBITMAP)LoadImage(
            hInstance,
            MAKEINTRESOURCE(IDB_BITMAP1 + i),
            IMAGE_BITMAP,
            0, 0,
            LR_CREATEDIBSECTION
        );

        if (g_bitmaps[i] == NULL) {
            wchar_t msg[128];
            wsprintf(msg, L"Failed to load Bitmap %d!", i);
            MessageBox(NULL, msg, L"Error", MB_OK);
            return 0;
        }
    }
    
    const int scrW = GetSystemMetrics(SM_CXSCREEN);
    const int scrH = GetSystemMetrics(SM_CYSCREEN);
    const float zoom = 1.5f;

    g_drawW = (int)(scrW * zoom);
    g_drawH = (int)(scrH * zoom);
    g_offsetX = (scrW - g_drawW) / 2;
    g_offsetY = (scrH - g_drawH) / 2;
    g_hbgBrush = CreateSolidBrush(RGB(63, 63, 0));

    HICON hMainIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));

    WNDCLASSEXW wcex = { sizeof(WNDCLASSEX) };
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WindowProc;
    wcex.hInstance = hInstance;
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = g_hbgBrush;
    wcex.lpszClassName = L"ExplodeClass";
    wcex.hIcon = hMainIcon;
    wcex.hIconSm = hMainIcon;
    RegisterClassExW(&wcex);

    HWND hwnd = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        L"ExplodeClass", L"explode", WS_POPUP,
        0, 0, scrW, scrH,
        NULL, NULL, hInstance, NULL
    );

    if (!hwnd) return 0;

    SetLayeredWindowAttributes(hwnd, RGB(63, 63, 0), 0, LWA_COLORKEY);

    PlaySound(MAKEINTRESOURCE(IDR_WAVE1), hInstance, SND_RESOURCE | SND_ASYNC | SND_NODEFAULT);
    ShowWindow(hwnd, nCmdShow);
    SetTimer(hwnd, 1, 95, NULL);

    MSG msg = { };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    for (int i = 0; i < g_imageCount; i++) DeleteObject(g_bitmaps[i]);
    DeleteObject(g_hbgBrush);

    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_TIMER:
        g_currentStep++;
        
        if (g_currentStep >= g_frameEnd) {
            DestroyWindow(hwnd);
        }
        else {
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        //offset
        const int curFrame = g_currentStep - g_frameStart;
        if (0 <= curFrame and curFrame < g_imageCount) {
            HDC hBitmapDC = CreateCompatibleDC(hdc);
            HGDIOBJ hOld = SelectObject(hBitmapDC, g_bitmaps[curFrame]);

            SetStretchBltMode(hdc, COLORONCOLOR);
            StretchBlt(
                hdc, g_offsetX, g_offsetY, g_drawW, g_drawH,
                hBitmapDC, 0, 0, g_imageWidth, g_imageHeight,
                SRCCOPY
            );

            SelectObject(hBitmapDC, hOld);
            DeleteDC(hBitmapDC);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
