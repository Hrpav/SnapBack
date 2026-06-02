// snapback.cpp

#include "includes.h"

namespace
{
constexpr UINT WM_SNAPBACK_TOGGLE = WM_APP + 1;

AppConfig g_config;
HHOOK g_mouseHook = nullptr;
HWND g_messageWindow = nullptr;
std::unordered_map<HWND, RECT> g_savedFloatingRects;

DWORD g_lastClickTick = 0;
POINT g_lastClickPoint = {};
HWND g_lastClickWindow = nullptr;

RECT DefaultFloatingRect()
{
    RECT rect = {
        g_config.defaultX,
        g_config.defaultY,
        g_config.defaultX + g_config.defaultWidth,
        g_config.defaultY + g_config.defaultHeight
    };

    if (!g_config.centerDefaultRestore)
    {
        return rect;
    }

    RECT workArea = {};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0))
    {
        return rect;
    }

    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;
    rect.left = workArea.left + ((workArea.right - workArea.left) - width) / 2;
    rect.top = workArea.top + ((workArea.bottom - workArea.top) - height) / 2;
    rect.right = rect.left + width;
    rect.bottom = rect.top + height;
    return rect;
}

bool ClassNameEquals(HWND hwnd, const std::wstring& expected)
{
    wchar_t className[256] = {};
    GetClassNameW(hwnd, className, static_cast<int>(std::size(className)));
    return expected == className;
}

bool IsIgnoredClass(HWND hwnd)
{
    return std::any_of(g_config.ignoredClasses.begin(), g_config.ignoredClasses.end(), [&](const std::wstring& ignored) {
        return ClassNameEquals(hwnd, ignored);
    });
}

bool IsSystemWindow(HWND hwnd)
{
    if (!g_config.ignoreSystemWindows)
    {
        return false;
    }

    HWND shellWindow = GetShellWindow();
    if (hwnd == shellWindow || hwnd == GetDesktopWindow())
    {
        return true;
    }

    return IsIgnoredClass(hwnd);
}

HWND RootWindowFromPoint(POINT point)
{
    HWND hwnd = WindowFromPoint(point);
    if (!hwnd)
    {
        return nullptr;
    }

    return GetAncestor(hwnd, GA_ROOT);
}

bool IsToggleableWindow(HWND hwnd)
{
    if (!hwnd || hwnd == g_messageWindow)
    {
        return false;
    }
    if (!IsWindow(hwnd) || !IsWindowVisible(hwnd) || IsIconic(hwnd) || IsSystemWindow(hwnd))
    {
        return false;
    }

    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if ((style & WS_CHILD) != 0)
    {
        return false;
    }

    return (style & (WS_CAPTION | WS_THICKFRAME)) != 0;
}

bool IsConfiguredDoubleClick(HWND hwnd, POINT point, DWORD tick)
{
    DWORD doubleClickTime = g_config.doubleClickTimeMs > 0
        ? static_cast<DWORD>(g_config.doubleClickTimeMs)
        : GetDoubleClickTime();
    int tolerance = g_config.doubleClickPixelTolerance > 0
        ? g_config.doubleClickPixelTolerance
        : std::max(GetSystemMetrics(SM_CXDOUBLECLK), GetSystemMetrics(SM_CYDOUBLECLK));

    bool sameWindow = hwnd == g_lastClickWindow;
    bool fastEnough = g_lastClickTick != 0 && tick - g_lastClickTick <= doubleClickTime;
    bool closeEnough =
        std::abs(point.x - g_lastClickPoint.x) <= tolerance &&
        std::abs(point.y - g_lastClickPoint.y) <= tolerance;

    g_lastClickTick = tick;
    g_lastClickPoint = point;
    g_lastClickWindow = hwnd;

    return sameWindow && fastEnough && closeEnough;
}

void RestoreFloating(HWND hwnd)
{
    RECT rect = DefaultFloatingRect();
    auto saved = g_savedFloatingRects.find(hwnd);
    if (saved != g_savedFloatingRects.end())
    {
        rect = saved->second;
    }

    ShowWindow(hwnd, SW_RESTORE);
    SetWindowPos(
        hwnd,
        nullptr,
        rect.left,
        rect.top,
        rect.right - rect.left,
        rect.bottom - rect.top,
        SWP_NOZORDER | SWP_NOACTIVATE
    );
}

void ToggleWindow(HWND hwnd)
{
    if (!IsToggleableWindow(hwnd))
    {
        return;
    }

    if (IsZoomed(hwnd))
    {
        RestoreFloating(hwnd);
        return;
    }

    RECT rect = {};
    if (GetWindowRect(hwnd, &rect))
    {
        g_savedFloatingRects[hwnd] = rect;
    }

    ShowWindow(hwnd, SW_MAXIMIZE);
}

LRESULT CALLBACK MouseHookProc(int code, WPARAM wParam, LPARAM lParam)
{
    if (code == HC_ACTION && g_config.enabled && wParam == WM_LBUTTONDOWN)
    {
        if (!g_config.requireCtrlKey || (GetAsyncKeyState(VK_CONTROL) & 0x8000))
        {
            const MSLLHOOKSTRUCT* mouse = reinterpret_cast<const MSLLHOOKSTRUCT*>(lParam);
            HWND target = RootWindowFromPoint(mouse->pt);

            if (IsToggleableWindow(target) && IsConfiguredDoubleClick(target, mouse->pt, GetTickCount()))
            {
                g_lastClickTick = 0;
                PostMessageW(g_messageWindow, WM_SNAPBACK_TOGGLE, reinterpret_cast<WPARAM>(target), 0);
            }
        }
    }

    return CallNextHookEx(g_mouseHook, code, wParam, lParam);
}

LRESULT CALLBACK MessageWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_SNAPBACK_TOGGLE:
        ToggleWindow(reinterpret_cast<HWND>(wParam));
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

HWND CreateMessageWindow(HINSTANCE instance)
{
    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = MessageWndProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = L"SnapBackHiddenMessageWindow";

    if (!RegisterClassExW(&windowClass))
    {
        return nullptr;
    }

    return CreateWindowExW(
        0,
        windowClass.lpszClassName,
        L"SnapBack",
        0,
        0, 0, 0, 0,
        HWND_MESSAGE,
        nullptr,
        instance,
        nullptr
    );
}
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int)
{
    g_config = LoadConfig();

    HANDLE singleInstanceMutex = nullptr;
    if (g_config.singleInstance)
    {
        singleInstanceMutex = CreateMutexW(nullptr, TRUE, L"Local\\SnapBackSingleInstance");
        if (!singleInstanceMutex || GetLastError() == ERROR_ALREADY_EXISTS)
        {
            if (singleInstanceMutex)
            {
                CloseHandle(singleInstanceMutex);
            }
            return 0;
        }
    }

    g_messageWindow = CreateMessageWindow(instance);
    if (!g_messageWindow)
    {
        if (singleInstanceMutex)
        {
            CloseHandle(singleInstanceMutex);
        }
        return 1;
    }

    g_mouseHook = SetWindowsHookExW(WH_MOUSE_LL, MouseHookProc, instance, 0);
    if (!g_mouseHook)
    {
        DestroyWindow(g_messageWindow);
        if (singleInstanceMutex)
        {
            CloseHandle(singleInstanceMutex);
        }
        return 1;
    }

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    UnhookWindowsHookEx(g_mouseHook);
    if (singleInstanceMutex)
    {
        CloseHandle(singleInstanceMutex);
    }

    return static_cast<int>(msg.wParam);
}
