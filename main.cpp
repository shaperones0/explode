#ifndef UNICODE
#define UNICODE
#endif 

#pragma comment(lib, "winmm.lib")

#include <stdio.h>
#include <math.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

#include "bin.h"

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
HBITMAP bitmaps[image_count];

int drawW = 0, drawH = 0, offsetX = 0, offsetY = 0;

int currentFrame = 0;

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR pCmdLine, int nCmdShow) {
//int WINAPI main() {
    //HINSTANCE hInstance = GetModuleHandle(NULL);

    // load bitmap
    for (int i = 0; i < image_count; i++) {
        // skip the BITMAPFILEHEADER (14 bytes) to point to the BITMAPINFOHEADER
        BITMAPINFOHEADER* pbmih = (BITMAPINFOHEADER*)(images + (i * image_size1) + 14);

        // find the start of the actual pixels by skipping the whole file header
        void* pPixels = (void*)(images + (i * image_size1) + 14 + pbmih->biSize);

        //pbmih->biHeight *= -1;
        HDC hdc = GetDC(NULL);
        bitmaps[i] = CreateDIBitmap(hdc, pbmih, CBM_INIT, pPixels, (BITMAPINFO*)pbmih, DIB_RGB_COLORS);
        ReleaseDC(NULL, hdc);
        //bitmaps[i] = CreateBitmap(32, 32, 1, 32, pPixels);
    }

    // rects
    const int scrW = GetSystemMetrics(SM_CXSCREEN), scrH = GetSystemMetrics(SM_CYSCREEN);
    const float zoom = 1.5f;
    
    drawW = (int)(scrW * zoom);
    drawH = (int)(scrH * zoom);

    // Calculate the offset to keep it centered
    offsetX = (scrW - drawW) / 2;
    offsetY = (scrH - drawH) / 2;

    // Register the window class.
    const wchar_t CLASS_NAME[] = L"Sample Window Class";

    //WNDCLASS wc = { };

    //wc.lpfnWndProc = WindowProc;
    //wc.hInstance = hInstance;
    //wc.lpszClassName = CLASS_NAME;

    //RegisterClass(&wc);

    WNDCLASSEXW wcex = {};

    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WindowProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = 0;
    //wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_EXPLODE));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    //wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_EXPLODE);
    wcex.lpszClassName = CLASS_NAME;
    //wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    RegisterClassExW(&wcex);

    // Create the window.
    HWND hwnd = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        CLASS_NAME,
        L"explode",
        WS_POPUP,// | WS_THICKFRAME | WS_SYSMENU | WS_MAXIMIZEBOX | WS_MINIMIZEBOX,

        // Size and position
        0, 0, scrW, scrH,
        //rectBm.left, rectBm.top, rectBm.

        NULL, NULL, hInstance, NULL
    );

    if (hwnd == NULL) {
        return 0;
    }

    SetLayeredWindowAttributes(hwnd, RGB(63, 63, 0), 0, LWA_COLORKEY);

    //the sound
    PlaySound((LPCWSTR)explosion_wav, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);

    ShowWindow(hwnd, nCmdShow);

    // Inside main, after ShowWindow:
    SetTimer(hwnd, 1, 75, NULL); // 50ms = 20fps

    // Run the message loop.
    MSG msg = { };
    
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    // Cleanup bitmaps
    for (int i = 0; i < image_count; i++) {
        DeleteObject(bitmaps[i]);
    }

    return 0;
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    //printf("Bouyes %d\n", uMsg);

    switch (uMsg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    case WM_TIMER: 
        currentFrame++;
        if (currentFrame >= image_count + 13) {
            DestroyWindow(hwnd);
        }
        else {
            InvalidateRect(hwnd, NULL, 0);
        }
        return 0;
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rect;
        HBRUSH hBrush;

        GetClientRect(hwnd, &rect);
        hBrush = CreateSolidBrush(RGB(63, 63, 0));
        FillRect(hdc, &rect, hBrush);
        DeleteObject(hBrush);
        
        return 1; //we handled it
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc;
        

        hdc = BeginPaint(hwnd, &ps);

        if (currentFrame < image_count) {
            HBITMAP hOldBitmap;
            BITMAP bm = {};
            HDC hBitmapDC;

            hBitmapDC = CreateCompatibleDC(hdc);
            hOldBitmap = (HBITMAP)SelectObject(hBitmapDC, bitmaps[currentFrame]);

            // display
            GetObject(bitmaps[currentFrame], sizeof(BITMAP), &bm);

            SetStretchBltMode(hdc, COLORONCOLOR);
            StretchBlt(
                hdc, offsetX, offsetY, drawW, drawH,
                hBitmapDC, 0, 0, 32, 32, 
                SRCCOPY
            );

            // Delete the temporary bitmap DC
            SelectObject(hBitmapDC, hOldBitmap);
            DeleteDC(hBitmapDC);
        }
        

        EndPaint(hwnd, &ps);
    } return 0;
    
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

