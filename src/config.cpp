#include "config.hpp"
#include "strutil.hpp"

namespace TigleSnap {

static void TrimWhitespace(wchar_t* str) {
    if (!str) return;
    wchar_t* start = str;
    while (*start == L' ' || *start == L'\t') ++start;
    size_t len = StrLen(start);
    while (len > 0 && (start[len - 1] == L' ' || start[len - 1] == L'\t')) {
        --len;
    }
    if (start != str) {
        for (size_t i = 0; i < len; ++i) {
            str[i] = start[i];
        }
    }
    str[len] = L'\0';
}

static UINT ParseVirtualKey(const wchar_t* token) {
    if (!token || token[0] == L'\0') return 0;

    if (token[1] == L'\0') {
        wchar_t ch = ToUpperAscii(token[0]);
        if ((ch >= L'0' && ch <= L'9') || (ch >= L'A' && ch <= L'Z')) {
            return static_cast<UINT>(ch);
        }
        return 0;
    }

    if (token[0] == L'F' || token[0] == L'f') {
        int fn = ParseInt(token + 1);
        if (fn >= 1 && fn <= 24) {
            return static_cast<UINT>(VK_F1 + (fn - 1));
        }
    }

    if (StrEqI(token, L"PrtScn") || StrEqI(token, L"PrintScreen") || StrEqI(token, L"Snapshot")) {
        return VK_SNAPSHOT;
    }
    if (StrEqI(token, L"Space")) return VK_SPACE;
    if (StrEqI(token, L"Insert")) return VK_INSERT;
    if (StrEqI(token, L"Home")) return VK_HOME;
    if (StrEqI(token, L"End")) return VK_END;

    return 0;
}

static bool ParseHotkeyString(const wchar_t* spec, UINT* outMods, UINT* outVk) {
    if (!spec || spec[0] == L'\0') return false;

    wchar_t buf[64] = {};
    StrCopy(buf, _countof(buf), spec);

    UINT mods = 0;
    UINT vk = 0;
    wchar_t* p = buf;
    while (*p != L'\0') {
        wchar_t* sep = p;
        while (*sep != L'\0' && *sep != L'+') ++sep;
        bool hasMore = (*sep == L'+');
        *sep = L'\0';

        TrimWhitespace(p);
        if (StrEqI(p, L"Ctrl") || StrEqI(p, L"Control")) {
            mods |= MOD_CONTROL;
        } else if (StrEqI(p, L"Alt")) {
            mods |= MOD_ALT;
        } else if (StrEqI(p, L"Shift")) {
            mods |= MOD_SHIFT;
        } else if (StrEqI(p, L"Win")) {
            mods |= MOD_WIN;
        } else if (*p != L'\0') {
            vk = ParseVirtualKey(p);
        }

        p = hasMore ? (sep + 1) : sep;
    }

    if (mods == 0 || vk == 0) return false;
    *outMods = mods;
    *outVk = vk;
    return true;
}

static bool GetIniPath(wchar_t* outPath, size_t outCount) {
    if (!outPath || outCount == 0) return false;
    DWORD len = GetModuleFileNameW(nullptr, outPath, static_cast<DWORD>(outCount));
    if (len == 0 || len >= outCount) return false;

    wchar_t* lastSlash = StrFindLast(outPath, L'\\');
    if (!lastSlash) return false;
    StrCopy(lastSlash + 1, outCount - static_cast<size_t>((lastSlash + 1) - outPath), L"TigleSnap.ini");
    return true;
}

void LoadConfig(AppConfig* cfg) {
    if (!cfg) return;
    *cfg = AppConfig{};

    wchar_t iniPath[MAX_PATH] = {};
    if (!GetIniPath(iniPath, MAX_PATH)) return;

    if (GetFileAttributesW(iniPath) == INVALID_FILE_ATTRIBUTES) {
        return;
    }

    wchar_t hotkeyBuf[64] = {};
    GetPrivateProfileStringW(L"TigleSnap", L"Hotkey", L"Alt+1", hotkeyBuf, _countof(hotkeyBuf), iniPath);
    UINT mods = 0;
    UINT vk = 0;
    if (ParseHotkeyString(hotkeyBuf, &mods, &vk)) {
        cfg->hotkeyModifiers = mods;
        cfg->hotkeyVk = vk;
        StrCopy(cfg->hotkeyLabel, _countof(cfg->hotkeyLabel), hotkeyBuf);
    }

    wchar_t areaHotkeyBuf[64] = {};
    GetPrivateProfileStringW(L"TigleSnap", L"AreaHotkey", L"Alt+2", areaHotkeyBuf, _countof(areaHotkeyBuf), iniPath);
    if (ParseHotkeyString(areaHotkeyBuf, &mods, &vk)) {
        cfg->areaHotkeyModifiers = mods;
        cfg->areaHotkeyVk = vk;
        StrCopy(cfg->areaHotkeyLabel, _countof(cfg->areaHotkeyLabel), areaHotkeyBuf);
    }

    wchar_t repeatHotkeyBuf[64] = {};
    GetPrivateProfileStringW(L"TigleSnap", L"RepeatHotkey", L"Alt+3", repeatHotkeyBuf, _countof(repeatHotkeyBuf), iniPath);
    if (ParseHotkeyString(repeatHotkeyBuf, &mods, &vk)) {
        cfg->repeatHotkeyModifiers = mods;
        cfg->repeatHotkeyVk = vk;
        StrCopy(cfg->repeatHotkeyLabel, _countof(cfg->repeatHotkeyLabel), repeatHotkeyBuf);
    }

    GetPrivateProfileStringW(L"TigleSnap", L"SaveFolder", L"", cfg->saveFolder, _countof(cfg->saveFolder), iniPath);
    TrimWhitespace(cfg->saveFolder);

    wchar_t fmtBuf[16] = {};
    GetPrivateProfileStringW(L"TigleSnap", L"Format", L"png", fmtBuf, _countof(fmtBuf), iniPath);
    TrimWhitespace(fmtBuf);
    if (StrEqI(fmtBuf, L"jpg") || StrEqI(fmtBuf, L"jpeg")) {
        StrCopy(cfg->imageFormat, _countof(cfg->imageFormat), L"jpg");
    } else {
        StrCopy(cfg->imageFormat, _countof(cfg->imageFormat), L"png");
    }

    cfg->playSound = (GetPrivateProfileIntW(L"TigleSnap", L"Sound", 1, iniPath) != 0);
    cfg->prefixAppName = (GetPrivateProfileIntW(L"TigleSnap", L"PrefixAppName", 1, iniPath) != 0);
    cfg->saveToFile = (GetPrivateProfileIntW(L"TigleSnap", L"SaveToFile", 1, iniPath) != 0);
    cfg->clientOnly = (GetPrivateProfileIntW(L"TigleSnap", L"ClientOnly", 0, iniPath) != 0);
    cfg->includeCursor = (GetPrivateProfileIntW(L"TigleSnap", L"IncludeCursor", 0, iniPath) != 0);

    wchar_t fbBuf[16] = {};
    GetPrivateProfileStringW(L"TigleSnap", L"VisualFeedback", L"flash", fbBuf, _countof(fbBuf), iniPath);
    TrimWhitespace(fbBuf);
    if (StrEqI(fbBuf, L"balloon")) {
        cfg->visualFeedback = VisualFeedback::Balloon;
    } else if (StrEqI(fbBuf, L"none")) {
        cfg->visualFeedback = VisualFeedback::None;
    } else {
        cfg->visualFeedback = VisualFeedback::Flash;
    }
}

bool SaveConfigBool(const wchar_t* key, bool value) {
    if (!key) return false;
    wchar_t iniPath[MAX_PATH] = {};
    if (!GetIniPath(iniPath, MAX_PATH)) return false;

    return WritePrivateProfileStringW(L"TigleSnap", key, value ? L"1" : L"0", iniPath) == TRUE;
}

} // namespace TigleSnap
