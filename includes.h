// includes for snapback

#pragma once

#ifndef UNICODE
#define UNICODE
#endif

#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

struct AppConfig
{
    bool enabled = true;
    bool singleInstance = true;
    bool centerDefaultRestore = true;
    bool ignoreSystemWindows = true;
    bool requireCtrlKey = true;
    int defaultX = 100;
    int defaultY = 100;
    int defaultWidth = 1000;
    int defaultHeight = 650;
    int doubleClickTimeMs = 0;
    int doubleClickPixelTolerance = 0;
    std::vector<std::wstring> ignoredClasses = {
        L"Shell_TrayWnd",
        L"Shell_SecondaryTrayWnd",
        L"Progman",
        L"WorkerW"
    };
};

AppConfig LoadConfig();
std::wstring GetConfigPath();
