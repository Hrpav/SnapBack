// config.cpp

#include "includes.h"

namespace
{
constexpr const char* kConfigFileName = "SnapBack.cfg";

std::string Trim(std::string value)
{
    auto isSpace = [](unsigned char ch) { return std::isspace(ch) != 0; };

    value.erase(value.begin(), std::find_if(value.begin(), value.end(), [&](char ch) {
        return !isSpace(static_cast<unsigned char>(ch));
    }));
    value.erase(std::find_if(value.rbegin(), value.rend(), [&](char ch) {
        return !isSpace(static_cast<unsigned char>(ch));
    }).base(), value.end());

    return value;
}

std::string ToLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::wstring Utf8ToWide(const std::string& value)
{
    if (value.empty())
    {
        return L"";
    }

    int length = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    if (length <= 0)
    {
        return std::wstring(value.begin(), value.end());
    }

    std::wstring result(static_cast<size_t>(length - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, result.data(), length);
    return result;
}

bool ParseBool(const std::string& value, bool fallback)
{
    std::string normalized = ToLower(Trim(value));
    if (normalized == "true" || normalized == "1" || normalized == "yes" || normalized == "on")
    {
        return true;
    }
    if (normalized == "false" || normalized == "0" || normalized == "no" || normalized == "off")
    {
        return false;
    }
    return fallback;
}

int ParseInt(const std::string& value, int fallback)
{
    try
    {
        size_t parsed = 0;
        int result = std::stoi(Trim(value), &parsed, 10);
        return parsed > 0 ? result : fallback;
    }
    catch (...)
    {
        return fallback;
    }
}

std::vector<std::wstring> ParseClassList(const std::string& value)
{
    std::vector<std::wstring> classes;
    size_t start = 0;

    while (start <= value.size())
    {
        size_t comma = value.find(',', start);
        std::string item = Trim(value.substr(start, comma == std::string::npos ? comma : comma - start));
        if (!item.empty())
        {
            classes.push_back(Utf8ToWide(item));
        }

        if (comma == std::string::npos)
        {
            break;
        }
        start = comma + 1;
    }

    return classes;
}

std::filesystem::path ConfigPath()
{
    wchar_t modulePath[MAX_PATH] = {};
    DWORD length = GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
    std::filesystem::path directory = length > 0
        ? std::filesystem::path(modulePath).parent_path()
        : std::filesystem::current_path();
    return directory / kConfigFileName;
}

void WriteDefaultConfig(const std::filesystem::path& path)
{
    std::ofstream file(path);
    file << "# SnapBack background utility\n";
    file << "# Runs hidden. Ctrl + double-click a normal app window to maximize it, then Ctrl + double-click again to restore it.\n";
    file << "# Set requireCtrlKey=false if you want plain double-clicks to trigger SnapBack.\n\n";
    file << "enabled=true\n";
    file << "singleInstance=true\n";
    file << "centerDefaultRestore=true\n";
    file << "ignoreSystemWindows=true\n";
    file << "requireCtrlKey=true\n\n";
    file << "# Used when a maximized window has no remembered floating position yet.\n";
    file << "defaultX=100\n";
    file << "defaultY=100\n";
    file << "defaultWidth=1000\n";
    file << "defaultHeight=650\n\n";
    file << "# 0 means use the Windows double-click setting.\n";
    file << "doubleClickTimeMs=0\n";
    file << "doubleClickPixelTolerance=0\n\n";
    file << "# Comma-separated Win32 class names that SnapBack should never toggle.\n";
    file << "ignoredClasses=Shell_TrayWnd,Shell_SecondaryTrayWnd,Progman,WorkerW\n";
}

void ApplySetting(AppConfig& config, const std::string& key, const std::string& value)
{
    std::string normalizedKey = ToLower(Trim(key));

    if (normalizedKey == "enabled")
    {
        config.enabled = ParseBool(value, config.enabled);
    }
    else if (normalizedKey == "singleinstance")
    {
        config.singleInstance = ParseBool(value, config.singleInstance);
    }
    else if (normalizedKey == "centerdefaultrestore")
    {
        config.centerDefaultRestore = ParseBool(value, config.centerDefaultRestore);
    }
    else if (normalizedKey == "ignoresystemwindows")
    {
        config.ignoreSystemWindows = ParseBool(value, config.ignoreSystemWindows);
    }
    else if (normalizedKey == "requirectrlkey")
    {
        config.requireCtrlKey = ParseBool(value, config.requireCtrlKey);
    }
    else if (normalizedKey == "defaultx")
    {
        config.defaultX = ParseInt(value, config.defaultX);
    }
    else if (normalizedKey == "defaulty")
    {
        config.defaultY = ParseInt(value, config.defaultY);
    }
    else if (normalizedKey == "defaultwidth")
    {
        config.defaultWidth = std::max(320, ParseInt(value, config.defaultWidth));
    }
    else if (normalizedKey == "defaultheight")
    {
        config.defaultHeight = std::max(220, ParseInt(value, config.defaultHeight));
    }
    else if (normalizedKey == "doubleclicktimems")
    {
        config.doubleClickTimeMs = std::max(0, ParseInt(value, config.doubleClickTimeMs));
    }
    else if (normalizedKey == "doubleclickpixeltolerance")
    {
        config.doubleClickPixelTolerance = std::max(0, ParseInt(value, config.doubleClickPixelTolerance));
    }
    else if (normalizedKey == "ignoredclasses")
    {
        std::vector<std::wstring> classes = ParseClassList(value);
        if (!classes.empty())
        {
            config.ignoredClasses = classes;
        }
    }
}
}

std::wstring GetConfigPath()
{
    return ConfigPath().wstring();
}

AppConfig LoadConfig()
{
    AppConfig config;
    std::filesystem::path path = ConfigPath();

    if (!std::filesystem::exists(path))
    {
        WriteDefaultConfig(path);
    }

    std::ifstream file(path);
    std::string line;

    while (std::getline(file, line))
    {
        std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#')
        {
            continue;
        }

        size_t separator = trimmed.find('=');
        if (separator == std::string::npos)
        {
            continue;
        }

        ApplySetting(config, trimmed.substr(0, separator), trimmed.substr(separator + 1));
    }

    return config;
}
