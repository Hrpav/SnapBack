// snapback.cpp

#include <windows.h>

// --- State ---
static bool  g_isMaximized   = false;
static RECT  g_floatingRect  = {100, 100, 900, 600}; // default floating rect
static bool  g_hadFloating   = false;                 // did we start from a real floating pos?

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        // Capture initial window rect as floating rect
        RECT rc;
        GetWindowRect(hwnd, &rc);

        // Check if we launched already maximized
        if (IsZoomed(hwnd))
        {
            g_isMaximized  = true;
            g_hadFloating  = false; // no prior floating pos
        }
        else
        {
            g_floatingRect = rc;
            g_hadFloating  = true;
            g_isMaximized  = false;
        }
        return 0;
    }

    case WM_LBUTTONDBLCLK:
    {
        if (!g_isMaximized)
        {
            // --- Save current floating position before maximizing ---
            RECT rc;
            GetWindowRect(hwnd, &rc);
            g_floatingRect = rc;
            g_hadFloating  = true;

            // Maximize (NOT fullscreen: keeps title bar & taskbar visible)
            ShowWindow(hwnd, SW_MAXIMIZE);
            g_isMaximized = true;
        }
        else
        {
            // --- Restore to floating ---
            ShowWindow(hwnd, SW_RESTORE);

            if (g_hadFloating)
            {
                // Restore to last known floating rect
                SetWindowPos(
                    hwnd, nullptr,
                    g_floatingRect.left,
                    g_floatingRect.top,
                    g_floatingRect.right  - g_floatingRect.left,
                    g_floatingRect.bottom - g_floatingRect.top,
                    SWP_NOZORDER | SWP_NOACTIVATE
                );
            }
            else
            {
                // No prior floating pos → use a sensible default
                int cx = GetSystemMetrics(SM_CXSCREEN);
                int cy = GetSystemMetrics(SM_CYSCREEN);
                int w  = 800, h = 500;
                SetWindowPos(
                    hwnd, nullptr,
                    (cx - w) / 2, (cy - h) / 2, w, h,
                    SWP_NOZORDER | SWP_NOACTIVATE
                );
            }

            g_isMaximized = false;
        }
        return 0;
    }

    // Keep g_isMaximized in sync if the user uses the title bar buttons
    case WM_SIZE:
    {
        if (wParam == SIZE_MAXIMIZED)
        {
            g_isMaximized = true;
        }
        else if (wParam == SIZE_RESTORED)
        {
            // Only count as "floating" if it was us who restored it,
            // or the user dragged the window manually.
            if (g_isMaximized)
            {
                // Restored via title-bar button — save current rect next time
                g_isMaximized = false;
            }
        }
        return 0;
    }

    // Also track when user manually moves/resizes the window
    case WM_EXITSIZEMOVE:
    {
        if (!IsZoomed(hwnd))
        {
            RECT rc;
            GetWindowRect(hwnd, &rc);
            g_floatingRect = rc;
            g_hadFloating  = true;
        }
        return 0;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        // Fill background
        RECT clientRc;
        GetClientRect(hwnd, &clientRc);
        HBRUSH bg = CreateSolidBrush(RGB(30, 30, 30));
        FillRect(hdc, &clientRc, bg);
        DeleteObject(bg);

        // Draw instructions
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(200, 200, 200));

        const wchar_t* line1 = L"Double-click anywhere to toggle Maximized / Floating";
        const wchar_t* line2 = L"(Uses SW_MAXIMIZE — keeps taskbar visible, not F11 fullscreen)";

        RECT r1 = clientRc; r1.top = clientRc.bottom / 2 - 30;
        RECT r2 = clientRc; r2.top = clientRc.bottom / 2 + 5;

        DrawTextW(hdc, line1, -1, &r1, DT_CENTER | DT_SINGLELINE);
        DrawTextW(hdc, line2, -1, &r2, DT_CENTER | DT_SINGLELINE);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    // Register window class — must have CS_DBLCLKS to receive WM_LBUTTONDBLCLK
    WNDCLASSEXW wc      = {};
    wc.cbSize           = sizeof(wc);
    wc.style            = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS; // <-- key flag!
    wc.lpfnWndProc      = WndProc;
    wc.hInstance        = hInstance;
    wc.hCursor          = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground    = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName    = L"DblClickToggleWnd";
    wc.hIcon            = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm          = LoadIcon(nullptr, IDI_APPLICATION);

    if (!RegisterClassExW(&wc))
    {
        MessageBoxW(nullptr, L"RegisterClassEx failed!", L"Error", MB_ICONERROR);
        return 1;
    }

    // Create window at a nice floating default position
    HWND hwnd = CreateWindowExW(
        0,
        L"DblClickToggleWnd",
        L"Double-Click Maximizer",
        WS_OVERLAPPEDWINDOW,
        100, 100, 800, 500,
        nullptr, nullptr,
        hInstance, nullptr
    );

    if (!hwnd)
    {
        MessageBoxW(nullptr, L"CreateWindowEx failed!", L"Error", MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Standard message loop
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}