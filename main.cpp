#ifndef UNICODE
#define UNICODE
#endif 

#pragma comment(lib, "winmm.lib")

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "bin.h"
#include "resource.h"

HBITMAP g_bitmaps[image_count];
HBRUSH  g_hbgBrush;
int g_drawW, g_drawH, g_offsetX, g_offsetY;
int g_currentStep = 0;
const int g_frameStart = 1, g_frameEnd = image_count + 7;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow) {
    
    HDC hScreenDC = GetDC(NULL);
    for (int i = 0; i < image_count; i++) {
        BITMAPINFOHEADER* pbmih = (BITMAPINFOHEADER*)(images + (i * image_size1) + 14);
        void* pPixels = (void*)(images + (i * image_size1) + 14 + pbmih->biSize);
        g_bitmaps[i] = CreateDIBitmap(hScreenDC, pbmih, CBM_INIT, pPixels, (BITMAPINFO*)pbmih, DIB_RGB_COLORS);
    }
    ReleaseDC(NULL, hScreenDC);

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

    PlaySound((LPCWSTR)explosion_wav, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    ShowWindow(hwnd, nCmdShow);
    SetTimer(hwnd, 1, 95, NULL);

    MSG msg = { };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    for (int i = 0; i < image_count; i++) DeleteObject(g_bitmaps[i]);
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
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        //offset
        const int curFrame = g_currentStep - g_frameStart;
        if (0 <= curFrame and curFrame < image_count) {
            HDC hBitmapDC = CreateCompatibleDC(hdc);
            HGDIOBJ hOld = SelectObject(hBitmapDC, g_bitmaps[curFrame]);

            SetStretchBltMode(hdc, COLORONCOLOR);
            StretchBlt(
                hdc, g_offsetX, g_offsetY, g_drawW, g_drawH,
                hBitmapDC, 0, 0, 32, 32,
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
