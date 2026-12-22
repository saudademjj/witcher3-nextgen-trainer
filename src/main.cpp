#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <dwmapi.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cwctype>
#include <ctime>
#include "database.h"
#include "trainer_core.hpp"

using namespace Gdiplus;

// Dark Witcher Palette
static const COLORREF CLR_BG         = RGB(17, 20, 27);   // #11141B
static const COLORREF CLR_HEADER     = RGB(23, 27, 36);   // #171B24
static const COLORREF CLR_CARD       = RGB(25, 30, 40);   // #191E28
static const COLORREF CLR_INPUT      = RGB(20, 24, 32);   // #141820
static const COLORREF CLR_BTN        = RGB(35, 42, 56);   // #232A38
static const COLORREF CLR_BTN_DOWN   = RGB(48, 58, 76);   // #303A4C
static const COLORREF CLR_BORDER     = RGB(46, 56, 74);   // #2E384A
static const COLORREF CLR_GOLD       = RGB(224, 185, 74); // #E0B94A
static const COLORREF CLR_GOLD_DARK  = RGB(56, 45, 22);   // #382D16
static const COLORREF CLR_CRIMSON    = RGB(168, 32, 32);  // #A82020
static const COLORREF CLR_CRIMSON_DN = RGB(135, 22, 22);
static const COLORREF CLR_TEXT       = RGB(232, 238, 247);
static const COLORREF CLR_MUTED      = RGB(148, 163, 184);
static const COLORREF CLR_GREEN      = RGB(34, 197, 94);
static const COLORREF CLR_AMBER      = RGB(245, 158, 11);

enum {
    ID_TIMER_SCAN = 100,
    ID_BTN_RECONNECT = 101,
    ID_BTN_ENABLE_CONSOLE = 102,
    ID_CMB_CONSOLE_KEY = 103,
    ID_CMB_SEND_MODE = 104,

    // Custom Tab Buttons
    ID_TAB_BTN_0 = 110,
    ID_TAB_BTN_1 = 111,
    ID_TAB_BTN_2 = 112,
    ID_TAB_BTN_3 = 113,

    // Toggle pill switches (Tab 0)
    ID_CHK_BASE = 200, // 200..212

    // One-Click Presets & Memory Controls (Tab 0)
    ID_BTN_ONECLICK_GOD = 230,
    ID_BTN_ONECLICK_COMBAT,
    ID_BTN_ONECLICK_RICH,
    ID_BTN_ONECLICK_RESET,
    ID_CMB_MEM_SLOT,
    ID_BTN_MEM_SAVE,
    ID_BTN_MEM_LOAD,
    ID_BTN_MEM_SYNC_NOW,
    ID_CHK_AUTO_RESTORE,

    // Numeric / Quick actions (Tab 0)
    ID_EDT_MONEY = 250, ID_BTN_ADD_MONEY, ID_BTN_REM_MONEY,
    ID_EDT_LEVEL, ID_BTN_SET_LEVEL, ID_BTN_LEVELUP,
    ID_EDT_EXP, ID_BTN_ADD_EXP,
    ID_EDT_SP, ID_BTN_ADD_SP,
    ID_EDT_SPEED, ID_BTN_SET_SPEED,
    ID_EDT_TIME, ID_BTN_SET_TIME,
    ID_BTN_HEAL, ID_BTN_REPAIR, ID_BTN_KILLALL,
    ID_BTN_MUTATIONS, ID_BTN_GWENT_ALL, ID_BTN_GWENT_WIN,
    ID_BTN_SHOW_FT, ID_BTN_BESTIARY, ID_BTN_SCHEMATICS, ID_BTN_KEYS,
    ID_BTN_TP_PROLOG, ID_BTN_TP_NOVIGRAD, ID_BTN_TP_SKELLIGE, ID_BTN_TP_KAER,

    // Tab 1: Items
    ID_CMB_ITEM_CAT = 300,
    ID_EDT_ITEM_SEARCH,
    ID_EDT_ITEM_QTY,
    ID_LV_ITEMS,
    ID_BTN_ITEM_EXEC_NOW,
    ID_BTN_ITEM_ADD_QUEUE,
    ID_BTN_ITEM_IMPORT_CSV,
    ID_PIC_ITEM_PREVIEW,
    ID_LBL_ITEM_TITLE,
    ID_LBL_ITEM_DETAIL,

    // Tab 2: NPCs / Bosses
    ID_CMB_NPC_CAT = 350,
    ID_EDT_NPC_SEARCH,
    ID_EDT_NPC_QTY,
    ID_EDT_NPC_DIST,
    ID_CHK_NPC_HOSTILE,
    ID_LV_NPCS,
    ID_BTN_NPC_EXEC_NOW,
    ID_BTN_NPC_ADD_QUEUE,
    ID_BTN_NPC_IMPORT_CSV,
    ID_BTN_PRESET_WILDHUNT,
    ID_BTN_PRESET_HOS_BOSS,
    ID_BTN_PRESET_BAW_VAMP,
    ID_PIC_NPC_PREVIEW,
    ID_LBL_NPC_TITLE,
    ID_LBL_NPC_DETAIL,

    // Tab 3: Custom Console
    ID_EDT_CUSTOM_CMD = 400,
    ID_BTN_CUSTOM_EXEC,
    ID_BTN_CUSTOM_QUEUE,
    ID_EDT_LOG_FULL,

    // Persistent Right Panel: Batch Queue
    ID_LV_QUEUE = 500,
    ID_BTN_Q_PRESET_WOLF,
    ID_BTN_Q_PRESET_NEXTGEN,
    ID_BTN_Q_REMOVE,
    ID_BTN_Q_CLEAR,
    ID_BTN_Q_COPY,
    ID_BTN_Q_EXECUTE,
    ID_EDT_MINI_LOG
};

struct ToggleDef {
    std::wstring label;
    std::wstring cmdOn;
    std::wstring cmdOff;
    bool state;
};

struct QueueItem {
    std::wstring type;
    std::wstring name;
    std::wstring command;
};

// Globals
HINSTANCE g_hInst = nullptr;
HWND g_hMain = nullptr;
HFONT g_hFont = nullptr, g_hFontBold = nullptr, g_hFontTitle = nullptr, g_hFontSmall = nullptr;
HBRUSH g_brBg = nullptr, g_brHeader = nullptr, g_brCard = nullptr, g_brInput = nullptr;
ULONG_PTR g_gdiToken = 0;

Bitmap* g_bmpItemAtlas = nullptr;
Bitmap* g_bmpNpcAtlas = nullptr;
HIMAGELIST g_imlItems = nullptr;
HIMAGELIST g_imlNpcs = nullptr;
HBITMAP g_hCurItemPreview = nullptr;
HBITMAP g_hCurNpcPreview = nullptr;

int g_activeTab = 0;
bool g_autoRestore = true;
bool g_npcHostile = true;

HWND g_hLblStatus = nullptr, g_hCmbConsoleKey = nullptr, g_hCmbSendMode = nullptr;
HWND g_hCmbMemSlot = nullptr, g_hChkAutoRestore = nullptr;
std::vector<HWND> g_tabPages[4];

std::vector<ToggleDef> g_toggles;
std::vector<DbEntry> g_items, g_filteredItems;
std::vector<DbEntry> g_npcs, g_filteredNpcs;
std::vector<QueueItem> g_queue;

HWND g_hLvItems = nullptr, g_hCmbItemCat = nullptr, g_hEdtItemSearch = nullptr, g_hEdtItemQty = nullptr;
HWND g_hPicItemPreview = nullptr, g_hLblItemTitle = nullptr, g_hLblItemDetail = nullptr;

HWND g_hLvNpcs = nullptr, g_hCmbNpcCat = nullptr, g_hEdtNpcSearch = nullptr, g_hEdtNpcQty = nullptr, g_hEdtNpcDist = nullptr, g_hChkNpcHostile = nullptr;
HWND g_hPicNpcPreview = nullptr, g_hLblNpcTitle = nullptr, g_hLblNpcDetail = nullptr;

HWND g_hEdtCustomCmd = nullptr, g_hEdtLogFull = nullptr;
HWND g_hLvQueue = nullptr, g_hLblQueueTitle = nullptr, g_hEdtMiniLog = nullptr;

DWORD g_gamePid = 0;
HWND g_gameHwnd = nullptr;
std::wstring g_gameExePath;
bool g_wasConnected = false;

// Helpers
std::wstring ToLowerW(const std::wstring& s) {
    std::wstring r = s;
    std::transform(r.begin(), r.end(), r.begin(), [](wchar_t c) { return (wchar_t)towlower(c); });
    return r;
}
std::wstring TrimW(const std::wstring& s) {
    size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return L"";
    size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}
std::wstring Utf8ToWide(const std::string& str) {
    if (str.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), nullptr, 0);
    std::wstring out(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &out[0], n);
    return out;
}
std::string WideToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
    std::string out(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &out[0], n, nullptr, nullptr);
    return out;
}
std::wstring GetExeDir() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p(buf);
    size_t pos = p.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? p.substr(0, pos) : L".";
}
std::wstring GetWndTextW(HWND h) {
    int len = GetWindowTextLengthW(h);
    if (len <= 0) return L"";
    std::wstring s(len + 1, 0);
    GetWindowTextW(h, &s[0], len + 1);
    s.resize(len);
    return s;
}

void AppendLog(const std::wstring& msg) {
    time_t now = time(nullptr);
    struct tm t{};
    localtime_s(&t, &now);
    wchar_t buf[32];
    swprintf_s(buf, L"[%02d:%02d:%02d] ", t.tm_hour, t.tm_min, t.tm_sec);
    std::wstring line = std::wstring(buf) + msg + L"\r\n";
    auto appendTo = [&](HWND hEdit) {
        if (!hEdit) return;
        int len = GetWindowTextLengthW(hEdit);
        if (len > 30000) { SetWindowTextW(hEdit, L""); len = 0; }
        SendMessageW(hEdit, EM_SETSEL, len, len);
        SendMessageW(hEdit, EM_REPLACESEL, FALSE, (LPARAM)line.c_str());
    };
    appendTo(g_hEdtMiniLog);
    appendTo(g_hEdtLogFull);
}

// ---------------------------------------------------------------------------
// GDI+ Atlas Loading & Thumbnail/Preview Extraction
// ---------------------------------------------------------------------------
HBITMAP ExtractTileBitmap(Bitmap* atlas, int index, int dstSize) {
    if (!atlas || index < 0) return nullptr;
    const int TILE = 128, COLS = 16;
    int sx = (index % COLS) * TILE, sy = (index / COLS) * TILE;
    if (sy + TILE > (int)atlas->GetHeight()) return nullptr;
    Bitmap dst(dstSize, dstSize, PixelFormat32bppARGB);
    Graphics g(&dst);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.Clear(Color(255, 20, 24, 32));
    g.DrawImage(atlas, Rect(0, 0, dstSize, dstSize), sx, sy, TILE, TILE, UnitPixel);
    HBITMAP hBmp = nullptr;
    dst.GetHBITMAP(Color(255, 20, 24, 32), &hBmp);
    return hBmp;
}

void InitArtworks() {
    std::wstring dir = GetExeDir() + L"\\assets\\";
    g_bmpItemAtlas = Bitmap::FromFile((dir + L"items_atlas.png").c_str());
    if (g_bmpItemAtlas && g_bmpItemAtlas->GetLastStatus() != Ok) { delete g_bmpItemAtlas; g_bmpItemAtlas = nullptr; }

    g_bmpNpcAtlas = Bitmap::FromFile((dir + L"npcs_atlas.png").c_str());
    if (g_bmpNpcAtlas && g_bmpNpcAtlas->GetLastStatus() != Ok) { delete g_bmpNpcAtlas; g_bmpNpcAtlas = nullptr; }

    const int THUMB = 32;
    g_imlItems = ImageList_Create(THUMB, THUMB, ILC_COLOR32, (int)g_items.size(), 16);
    if (g_bmpItemAtlas) {
        for (size_t i = 0; i < g_items.size(); ++i) {
            HBITMAP hb = ExtractTileBitmap(g_bmpItemAtlas, g_items[i].iconIndex, THUMB);
            if (hb) { ImageList_Add(g_imlItems, hb, nullptr); DeleteObject(hb); }
        }
    }
    g_imlNpcs = ImageList_Create(THUMB, THUMB, ILC_COLOR32, (int)g_npcs.size(), 16);
    if (g_bmpNpcAtlas) {
        for (size_t i = 0; i < g_npcs.size(); ++i) {
            HBITMAP hb = ExtractTileBitmap(g_bmpNpcAtlas, g_npcs[i].iconIndex, THUMB);
            if (hb) { ImageList_Add(g_imlNpcs, hb, nullptr); DeleteObject(hb); }
        }
    }
}

void UpdateItemPreview(int filteredIdx) {
    if (filteredIdx < 0 || filteredIdx >= (int)g_filteredItems.size()) return;
    const auto& it = g_filteredItems[filteredIdx];
    SetWindowTextW(g_hLblItemTitle, it.name.c_str());
    std::wstring det = L"分类：" + it.category + L"   |   代码：" + it.code + L"\r\n说明：" + it.note;
    SetWindowTextW(g_hLblItemDetail, det.c_str());
    if (g_bmpItemAtlas) {
        HBITMAP hb = ExtractTileBitmap(g_bmpItemAtlas, it.iconIndex, 96);
        if (hb) {
            SendMessageW(g_hPicItemPreview, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hb);
            if (g_hCurItemPreview) DeleteObject(g_hCurItemPreview);
            g_hCurItemPreview = hb;
        }
    }
}

void UpdateNpcPreview(int filteredIdx) {
    if (filteredIdx < 0 || filteredIdx >= (int)g_filteredNpcs.size()) return;
    const auto& it = g_filteredNpcs[filteredIdx];
    SetWindowTextW(g_hLblNpcTitle, it.name.c_str());
    std::wstring det = L"分类：" + it.category + L"   |   代码：" + it.code + L"\r\n说明：" + it.note;
    SetWindowTextW(g_hLblNpcDetail, det.c_str());
    if (g_bmpNpcAtlas) {
        HBITMAP hb = ExtractTileBitmap(g_bmpNpcAtlas, it.iconIndex, 96);
        if (hb) {
            SendMessageW(g_hPicNpcPreview, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hb);
            if (g_hCurNpcPreview) DeleteObject(g_hCurNpcPreview);
            g_hCurNpcPreview = hb;
        }
    }
}

// ---------------------------------------------------------------------------
// Process Detection & Command Bridge
// ---------------------------------------------------------------------------
struct EnumCtx { DWORD pid; HWND hwnd; };
BOOL CALLBACK EnumWinProc(HWND hwnd, LPARAM lParam) {
    EnumCtx* ctx = (EnumCtx*)lParam;
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid);
    if (pid == ctx->pid && IsWindowVisible(hwnd)) {
        wchar_t title[256] = {}; GetWindowTextW(hwnd, title, 255);
        if (wcslen(title) > 0) { ctx->hwnd = hwnd; return FALSE; }
    }
    return TRUE;
}

bool ExecuteCommandsInGame(const std::vector<std::wstring>& cmds, bool restoreTrainerFocus = true);

bool ScanForWitcher3(bool triggerAutoRestore = false) {
    g_gamePid = 0; g_gameHwnd = nullptr; g_gameExePath.clear(); SIZE_T memMB = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe{ sizeof(pe) };
        if (Process32FirstW(snap, &pe)) {
            do {
                if (ToLowerW(pe.szExeFile) == L"witcher3.exe") { g_gamePid = pe.th32ProcessID; break; }
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
    }
    if (g_gamePid != 0) {
        HANDLE hProc = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, g_gamePid);
        if (!hProc) hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, g_gamePid);
        if (hProc) {
            wchar_t pathBuf[MAX_PATH * 2] = {}; DWORD sz = MAX_PATH * 2;
            if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &sz)) g_gameExePath = pathBuf;
            PROCESS_MEMORY_COUNTERS pmc{};
            if (GetProcessMemoryInfo(hProc, &pmc, sizeof(pmc))) memMB = pmc.WorkingSetSize / (1024 * 1024);
            CloseHandle(hProc);
        }
        EnumCtx ctx{ g_gamePid, nullptr };
        EnumWindows(EnumWinProc, (LPARAM)&ctx);
        g_gameHwnd = ctx.hwnd;
    }

    bool connected = (g_gamePid != 0 && g_gameHwnd != nullptr);
    if (g_hLblStatus) {
        if (connected) {
            std::wstring dxTag = (ToLowerW(g_gameExePath).find(L"dx12") != std::wstring::npos) ? L"DX12" : L"DX11";
            std::wstring s = L"● 已连接 witcher3.exe (" + dxTag + L" · PID " + std::to_wstring(g_gamePid) +
                             L" · 内存 " + std::to_wstring(memMB) + L" MB)";
            SetWindowTextW(g_hLblStatus, s.c_str());
        } else if (g_gamePid != 0) {
            SetWindowTextW(g_hLblStatus, (L"◐ 检测到 witcher3.exe (PID " + std::to_wstring(g_gamePid) + L") 等待窗口...").c_str());
        } else {
            SetWindowTextW(g_hLblStatus, L"○ 未检测到 witcher3.exe（请先启动《巫师3》重制版）");
        }
        InvalidateRect(g_hLblStatus, nullptr, TRUE);
    }

    if (triggerAutoRestore && connected && !g_wasConnected && g_autoRestore) {
        std::vector<std::wstring> activeCmds;
        for (const auto& t : g_toggles) if (t.state) activeCmds.push_back(t.cmdOn);
        if (!activeCmds.empty()) {
            AppendLog(L"[记忆恢复] 游戏已连接，自动恢复 " + std::to_wstring(activeCmds.size()) + L" 项开关...");
            ExecuteCommandsInGame(activeCmds, false);
        }
    }
    g_wasConnected = connected;
    return connected;
}

bool EnableGeneralIni(const std::wstring& iniPath, std::wstring& outMsg) {
    std::ifstream in(iniPath.c_str(), std::ios::binary);
    if (!in.is_open()) { outMsg = L"无法打开文件：" + iniPath; return false; }
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    std::string patched = w3trainer::PatchGeneralIniContent(content);
    if (patched == content) {
        outMsg = L"general.ini 已开启 DBGConsoleOn=true，无需重复修改。"; return true;
    }
    // Keep the first backup: it is the only untouched copy.
    if (!CopyFileW(iniPath.c_str(), (iniPath + L".bak").c_str(), TRUE) && GetLastError() != ERROR_FILE_EXISTS) {
        outMsg = L"备份失败，未做任何修改：" + iniPath; return false;
    }
    std::ofstream out(iniPath.c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) { outMsg = L"写入失败（请检查只读属性或权限）：" + iniPath; return false; }
    out.write(patched.data(), (std::streamsize)patched.size()); out.close();
    outMsg = L"已成功开启 DBGConsoleOn=true（已备份 general.ini.bak）。\n若游戏正在运行，请重启一次游戏生效。";
    return true;
}

void HandleEnableConsoleClick() {
    std::wstring iniPath;
    if (!g_gameExePath.empty()) {
        std::wstring root = Utf8ToWide(w3trainer::ResolveWitcherRootFromExe(WideToUtf8(g_gameExePath)));
        if (!root.empty()) iniPath = root + L"\\bin\\config\\base\\general.ini";
    }
    if (iniPath.empty() || GetFileAttributesW(iniPath.c_str()) == INVALID_FILE_ATTRIBUTES) {
        OPENFILENAMEW ofn{ sizeof(ofn) }; wchar_t fileBuf[MAX_PATH] = L"general.ini";
        ofn.hwndOwner = g_hMain;
        ofn.lpstrFilter = L"general.ini\0general.ini\0INI (*.ini)\0*.ini\0All\0*.*\0";
        ofn.lpstrFile = fileBuf; ofn.nMaxFile = MAX_PATH;
        ofn.lpstrTitle = L"请选择《巫师3》目录下的 bin\\config\\base\\general.ini";
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
        if (!GetOpenFileNameW(&ofn)) return;
        iniPath = fileBuf;
    }
    std::wstring msg;
    bool ok = EnableGeneralIni(iniPath, msg);
    AppendLog(ok ? (L"[配置] " + iniPath + L" 已就绪") : (L"[配置失败] " + msg));
    MessageBoxW(g_hMain, msg.c_str(), ok ? L"控制台配置完成" : L"配置失败", ok ? MB_ICONINFORMATION : MB_ICONWARNING);
}

void SendScanKey(WORD scanCode, bool keyUp = false) {
    INPUT inp{}; inp.type = INPUT_KEYBOARD; inp.ki.wScan = scanCode;
    inp.ki.dwFlags = KEYEVENTF_SCANCODE | (keyUp ? KEYEVENTF_KEYUP : 0);
    SendInput(1, &inp, sizeof(INPUT));
}
void TapScanKey(WORD scanCode, int holdMs = 35) { SendScanKey(scanCode, false); Sleep(holdMs); SendScanKey(scanCode, true); }
void SendUnicodeText(const std::wstring& text) {
    std::vector<INPUT> inputs; inputs.reserve(text.size() * 2);
    for (wchar_t ch : text) {
        INPUT d{}; d.type = INPUT_KEYBOARD; d.ki.wScan = ch; d.ki.dwFlags = KEYEVENTF_UNICODE;
        inputs.push_back(d); d.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP; inputs.push_back(d);
    }
    if (!inputs.empty()) SendInput((UINT)inputs.size(), inputs.data(), sizeof(INPUT));
}
void CopyTextToClipboard(const std::wstring& text) {
    if (!OpenClipboard(g_hMain)) return;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hMem) { memcpy(GlobalLock(hMem), text.c_str(), bytes); GlobalUnlock(hMem); SetClipboardData(CF_UNICODETEXT, hMem); }
    CloseClipboard();
}
void SendCtrlV() {
    INPUT inp[4] = {};
    inp[0].type = INPUT_KEYBOARD; inp[0].ki.wVk = VK_CONTROL;
    inp[1].type = INPUT_KEYBOARD; inp[1].ki.wVk = 'V';
    inp[2].type = INPUT_KEYBOARD; inp[2].ki.wVk = 'V'; inp[2].ki.dwFlags = KEYEVENTF_KEYUP;
    inp[3].type = INPUT_KEYBOARD; inp[3].ki.wVk = VK_CONTROL; inp[3].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(4, inp, sizeof(INPUT));
}
bool FocusGameWindow(HWND hGame) {
    if (!IsWindow(hGame)) return false;
    if (IsIconic(hGame)) ShowWindow(hGame, SW_RESTORE);
    HWND hFore = GetForegroundWindow();
    DWORD curT = GetCurrentThreadId(), foreT = hFore ? GetWindowThreadProcessId(hFore, nullptr) : 0, gameT = GetWindowThreadProcessId(hGame, nullptr);
    if (foreT && foreT != curT) AttachThreadInput(foreT, curT, TRUE);
    if (gameT && gameT != curT) AttachThreadInput(gameT, curT, TRUE);
    SetForegroundWindow(hGame); BringWindowToTop(hGame); SetFocus(hGame);
    if (foreT && foreT != curT) AttachThreadInput(foreT, curT, FALSE);
    if (gameT && gameT != curT) AttachThreadInput(gameT, curT, FALSE);
    return true;
}

bool ExecuteCommandsInGame(const std::vector<std::wstring>& cmds, bool restoreTrainerFocus) {
    if (cmds.empty()) return false;
    if (!ScanForWitcher3(false)) {
        std::wstring joined; for (auto& c : cmds) joined += c + L"\r\n";
        CopyTextToClipboard(joined);
        AppendLog(L"[未连接] 已复制 " + std::to_wstring(cmds.size()) + L" 条命令到剪贴板。");
        MessageBoxW(g_hMain, L"未检测到 witcher3.exe 运行。\n\n命令已复制到剪贴板；游戏启动后可一键同步生效。", L"未连接到游戏", MB_ICONINFORMATION);
        return false;
    }
    int keySel = (int)SendMessageW(g_hCmbConsoleKey, CB_GETCURSEL, 0, 0);
    WORD consoleScan = (keySel == 1) ? 0x3C : ((keySel == 2) ? 0x3B : 0x29);
    bool useClipboard = ((int)SendMessageW(g_hCmbSendMode, CB_GETCURSEL, 0, 0) == 1);

    FocusGameWindow(g_gameHwnd);
    Sleep(200);
    TapScanKey(consoleScan, 40);
    Sleep(180);
    for (const auto& cmd : cmds) {
        if (cmd.empty()) continue;
        if (useClipboard) { CopyTextToClipboard(cmd); Sleep(30); SendCtrlV(); }
        else SendUnicodeText(cmd);
        Sleep(45); TapScanKey(0x1C, 35); Sleep(95);
        AppendLog(L"[已发送] " + cmd);
    }
    Sleep(80);
    TapScanKey(consoleScan, 40);
    if (restoreTrainerFocus) { Sleep(120); SetForegroundWindow(g_hMain); }
    return true;
}

// ---------------------------------------------------------------------------
// Persistent Memory System
// ---------------------------------------------------------------------------
std::wstring GetMemoryPath(int slot = 0) {
    std::wstring base = GetExeDir() + L"\\trainer_memory";
    if (slot > 0) base += L"_slot" + std::to_wstring(slot);
    return base + L".ini";
}
void RefreshQueueList();

void SaveMemory(int slot = 0) {
    std::ofstream out(GetMemoryPath(slot).c_str(), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return;
    auto writeKV = [&](const std::string& k, const std::wstring& v) { out << k << "=" << WideToUtf8(v) << "\n"; };
    writeKV("console_key", std::to_wstring((int)SendMessageW(g_hCmbConsoleKey, CB_GETCURSEL, 0, 0)));
    writeKV("send_mode", std::to_wstring((int)SendMessageW(g_hCmbSendMode, CB_GETCURSEL, 0, 0)));
    writeKV("auto_restore", g_autoRestore ? L"1" : L"0");
    writeKV("money", GetWndTextW(GetDlgItem(g_hMain, ID_EDT_MONEY)));
    writeKV("level", GetWndTextW(GetDlgItem(g_hMain, ID_EDT_LEVEL)));
    writeKV("exp", GetWndTextW(GetDlgItem(g_hMain, ID_EDT_EXP)));
    writeKV("sp", GetWndTextW(GetDlgItem(g_hMain, ID_EDT_SP)));
    writeKV("speed", GetWndTextW(GetDlgItem(g_hMain, ID_EDT_SPEED)));
    writeKV("time", GetWndTextW(GetDlgItem(g_hMain, ID_EDT_TIME)));
    writeKV("item_qty", GetWndTextW(g_hEdtItemQty));
    writeKV("npc_qty", GetWndTextW(g_hEdtNpcQty));
    writeKV("npc_dist", GetWndTextW(g_hEdtNpcDist));
    writeKV("npc_hostile", g_npcHostile ? L"1" : L"0");
    for (size_t i = 0; i < g_toggles.size(); ++i) writeKV("toggle_" + std::to_string(i), g_toggles[i].state ? L"1" : L"0");
    writeKV("queue_count", std::to_wstring(g_queue.size()));
    for (size_t i = 0; i < g_queue.size(); ++i) {
        writeKV("q_type_" + std::to_string(i), g_queue[i].type);
        writeKV("q_name_" + std::to_string(i), g_queue[i].name);
        writeKV("q_cmd_" + std::to_string(i), g_queue[i].command);
    }
    out.close();
}

bool LoadMemory(int slot = 0, bool applyTogglesToGame = false) {
    std::ifstream in(GetMemoryPath(slot).c_str(), std::ios::binary);
    if (!in.is_open()) return false;
    std::string line; int qCount = 0; std::vector<QueueItem> loadedQ;
    while (std::getline(in, line)) {
        size_t eq = line.find('='); if (eq == std::string::npos) continue;
        std::string k = line.substr(0, eq); std::wstring v = TrimW(Utf8ToWide(line.substr(eq + 1)));
        if (k == "console_key") SendMessageW(g_hCmbConsoleKey, CB_SETCURSEL, _wtoi(v.c_str()), 0);
        else if (k == "send_mode") SendMessageW(g_hCmbSendMode, CB_SETCURSEL, _wtoi(v.c_str()), 0);
        else if (k == "auto_restore") { g_autoRestore = (v == L"1"); InvalidateRect(g_hChkAutoRestore, nullptr, TRUE); }
        else if (k == "money") SetWindowTextW(GetDlgItem(g_hMain, ID_EDT_MONEY), v.c_str());
        else if (k == "level") SetWindowTextW(GetDlgItem(g_hMain, ID_EDT_LEVEL), v.c_str());
        else if (k == "exp") SetWindowTextW(GetDlgItem(g_hMain, ID_EDT_EXP), v.c_str());
        else if (k == "sp") SetWindowTextW(GetDlgItem(g_hMain, ID_EDT_SP), v.c_str());
        else if (k == "speed") SetWindowTextW(GetDlgItem(g_hMain, ID_EDT_SPEED), v.c_str());
        else if (k == "time") SetWindowTextW(GetDlgItem(g_hMain, ID_EDT_TIME), v.c_str());
        else if (k == "item_qty") SetWindowTextW(g_hEdtItemQty, v.c_str());
        else if (k == "npc_qty") SetWindowTextW(g_hEdtNpcQty, v.c_str());
        else if (k == "npc_dist") SetWindowTextW(g_hEdtNpcDist, v.c_str());
        else if (k == "npc_hostile") { g_npcHostile = (v == L"1"); InvalidateRect(g_hChkNpcHostile, nullptr, TRUE); }
        else if (k.rfind("toggle_", 0) == 0) {
            size_t idx = (size_t)atoi(k.c_str() + 7);
            if (idx < g_toggles.size()) {
                g_toggles[idx].state = (v == L"1");
                InvalidateRect(GetDlgItem(g_hMain, ID_CHK_BASE + (int)idx), nullptr, TRUE);
            }
        } else if (k == "queue_count") { qCount = _wtoi(v.c_str()); if (qCount > 0 && qCount <= 100000) loadedQ.resize(qCount); }
        else if (k.rfind("q_type_", 0) == 0) { int i = atoi(k.c_str() + 7); if (i >= 0 && i < (int)loadedQ.size()) loadedQ[i].type = v; }
        else if (k.rfind("q_name_", 0) == 0) { int i = atoi(k.c_str() + 7); if (i >= 0 && i < (int)loadedQ.size()) loadedQ[i].name = v; }
        else if (k.rfind("q_cmd_", 0) == 0) { int i = atoi(k.c_str() + 6); if (i >= 0 && i < (int)loadedQ.size()) loadedQ[i].command = v; }
    }
    in.close();
    if (!loadedQ.empty()) { g_queue = loadedQ; RefreshQueueList(); }
    if (applyTogglesToGame) {
        std::vector<std::wstring> cmds;
        for (const auto& t : g_toggles) if (t.state) cmds.push_back(t.cmdOn);
        if (!cmds.empty()) ExecuteCommandsInGame(cmds);
    }
    return true;
}

// ---------------------------------------------------------------------------
// ListView & Queue UI
// ---------------------------------------------------------------------------
void RefreshItemList() {
    ListView_DeleteAllItems(g_hLvItems); g_filteredItems.clear();
    std::wstring selCat = GetWndTextW(g_hCmbItemCat);
    std::wstring kw = ToLowerW(TrimW(GetWndTextW(g_hEdtItemSearch)));
    for (const auto& it : g_items) {
        if (selCat != L"全部分类" && !selCat.empty() && it.category != selCat) continue;
        if (!kw.empty() && ToLowerW(it.name).find(kw) == std::wstring::npos &&
            ToLowerW(it.code).find(kw) == std::wstring::npos && ToLowerW(it.note).find(kw) == std::wstring::npos) continue;
        g_filteredItems.push_back(it);
    }
    for (size_t i = 0; i < g_filteredItems.size(); ++i) {
        const auto& it = g_filteredItems[i];
        LVITEMW lvi{}; lvi.mask = LVIF_TEXT | LVIF_IMAGE; lvi.iItem = (int)i; lvi.iImage = it.iconIndex; lvi.pszText = (LPWSTR)it.name.c_str();
        ListView_InsertItem(g_hLvItems, &lvi);
        ListView_SetItemText(g_hLvItems, (int)i, 1, (LPWSTR)it.category.c_str());
        ListView_SetItemText(g_hLvItems, (int)i, 2, (LPWSTR)it.code.c_str());
        ListView_SetItemText(g_hLvItems, (int)i, 3, (LPWSTR)it.note.c_str());
    }
    if (!g_filteredItems.empty()) UpdateItemPreview(0);
}

void RefreshNpcList() {
    ListView_DeleteAllItems(g_hLvNpcs); g_filteredNpcs.clear();
    std::wstring selCat = GetWndTextW(g_hCmbNpcCat);
    std::wstring kw = ToLowerW(TrimW(GetWndTextW(g_hEdtNpcSearch)));
    for (const auto& it : g_npcs) {
        if (selCat != L"全部分类" && !selCat.empty() && it.category != selCat) continue;
        if (!kw.empty() && ToLowerW(it.name).find(kw) == std::wstring::npos &&
            ToLowerW(it.code).find(kw) == std::wstring::npos && ToLowerW(it.note).find(kw) == std::wstring::npos) continue;
        g_filteredNpcs.push_back(it);
    }
    for (size_t i = 0; i < g_filteredNpcs.size(); ++i) {
        const auto& it = g_filteredNpcs[i];
        LVITEMW lvi{}; lvi.mask = LVIF_TEXT | LVIF_IMAGE; lvi.iItem = (int)i; lvi.iImage = it.iconIndex; lvi.pszText = (LPWSTR)it.name.c_str();
        ListView_InsertItem(g_hLvNpcs, &lvi);
        ListView_SetItemText(g_hLvNpcs, (int)i, 1, (LPWSTR)it.category.c_str());
        ListView_SetItemText(g_hLvNpcs, (int)i, 2, (LPWSTR)it.code.c_str());
        ListView_SetItemText(g_hLvNpcs, (int)i, 3, (LPWSTR)it.note.c_str());
    }
    if (!g_filteredNpcs.empty()) UpdateNpcPreview(0);
}

void RefreshQueueList() {
    ListView_DeleteAllItems(g_hLvQueue);
    for (size_t i = 0; i < g_queue.size(); ++i) {
        LVITEMW lvi{}; lvi.mask = LVIF_TEXT; lvi.iItem = (int)i; lvi.pszText = (LPWSTR)g_queue[i].type.c_str();
        ListView_InsertItem(g_hLvQueue, &lvi);
        ListView_SetItemText(g_hLvQueue, (int)i, 1, (LPWSTR)g_queue[i].name.c_str());
        ListView_SetItemText(g_hLvQueue, (int)i, 2, (LPWSTR)g_queue[i].command.c_str());
    }
    SetWindowTextW(g_hLblQueueTitle, (L"批量生成队列（共 " + std::to_wstring(g_queue.size()) + L" 项 · 自动记忆）").c_str());
    SaveMemory(0);
}

void AddToQueue(const std::wstring& type, const std::wstring& name, const std::wstring& cmd) {
    g_queue.push_back({ type, name, cmd }); RefreshQueueList();
}

void ImportCsvToDb(bool isNpc) {
    OPENFILENAMEW ofn{ sizeof(ofn) }; wchar_t fileBuf[MAX_PATH] = L"";
    ofn.hwndOwner = g_hMain; ofn.lpstrFilter = L"CSV (*.csv)\0*.csv\0TXT (*.txt)\0*.txt\0All\0*.*\0";
    ofn.lpstrFile = fileBuf; ofn.nMaxFile = MAX_PATH; ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&ofn)) return;
    std::ifstream in(fileBuf); if (!in.is_open()) return;
    std::string line; int added = 0;
    while (std::getline(in, line)) {
        if (line.size() >= 3 && (unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) line = line.substr(3);
        std::wstring wline = TrimW(Utf8ToWide(line));
        if (wline.empty() || wline[0] == L'#') continue;
        std::vector<std::wstring> cols;
        for (const auto& f : w3trainer::ParseCsvLine(WideToUtf8(wline))) cols.push_back(TrimW(Utf8ToWide(f)));
        if (cols.size() >= 3 && cols[0] != L"分类" && ToLowerW(cols[0]) != L"category") {
            DbEntry e{ cols[0], cols[1], cols[2], cols.size() >= 4 ? cols[3] : L"自定义导入", 0 };
            if (isNpc) g_npcs.push_back(e); else g_items.push_back(e);
            HWND cmb = isNpc ? g_hCmbNpcCat : g_hCmbItemCat;
            if (!e.category.empty() && SendMessageW(cmb, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)e.category.c_str()) == CB_ERR)
                SendMessageW(cmb, CB_ADDSTRING, 0, (LPARAM)e.category.c_str());
            added++;
        }
    }
    if (isNpc) RefreshNpcList(); else RefreshItemList();
    MessageBoxW(g_hMain, (L"成功导入 " + std::to_wstring(added) + L" 条记录！").c_str(), L"导入完成", MB_ICONINFORMATION);
}

// ---------------------------------------------------------------------------
// Owner-Draw Rendering (Rounded Buttons, Tabs, Sliding Pill Switches, Cards)
// ---------------------------------------------------------------------------
void DrawRoundedRect(HDC hdc, RECT rc, int rad, COLORREF fill, COLORREF border, int borderW = 1) {
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, borderW, border);
    HGDIOBJ oldBr = SelectObject(hdc, br);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, rad, rad);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);
}

void DrawOwnerControl(LPDRAWITEMSTRUCT dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    int id = (int)dis->CtlID;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    std::wstring text = GetWndTextW(dis->hwndItem);

    SetBkMode(hdc, TRANSPARENT);

    // 1. Custom Navigation Tab Buttons
    if (id >= ID_TAB_BTN_0 && id <= ID_TAB_BTN_3) {
        int tabIdx = id - ID_TAB_BTN_0;
        bool active = (tabIdx == g_activeTab);
        FillRect(hdc, &rc, active ? g_brCard : g_brHeader);
        if (active) {
            RECT bar{ rc.left + 8, rc.bottom - 3, rc.right - 8, rc.bottom };
            HBRUSH gbr = CreateSolidBrush(CLR_GOLD);
            FillRect(hdc, &bar, gbr);
            DeleteObject(gbr);
        }
        SelectObject(hdc, g_hFontBold);
        SetTextColor(hdc, active ? CLR_GOLD : CLR_MUTED);
        DrawTextW(hdc, text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return;
    }

    // 2. Sliding Pill Toggle Switches (13 Trainer Toggles + Auto-Restore + Hostile)
    bool isToggle = (id >= ID_CHK_BASE && id < ID_CHK_BASE + (int)g_toggles.size()) ||
                    (id == ID_CHK_AUTO_RESTORE) || (id == ID_CHK_NPC_HOSTILE);
    if (isToggle) {
        bool on = false;
        if (id == ID_CHK_AUTO_RESTORE) on = g_autoRestore;
        else if (id == ID_CHK_NPC_HOSTILE) on = g_npcHostile;
        else on = g_toggles[id - ID_CHK_BASE].state;

        FillRect(hdc, &rc, g_brCard);

        // Label on left
        RECT txtRc = rc;
        txtRc.left += 4;
        txtRc.right -= 54;
        SelectObject(hdc, on ? g_hFontBold : g_hFont);
        SetTextColor(hdc, on ? RGB(248, 227, 163) : CLR_TEXT);
        DrawTextW(hdc, text.c_str(), -1, &txtRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        // Pill switch on right
        int pw = 42, ph = 20;
        int px = rc.right - pw - 4;
        int py = (rc.top + rc.bottom - ph) / 2;
        RECT pill{ px, py, px + pw, py + ph };
        DrawRoundedRect(hdc, pill, 20, on ? CLR_GREEN : RGB(46, 55, 72), on ? RGB(74, 222, 128) : RGB(75, 85, 105), 1);

        int kr = 14;
        int kx = on ? (px + pw - kr - 3) : (px + 3);
        int ky = py + (ph - kr) / 2;
        HBRUSH kbr = CreateSolidBrush(RGB(250, 252, 255));
        HPEN kpen = CreatePen(PS_SOLID, 1, on ? CLR_GREEN : RGB(46, 55, 72));
        HGDIOBJ ob = SelectObject(hdc, kbr), op = SelectObject(hdc, kpen);
        Ellipse(hdc, kx, ky, kx + kr, ky + kr);
        SelectObject(hdc, ob); SelectObject(hdc, op);
        DeleteObject(kbr); DeleteObject(kpen);
        return;
    }

    // 3. Styled Flat Rounded Action Buttons
    COLORREF fill = pressed ? CLR_BTN_DOWN : CLR_BTN;
    COLORREF border = CLR_BORDER;
    COLORREF txtClr = CLR_TEXT;
    HFONT useFont = g_hFont;

    if (id == ID_BTN_Q_EXECUTE || id == ID_BTN_ONECLICK_GOD) {
        fill = pressed ? CLR_CRIMSON_DN : CLR_CRIMSON;
        border = CLR_GOLD;
        txtClr = RGB(255, 255, 255);
        useFont = g_hFontBold;
    } else if (id == ID_BTN_ENABLE_CONSOLE || id == ID_BTN_ITEM_EXEC_NOW || id == ID_BTN_NPC_EXEC_NOW ||
               id == ID_BTN_MEM_SAVE || id == ID_BTN_CUSTOM_EXEC) {
        fill = pressed ? RGB(72, 58, 28) : CLR_GOLD_DARK;
        border = CLR_GOLD;
        txtClr = RGB(248, 227, 163);
        useFont = g_hFontBold;
    } else if (id == ID_BTN_ONECLICK_RESET) {
        fill = pressed ? RGB(65, 28, 32) : RGB(48, 24, 28);
        border = RGB(180, 60, 60);
        txtClr = RGB(252, 165, 165);
    }

    FillRect(hdc, &rc, g_brCard);
    DrawRoundedRect(hdc, rc, 8, fill, border, 1);
    SelectObject(hdc, useFont);
    SetTextColor(hdc, txtClr);
    DrawTextW(hdc, text.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void DrawCardPanel(HDC hdc, int x, int y, int w, int h, const wchar_t* title) {
    RECT rc{ x, y, x + w, y + h };
    DrawRoundedRect(hdc, rc, 10, CLR_CARD, CLR_BORDER, 1);
    if (title && wcslen(title) > 0) {
        RECT tr{ x + 12, y + 6, x + w - 12, y + 26 };
        SetBkMode(hdc, TRANSPARENT);
        SelectObject(hdc, g_hFontBold);
        SetTextColor(hdc, CLR_GOLD);
        DrawTextW(hdc, title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
}

// ---------------------------------------------------------------------------
// UI Creation
// ---------------------------------------------------------------------------
HWND MakeCtrl(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id, int tabIdx = -1, HFONT font = nullptr) {
    HWND hw = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, g_hMain, (HMENU)(INT_PTR)id, g_hInst, nullptr);
    SendMessageW(hw, WM_SETFONT, (WPARAM)(font ? font : g_hFont), TRUE);
    if (tabIdx >= 0 && tabIdx < 4) g_tabPages[tabIdx].push_back(hw);
    return hw;
}
HWND MakeBtn(const wchar_t* text, int x, int y, int w, int h, int id, int tabIdx = -1) {
    return MakeCtrl(L"BUTTON", text, BS_OWNERDRAW, x, y, w, h, id, tabIdx);
}

void SwitchTab(int active) {
    g_activeTab = active;
    for (int t = 0; t < 4; ++t) {
        int cmd = (t == active) ? SW_SHOW : SW_HIDE;
        for (HWND hw : g_tabPages[t]) ShowWindow(hw, cmd);
        InvalidateRect(GetDlgItem(g_hMain, ID_TAB_BTN_0 + t), nullptr, TRUE);
    }
    InvalidateRect(g_hMain, nullptr, TRUE);
}

void InitToggles() {
    g_toggles = {
        { L"无敌模式 (God Mode)", L"god", L"god", false },
        { L"超高生命上限 (+99800)", L"addabl('ConImmortal')", L"rmvabl('ConImmortal')", false },
        { L"无限体力与精力高速恢复", L"addabl('ConAthletic')", L"rmvabl('ConAthletic')", false },
        { L"一击重创 (每次削40%血)", L"likeaboss", L"likeaboss", false },
        { L"超高攻击与法印增幅", L"addabl('DamageBuff')", L"rmvabl('DamageBuff')", false },
        { L"刀刀必暴击模式", L"addabl('ForceCriticalHits')", L"rmvabl('ForceCriticalHits')", false },
        { L"猎魔人猫眼夜视 (Cat)", L"Cat(1)", L"Cat(0)", false },
        { L"任意地点快速旅行", L"AllowFT(1)", L"AllowFT(0)", false },
        { L"切换希里 (关切回杰洛特)", L"Ciri", L"Geralt", false },
        { L"强制暴雨天气", L"makeitrain", L"stoprain", false },
        { L"醉酒视觉模式", L"Drunk(1)", L"Drunk(0)", false },
        { L"杰洛特留胡须 (关剃须)", L"setbeard(1)", L"shave", false },
        { L"巫师2 颈部蓝衣铁卫纹身", L"seatattoo(1)", L"seatattoo(0)", false },
    };
}

void SetToggleUI(size_t idx, bool on) {
    if (idx < g_toggles.size()) {
        g_toggles[idx].state = on;
        InvalidateRect(GetDlgItem(g_hMain, ID_CHK_BASE + (int)idx), nullptr, TRUE);
    }
}

void StyleDarkListView(HWND lv) {
    ListView_SetExtendedListViewStyle(lv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(lv, CLR_INPUT);
    ListView_SetTextBkColor(lv, CLR_INPUT);
    ListView_SetTextColor(lv, CLR_TEXT);
}

void BuildUI(HWND hwnd) {
    g_hMain = hwnd;
    g_brBg     = CreateSolidBrush(CLR_BG);
    g_brHeader = CreateSolidBrush(CLR_HEADER);
    g_brCard   = CreateSolidBrush(CLR_CARD);
    g_brInput  = CreateSolidBrush(CLR_INPUT);

    g_hFont      = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
    g_hFontBold  = CreateFontW(-13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
    g_hFontTitle = CreateFontW(-17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
    g_hFontSmall = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");

    // === Top Header Bar ===
    MakeCtrl(L"STATIC", L"WITCHER 3 NEXT-GEN  ·  巫师3重制版外部图鉴修改器 v2.0", SS_LEFT, 18, 10, 445, 24, 0, -1, g_hFontTitle);
    g_hLblStatus = MakeCtrl(L"STATIC", L"○ 正在检测 witcher3.exe...", SS_LEFT, 18, 37, 445, 20, 0, -1, g_hFontBold);

    MakeBtn(L"重新检测游戏", 470, 15, 102, 32, ID_BTN_RECONNECT);
    MakeBtn(L"一键开启控制台(general.ini)", 580, 15, 195, 32, ID_BTN_ENABLE_CONSOLE);

    MakeCtrl(L"STATIC", L"控制台键:", SS_LEFT, 788, 22, 62, 20, 0);
    g_hCmbConsoleKey = MakeCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 850, 18, 92, 120, ID_CMB_CONSOLE_KEY);
    SendMessageW(g_hCmbConsoleKey, CB_ADDSTRING, 0, (LPARAM)L"~ 键(默认)");
    SendMessageW(g_hCmbConsoleKey, CB_ADDSTRING, 0, (LPARAM)L"F2 键");
    SendMessageW(g_hCmbConsoleKey, CB_ADDSTRING, 0, (LPARAM)L"F1 键");
    SendMessageW(g_hCmbConsoleKey, CB_SETCURSEL, 0, 0);

    MakeCtrl(L"STATIC", L"输入方式:", SS_LEFT, 952, 22, 62, 20, 0);
    g_hCmbSendMode = MakeCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 1016, 18, 132, 120, ID_CMB_SEND_MODE);
    SendMessageW(g_hCmbSendMode, CB_ADDSTRING, 0, (LPARAM)L"Unicode直输");
    SendMessageW(g_hCmbSendMode, CB_ADDSTRING, 0, (LPARAM)L"剪贴板Ctrl+V");
    SendMessageW(g_hCmbSendMode, CB_SETCURSEL, 0, 0);

    // === Custom Sleek Dark Navigation Tabs ===
    MakeBtn(L"⚡ 一键修改 / 开关 / 记忆", 16, 72, 192, 36, ID_TAB_BTN_0);
    MakeBtn(L"🛡 物品图鉴生成 (带图)",   208, 72, 192, 36, ID_TAB_BTN_1);
    MakeBtn(L"🐉 怪物与BOSS图鉴 (带图)", 400, 72, 192, 36, ID_TAB_BTN_2);
    MakeBtn(L"💻 自定义控制台 & 日志",   592, 72, 188, 36, ID_TAB_BTN_3);

    // ---------------- TAB 0: One-Click + Memory + Toggles + Numeric ----------------
    MakeBtn(L"⚡ 一键爽玩神装模式",     28, 144, 174, 34, ID_BTN_ONECLICK_GOD, 0);
    MakeBtn(L"⚔️ 一键战斗爽快(不无敌)", 210, 144, 178, 34, ID_BTN_ONECLICK_COMBAT, 0);
    MakeBtn(L"💰 一键满级富豪开局",     396, 144, 174, 34, ID_BTN_ONECLICK_RICH, 0);
    MakeBtn(L"🔄 一键全部关闭还原",     578, 144, 188, 34, ID_BTN_ONECLICK_RESET, 0);

    g_hCmbMemSlot = MakeCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 28, 222, 118, 120, ID_CMB_MEM_SLOT, 0);
    SendMessageW(g_hCmbMemSlot, CB_ADDSTRING, 0, (LPARAM)L"记忆槽位 1");
    SendMessageW(g_hCmbMemSlot, CB_ADDSTRING, 0, (LPARAM)L"记忆槽位 2");
    SendMessageW(g_hCmbMemSlot, CB_ADDSTRING, 0, (LPARAM)L"记忆槽位 3");
    SendMessageW(g_hCmbMemSlot, CB_SETCURSEL, 0, 0);
    MakeBtn(L"💾 保存方案",     154, 220, 96, 30, ID_BTN_MEM_SAVE, 0);
    MakeBtn(L"📂 读取并应用",   258, 220, 104, 30, ID_BTN_MEM_LOAD, 0);
    MakeBtn(L"同步记忆开关",    370, 220, 110, 30, ID_BTN_MEM_SYNC_NOW, 0);
    g_hChkAutoRestore = MakeBtn(L"连上游戏自动恢复开关", 492, 220, 272, 30, ID_CHK_AUTO_RESTORE, 0);

    // 13 Sliding Pill Toggle Switches
    for (size_t i = 0; i < g_toggles.size(); ++i) {
        MakeBtn(g_toggles[i].label.c_str(), 28, 294 + (int)i * 33, 348, 28, ID_CHK_BASE + (int)i, 0);
    }

    // Numeric & Economy
    int ny = 296;
    MakeCtrl(L"STATIC", L"金币:", SS_LEFT, 404, ny + 4, 48, 20, 0, 0);
    MakeCtrl(L"EDIT", L"100000", WS_BORDER | ES_NUMBER, 456, ny, 96, 24, ID_EDT_MONEY, 0);
    MakeBtn(L"增加", 560, ny, 96, 25, ID_BTN_ADD_MONEY, 0);
    MakeBtn(L"扣除", 662, ny, 102, 25, ID_BTN_REM_MONEY, 0);
    ny += 30;
    MakeCtrl(L"STATIC", L"等级:", SS_LEFT, 404, ny + 4, 48, 20, 0, 0);
    MakeCtrl(L"EDIT", L"100", WS_BORDER | ES_NUMBER, 456, ny, 96, 24, ID_EDT_LEVEL, 0);
    MakeBtn(L"设定等级", 560, ny, 96, 25, ID_BTN_SET_LEVEL, 0);
    MakeBtn(L"升一级", 662, ny, 102, 25, ID_BTN_LEVELUP, 0);
    ny += 30;
    MakeCtrl(L"STATIC", L"经验:", SS_LEFT, 404, ny + 4, 48, 20, 0, 0);
    MakeCtrl(L"EDIT", L"5000", WS_BORDER | ES_NUMBER, 456, ny, 96, 24, ID_EDT_EXP, 0);
    MakeBtn(L"添加经验值", 560, ny, 204, 25, ID_BTN_ADD_EXP, 0);
    ny += 30;
    MakeCtrl(L"STATIC", L"技能点:", SS_LEFT, 404, ny + 4, 48, 20, 0, 0);
    MakeCtrl(L"EDIT", L"50", WS_BORDER | ES_NUMBER, 456, ny, 96, 24, ID_EDT_SP, 0);
    MakeBtn(L"添加技能点", 560, ny, 204, 25, ID_BTN_ADD_SP, 0);
    ny += 30;
    MakeCtrl(L"STATIC", L"速度:", SS_LEFT, 404, ny + 4, 48, 20, 0, 0);
    MakeCtrl(L"EDIT", L"1.0", WS_BORDER, 456, ny, 96, 24, ID_EDT_SPEED, 0);
    MakeBtn(L"设定游戏倍率", 560, ny, 204, 25, ID_BTN_SET_SPEED, 0);
    ny += 30;
    MakeCtrl(L"STATIC", L"时间:", SS_LEFT, 404, ny + 4, 48, 20, 0, 0);
    MakeCtrl(L"EDIT", L"12", WS_BORDER | ES_NUMBER, 456, ny, 96, 24, ID_EDT_TIME, 0);
    MakeBtn(L"设定小时 (0-23)", 560, ny, 204, 25, ID_BTN_SET_TIME, 0);

    // Quick Utilities & Teleports
    MakeBtn(L"回满生命",       404, 518, 114, 29, ID_BTN_HEAL, 0);
    MakeBtn(L"修复全部装备",   526, 518, 114, 29, ID_BTN_REPAIR, 0);
    MakeBtn(L"秒杀周围敌人",   648, 518, 116, 29, ID_BTN_KILLALL, 0);
    MakeBtn(L"解锁血与酒突变", 404, 554, 176, 29, ID_BTN_MUTATIONS, 0);
    MakeBtn(L"获得全套昆特牌", 588, 554, 176, 29, ID_BTN_GWENT_ALL, 0);
    MakeBtn(L"直接赢当前昆特", 404, 590, 176, 29, ID_BTN_GWENT_WIN, 0);
    MakeBtn(L"解锁全地图路标", 588, 590, 176, 29, ID_BTN_SHOW_FT, 0);
    MakeBtn(L"全怪物图鉴",     404, 626, 114, 29, ID_BTN_BESTIARY, 0);
    MakeBtn(L"全制造图纸",     526, 626, 114, 29, ID_BTN_SCHEMATICS, 0);
    MakeBtn(L"全部钥匙",       648, 626, 116, 29, ID_BTN_KEYS, 0);
    MakeBtn(L"传送:白果园",    404, 662, 176, 29, ID_BTN_TP_PROLOG, 0);
    MakeBtn(L"传送:诺维格瑞",  588, 662, 176, 29, ID_BTN_TP_NOVIGRAD, 0);
    MakeBtn(L"传送:史凯利杰",  404, 696, 176, 29, ID_BTN_TP_SKELLIGE, 0);
    MakeBtn(L"传送:凯尔莫罕",  588, 696, 176, 29, ID_BTN_TP_KAER, 0);

    // ---------------- TAB 1: Items with Artwork Preview Card ----------------
    MakeCtrl(L"STATIC", L"分类:", SS_LEFT, 28, 126, 38, 22, 0, 1);
    g_hCmbItemCat = MakeCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 68, 122, 155, 220, ID_CMB_ITEM_CAT, 1);
    const wchar_t* itemCats[] = {
        L"全部分类", L"次世代4.04新增", L"猎魔人学派护甲", L"传奇与特色护甲",
        L"钢剑与银剑", L"弩与马具", L"魔药与煎药", L"炸弹与剑油", L"突变与符文染色", L"昆特牌与特殊"
    };
    for (auto c : itemCats) SendMessageW(g_hCmbItemCat, CB_ADDSTRING, 0, (LPARAM)c);
    SendMessageW(g_hCmbItemCat, CB_SETCURSEL, 0, 0);

    MakeCtrl(L"STATIC", L"搜索:", SS_LEFT, 234, 126, 38, 22, 0, 1);
    g_hEdtItemSearch = MakeCtrl(L"EDIT", L"", WS_BORDER, 274, 122, 235, 25, ID_EDT_ITEM_SEARCH, 1);
    MakeCtrl(L"STATIC", L"数量:", SS_LEFT, 522, 126, 38, 22, 0, 1);
    g_hEdtItemQty = MakeCtrl(L"EDIT", L"1", WS_BORDER | ES_NUMBER, 562, 122, 58, 25, ID_EDT_ITEM_QTY, 1);
    MakeBtn(L"导入扩展CSV", 636, 120, 130, 28, ID_BTN_ITEM_IMPORT_CSV, 1);

    g_hPicItemPreview = MakeCtrl(L"STATIC", L"", SS_BITMAP | SS_CENTERIMAGE | WS_BORDER, 34, 176, 96, 96, ID_PIC_ITEM_PREVIEW, 1);
    g_hLblItemTitle = MakeCtrl(L"STATIC", L"请选择下方任意物品查看图鉴...", SS_LEFT, 148, 184, 608, 26, ID_LBL_ITEM_TITLE, 1, g_hFontTitle);
    g_hLblItemDetail = MakeCtrl(L"STATIC", L"支持多选、双击加入右侧批量生成队列。", SS_LEFT, 148, 218, 608, 48, ID_LBL_ITEM_DETAIL, 1);

    g_hLvItems = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
        24, 290, 746, 392, hwnd, (HMENU)ID_LV_ITEMS, g_hInst, nullptr);
    SendMessageW(g_hLvItems, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    StyleDarkListView(g_hLvItems);
    ListView_SetImageList(g_hLvItems, g_imlItems, LVSIL_SMALL);
    g_tabPages[1].push_back(g_hLvItems);

    auto addCol = [](HWND lv, int idx, const wchar_t* title, int w) {
        LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH; col.pszText = (LPWSTR)title; col.cx = w;
        ListView_InsertColumn(lv, idx, &col);
    };
    addCol(g_hLvItems, 0, L"物品图标与名称", 258);
    addCol(g_hLvItems, 1, L"分类", 120);
    addCol(g_hLvItems, 2, L"控制台代码 (Item ID)", 208);
    addCol(g_hLvItems, 3, L"说明", 140);

    MakeBtn(L"⚡ 立即生成选中物品到游戏", 24, 692, 366, 38, ID_BTN_ITEM_EXEC_NOW, 1);
    MakeBtn(L"➕ 加入右侧批量生成队列 >>", 402, 692, 368, 38, ID_BTN_ITEM_ADD_QUEUE, 1);

    // ---------------- TAB 2: Monsters & BOSSes with Artwork Preview Card ----------------
    MakeCtrl(L"STATIC", L"分类:", SS_LEFT, 28, 124, 38, 22, 0, 2);
    g_hCmbNpcCat = MakeCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 68, 120, 160, 200, ID_CMB_NPC_CAT, 2);
    const wchar_t* npcCats[] = {
        L"全部分类", L"主线与DLC核心BOSS", L"吸血鬼与食尸生物",
        L"龙族与混合兽", L"残物与构体", L"类虫与幽灵", L"狂猎与NPC动物"
    };
    for (auto c : npcCats) SendMessageW(g_hCmbNpcCat, CB_ADDSTRING, 0, (LPARAM)c);
    SendMessageW(g_hCmbNpcCat, CB_SETCURSEL, 0, 0);

    MakeCtrl(L"STATIC", L"搜索:", SS_LEFT, 238, 124, 38, 22, 0, 2);
    g_hEdtNpcSearch = MakeCtrl(L"EDIT", L"", WS_BORDER, 278, 120, 225, 25, ID_EDT_NPC_SEARCH, 2);
    MakeBtn(L"导入扩展CSV", 636, 118, 130, 28, ID_BTN_NPC_IMPORT_CSV, 2);

    MakeCtrl(L"STATIC", L"数量:", SS_LEFT, 28, 156, 38, 20, 0, 2);
    g_hEdtNpcQty = MakeCtrl(L"EDIT", L"1", WS_BORDER | ES_NUMBER, 68, 152, 52, 24, ID_EDT_NPC_QTY, 2);
    MakeCtrl(L"STATIC", L"距离(米):", SS_LEFT, 130, 156, 62, 20, 0, 2);
    g_hEdtNpcDist = MakeCtrl(L"EDIT", L"10", WS_BORDER | ES_NUMBER, 194, 152, 52, 24, ID_EDT_NPC_DIST, 2);
    g_hChkNpcHostile = MakeBtn(L"强制敌对", 258, 151, 130, 26, ID_CHK_NPC_HOSTILE, 2);

    MakeBtn(L"+ 狂猎三巨头", 476, 150, 92, 28, ID_BTN_PRESET_WILDHUNT, 2);
    MakeBtn(L"+ 石之心BOSS", 574, 150, 92, 28, ID_BTN_PRESET_HOS_BOSS, 2);
    MakeBtn(L"+ 吸血鬼狂潮", 672, 150, 94, 28, ID_BTN_PRESET_BAW_VAMP, 2);

    g_hPicNpcPreview = MakeCtrl(L"STATIC", L"", SS_BITMAP | SS_CENTERIMAGE | WS_BORDER, 34, 204, 96, 96, ID_PIC_NPC_PREVIEW, 2);
    g_hLblNpcTitle = MakeCtrl(L"STATIC", L"请选择下方任意生物或 BOSS 查看图鉴...", SS_LEFT, 148, 212, 608, 26, ID_LBL_NPC_TITLE, 2, g_hFontTitle);
    g_hLblNpcDetail = MakeCtrl(L"STATIC", L"可批量加入右侧队列，一键召唤 BOSS 团。", SS_LEFT, 148, 246, 608, 48, ID_LBL_NPC_DETAIL, 2);

    g_hLvNpcs = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
        24, 316, 746, 366, hwnd, (HMENU)ID_LV_NPCS, g_hInst, nullptr);
    SendMessageW(g_hLvNpcs, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    StyleDarkListView(g_hLvNpcs);
    ListView_SetImageList(g_hLvNpcs, g_imlNpcs, LVSIL_SMALL);
    g_tabPages[2].push_back(g_hLvNpcs);

    addCol(g_hLvNpcs, 0, L"生物图标与名称", 268);
    addCol(g_hLvNpcs, 1, L"分类", 135);
    addCol(g_hLvNpcs, 2, L"生成代码 (NPC ID)", 170);
    addCol(g_hLvNpcs, 3, L"说明", 145);

    MakeBtn(L"⚔ 立即在游戏内生成选中怪物/BOSS", 24, 692, 366, 38, ID_BTN_NPC_EXEC_NOW, 2);
    MakeBtn(L"➕ 加入右侧批量生成队列 >>", 402, 692, 368, 38, ID_BTN_NPC_ADD_QUEUE, 2);

    // ---------------- TAB 3: Custom Console ----------------
    MakeCtrl(L"STATIC", L"输入任意原生控制台命令（每行一条）：", SS_LEFT, 28, 126, 730, 22, 0, 3);
    g_hEdtCustomCmd = MakeCtrl(L"EDIT", L"additem('Aerondight EP2', 1)\r\nspawn('eredin', 1, 12, true)",
        WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN, 28, 152, 738, 165, ID_EDT_CUSTOM_CMD, 3);
    MakeBtn(L"立即发送到游戏执行", 28, 326, 364, 36, ID_BTN_CUSTOM_EXEC, 3);
    MakeBtn(L"逐行加入右侧批量队列", 402, 326, 364, 36, ID_BTN_CUSTOM_QUEUE, 3);
    MakeCtrl(L"STATIC", L"执行记录与调试日志：", SS_LEFT, 28, 376, 200, 22, 0, 3, g_hFontBold);
    g_hEdtLogFull = MakeCtrl(L"EDIT", L"", WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 28, 402, 738, 326, ID_EDT_LOG_FULL, 3);

    // === Persistent Right Panel: Batch Queue ===
    g_hLblQueueTitle = MakeCtrl(L"STATIC", L"批量生成队列（共 0 项 · 自动记忆）", SS_LEFT, 804, 80, 336, 22, 0, -1, g_hFontBold);
    MakeBtn(L"+ 宗师狼套毕业", 804, 108, 164, 28, ID_BTN_Q_PRESET_WOLF);
    MakeBtn(L"+ 次世代4.04全套", 976, 108, 164, 28, ID_BTN_Q_PRESET_NEXTGEN);

    g_hLvQueue = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS,
        804, 144, 336, 364, hwnd, (HMENU)ID_LV_QUEUE, g_hInst, nullptr);
    SendMessageW(g_hLvQueue, WM_SETFONT, (WPARAM)g_hFont, TRUE);
    StyleDarkListView(g_hLvQueue);
    addCol(g_hLvQueue, 0, L"类型", 48);
    addCol(g_hLvQueue, 1, L"名称", 132);
    addCol(g_hLvQueue, 2, L"命令", 140);

    MakeBtn(L"移除选中", 804, 516, 106, 30, ID_BTN_Q_REMOVE);
    MakeBtn(L"清空队列", 918, 516, 106, 30, ID_BTN_Q_CLEAR);
    MakeBtn(L"复制命令", 1032, 516, 108, 30, ID_BTN_Q_COPY);
    MakeBtn(L"🚀 一键全部发送到游戏执行", 804, 554, 336, 44, ID_BTN_Q_EXECUTE);

    MakeCtrl(L"STATIC", L"实时执行日志：", SS_LEFT, 804, 608, 120, 20, 0, -1, g_hFontBold);
    g_hEdtMiniLog = MakeCtrl(L"EDIT", L"", WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL, 804, 630, 336, 100, ID_EDT_MINI_LOG, -1, g_hFontSmall);

    SwitchTab(0);
    RefreshItemList();
    RefreshNpcList();
    if (LoadMemory(0, false)) {
        AppendLog(L"[记忆] 已自动恢复上次保存的开关、数值与批量队列。");
    } else {
        AppendLog(L"v2.0 暗黑图鉴修改器已就绪（内置 " + std::to_wstring(g_items.size()) + L" 项物品与 " + std::to_wstring(g_npcs.size()) + L" 项生物/BOSS）。");
    }
}

std::vector<QueueItem> CollectSelectedItems() {
    std::vector<QueueItem> out;
    int qty = _wtoi(GetWndTextW(g_hEdtItemQty).c_str()); if (qty <= 0) qty = 1;
    int idx = -1;
    while ((idx = ListView_GetNextItem(g_hLvItems, idx, LVNI_SELECTED)) != -1) {
        if (idx >= 0 && idx < (int)g_filteredItems.size()) {
            const auto& it = g_filteredItems[idx];
            out.push_back({ L"物品", it.name + L" x" + std::to_wstring(qty), L"additem('" + it.code + L"', " + std::to_wstring(qty) + L")" });
        }
    }
    return out;
}

std::vector<QueueItem> CollectSelectedNpcs() {
    std::vector<QueueItem> out;
    int qty = _wtoi(GetWndTextW(g_hEdtNpcQty).c_str()); if (qty <= 0) qty = 1;
    int dist = _wtoi(GetWndTextW(g_hEdtNpcDist).c_str()); if (dist <= 0) dist = 10;
    int idx = -1;
    while ((idx = ListView_GetNextItem(g_hLvNpcs, idx, LVNI_SELECTED)) != -1) {
        if (idx >= 0 && idx < (int)g_filteredNpcs.size()) {
            const auto& it = g_filteredNpcs[idx];
            out.push_back({ L"生物", it.name + L" x" + std::to_wstring(qty),
                L"spawn('" + it.code + L"', " + std::to_wstring(qty) + L", " + std::to_wstring(dist) + L", " + (g_npcHostile ? L"true" : L"false") + L")" });
        }
    }
    return out;
}

// ---------------------------------------------------------------------------
// Window Procedure
// ---------------------------------------------------------------------------
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        // Enable Windows 10/11 Dark Title Bar
        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
        DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));

        InitToggles();
        g_items = GetBuiltinItems();
        g_npcs = GetBuiltinNpcs();
        InitArtworks();
        BuildUI(hwnd);
        ScanForWitcher3(false);
        SetTimer(hwnd, ID_TIMER_SCAN, 2000, nullptr);
        return 0;
    }

    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam;
        RECT rc; GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g_brBg);
        // Header strip
        RECT hdr{ 0, 0, rc.right, 62 };
        FillRect(hdc, &hdr, g_brHeader);
        RECT line{ 0, 62, rc.right, 64 };
        HBRUSH gbr = CreateSolidBrush(RGB(184, 146, 46));
        FillRect(hdc, &line, gbr);
        DeleteObject(gbr);

        // Right persistent queue card
        DrawCardPanel(hdc, 792, 72, 360, 668, L"");

        // Tab-specific dark cards
        if (g_activeTab == 0) {
            DrawCardPanel(hdc, 16, 114, 764, 72, L"⚡ 一键修改预设（点一下自动完成全套配置）");
            DrawCardPanel(hdc, 16, 192, 764, 68, L"💾 修改记忆中心（自动记忆开关、数值与批量队列）");
            DrawCardPanel(hdc, 16, 266, 370, 474, L"独立修改开关（滑动即生效）");
            DrawCardPanel(hdc, 394, 266, 386, 218, L"角色数值与经济");
            DrawCardPanel(hdc, 394, 490, 386, 250, L"快捷功能与区域传送");
        } else if (g_activeTab == 1) {
            DrawCardPanel(hdc, 16, 114, 764, 626, L"");
            DrawCardPanel(hdc, 24, 158, 746, 124, L"当前选中物品图鉴预览");
        } else if (g_activeTab == 2) {
            DrawCardPanel(hdc, 16, 114, 764, 626, L"");
            DrawCardPanel(hdc, 24, 186, 746, 122, L"当前选中生物 / BOSS 图鉴预览");
        } else if (g_activeTab == 3) {
            DrawCardPanel(hdc, 16, 114, 764, 626, L"");
        }
        return 1;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hCtl = (HWND)lParam;
        SetBkMode(hdc, TRANSPARENT);
        if (hCtl == g_hLblStatus) {
            SetTextColor(hdc, (g_gamePid && g_gameHwnd) ? CLR_GREEN : CLR_AMBER);
            return (LRESULT)g_brHeader;
        }
        if (hCtl == g_hLblItemTitle || hCtl == g_hLblNpcTitle || hCtl == g_hLblQueueTitle) {
            SetTextColor(hdc, CLR_GOLD);
            return (LRESULT)g_brCard;
        }
        if (hCtl == g_hLblItemDetail || hCtl == g_hLblNpcDetail) {
            SetTextColor(hdc, CLR_MUTED);
            return (LRESULT)g_brCard;
        }
        RECT rc; GetWindowRect(hCtl, &rc);
        POINT pt{ rc.left, rc.top }; ScreenToClient(hwnd, &pt);
        SetTextColor(hdc, CLR_TEXT);
        return (LRESULT)(pt.y < 62 ? g_brHeader : g_brCard);
    }

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC hdc = (HDC)wParam;
        SetTextColor(hdc, CLR_TEXT);
        SetBkColor(hdc, CLR_INPUT);
        return (LRESULT)g_brInput;
    }

    case WM_DRAWITEM:
        DrawOwnerControl((LPDRAWITEMSTRUCT)lParam);
        return TRUE;

    case WM_TIMER:
        if (wParam == ID_TIMER_SCAN) ScanForWitcher3(true);
        return 0;

    case WM_NOTIFY: {
        LPNMHDR nm = (LPNMHDR)lParam;
        if (nm->idFrom == ID_LV_ITEMS && nm->code == LVN_ITEMCHANGED) {
            LPNMLISTVIEW lv = (LPNMLISTVIEW)lParam;
            if ((lv->uNewState & LVIS_SELECTED) && !(lv->uOldState & LVIS_SELECTED)) UpdateItemPreview(lv->iItem);
        } else if (nm->idFrom == ID_LV_NPCS && nm->code == LVN_ITEMCHANGED) {
            LPNMLISTVIEW lv = (LPNMLISTVIEW)lParam;
            if ((lv->uNewState & LVIS_SELECTED) && !(lv->uOldState & LVIS_SELECTED)) UpdateNpcPreview(lv->iItem);
        } else if (nm->idFrom == ID_LV_ITEMS && nm->code == NM_DBLCLK) {
            for (auto& q : CollectSelectedItems()) AddToQueue(q.type, q.name, q.command);
        } else if (nm->idFrom == ID_LV_NPCS && nm->code == NM_DBLCLK) {
            for (auto& q : CollectSelectedNpcs()) AddToQueue(q.type, q.name, q.command);
        }
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id >= ID_TAB_BTN_0 && id <= ID_TAB_BTN_3) { SwitchTab(id - ID_TAB_BTN_0); return 0; }
        if ((id == ID_EDT_ITEM_SEARCH && code == EN_CHANGE) || (id == ID_CMB_ITEM_CAT && code == CBN_SELCHANGE)) { RefreshItemList(); return 0; }
        if ((id == ID_EDT_NPC_SEARCH && code == EN_CHANGE) || (id == ID_CMB_NPC_CAT && code == CBN_SELCHANGE)) { RefreshNpcList(); return 0; }

        // Sliding Pill Toggle Clicks
        if (id >= ID_CHK_BASE && id < ID_CHK_BASE + (int)g_toggles.size()) {
            size_t idx = (size_t)(id - ID_CHK_BASE);
            g_toggles[idx].state = !g_toggles[idx].state;
            InvalidateRect((HWND)lParam, nullptr, TRUE);
            SaveMemory(0);
            ExecuteCommandsInGame({ g_toggles[idx].state ? g_toggles[idx].cmdOn : g_toggles[idx].cmdOff });
            return 0;
        }
        if (id == ID_CHK_AUTO_RESTORE) {
            g_autoRestore = !g_autoRestore;
            InvalidateRect(g_hChkAutoRestore, nullptr, TRUE);
            SaveMemory(0);
            return 0;
        }
        if (id == ID_CHK_NPC_HOSTILE) {
            g_npcHostile = !g_npcHostile;
            InvalidateRect(g_hChkNpcHostile, nullptr, TRUE);
            SaveMemory(0);
            return 0;
        }

        switch (id) {
        case ID_BTN_RECONNECT: ScanForWitcher3(false); break;
        case ID_BTN_ENABLE_CONSOLE: HandleEnableConsoleClick(); break;

        case ID_BTN_ONECLICK_GOD: {
            std::vector<std::wstring> cmds;
            int onList[] = { 0, 2, 5, 7 };
            for (int idx : onList) if (!g_toggles[idx].state) { SetToggleUI(idx, true); cmds.push_back(g_toggles[idx].cmdOn); }
            cmds.push_back(L"healme"); cmds.push_back(L"RepairAllItems");
            cmds.push_back(L"addmoney(500000)"); cmds.push_back(L"addskillpoints(50)"); cmds.push_back(L"enablemutations(1)");
            SaveMemory(0); AppendLog(L"[一键修改] 执行「爽玩神装模式」..."); ExecuteCommandsInGame(cmds);
            break;
        }
        case ID_BTN_ONECLICK_COMBAT: {
            std::vector<std::wstring> cmds;
            int onList[] = { 2, 4, 5, 6 };
            for (int idx : onList) if (!g_toggles[idx].state) { SetToggleUI(idx, true); cmds.push_back(g_toggles[idx].cmdOn); }
            cmds.push_back(L"healme"); cmds.push_back(L"RepairAllItems");
            SaveMemory(0); AppendLog(L"[一键修改] 执行「战斗爽快模式」..."); ExecuteCommandsInGame(cmds);
            break;
        }
        case ID_BTN_ONECLICK_RICH: {
            std::vector<std::wstring> cmds = {
                L"setlevel(100)", L"addmoney(999999)", L"addskillpoints(100)", L"enablemutations(1)",
                L"ShowAllFT(1)", L"addgwintcards", L"learnallschematics", L"activateAllGlossaryBeastiary"
            };
            AppendLog(L"[一键修改] 执行「满级富豪开局」..."); ExecuteCommandsInGame(cmds);
            break;
        }
        case ID_BTN_ONECLICK_RESET: {
            std::vector<std::wstring> cmds;
            for (size_t i = 0; i < g_toggles.size(); ++i) if (g_toggles[i].state) { SetToggleUI(i, false); cmds.push_back(g_toggles[i].cmdOff); }
            SaveMemory(0);
            if (!cmds.empty()) { AppendLog(L"[一键还原] 关闭全部修改项..."); ExecuteCommandsInGame(cmds); }
            else AppendLog(L"[一键还原] 当前无开启中的开关。");
            break;
        }

        case ID_BTN_MEM_SAVE: {
            int slot = (int)SendMessageW(g_hCmbMemSlot, CB_GETCURSEL, 0, 0) + 1;
            SaveMemory(slot); SaveMemory(0);
            AppendLog(L"[记忆] 已保存到 记忆槽位 " + std::to_wstring(slot));
            MessageBoxW(hwnd, (L"已保存到「记忆槽位 " + std::to_wstring(slot) + L"」！").c_str(), L"保存成功", MB_ICONINFORMATION);
            break;
        }
        case ID_BTN_MEM_LOAD: {
            int slot = (int)SendMessageW(g_hCmbMemSlot, CB_GETCURSEL, 0, 0) + 1;
            if (LoadMemory(slot, true)) { SaveMemory(0); AppendLog(L"[记忆] 已读取并应用 记忆槽位 " + std::to_wstring(slot)); }
            else MessageBoxW(hwnd, L"该记忆槽位尚未保存任何方案。", L"提示", MB_ICONINFORMATION);
            break;
        }
        case ID_BTN_MEM_SYNC_NOW: {
            std::vector<std::wstring> cmds;
            for (const auto& t : g_toggles) if (t.state) cmds.push_back(t.cmdOn);
            if (cmds.empty()) MessageBoxW(hwnd, L"当前没有已开启的开关需要同步。", L"提示", MB_ICONINFORMATION);
            else ExecuteCommandsInGame(cmds);
            break;
        }

        case ID_BTN_ADD_MONEY: SaveMemory(0); ExecuteCommandsInGame({ L"addmoney(" + GetWndTextW(GetDlgItem(hwnd, ID_EDT_MONEY)) + L")" }); break;
        case ID_BTN_REM_MONEY: SaveMemory(0); ExecuteCommandsInGame({ L"removemoney(" + GetWndTextW(GetDlgItem(hwnd, ID_EDT_MONEY)) + L")" }); break;
        case ID_BTN_SET_LEVEL: SaveMemory(0); ExecuteCommandsInGame({ L"setlevel(" + GetWndTextW(GetDlgItem(hwnd, ID_EDT_LEVEL)) + L")" }); break;
        case ID_BTN_LEVELUP: ExecuteCommandsInGame({ L"levelup" }); break;
        case ID_BTN_ADD_EXP: SaveMemory(0); ExecuteCommandsInGame({ L"addexp(" + GetWndTextW(GetDlgItem(hwnd, ID_EDT_EXP)) + L")" }); break;
        case ID_BTN_ADD_SP: SaveMemory(0); ExecuteCommandsInGame({ L"addskillpoints(" + GetWndTextW(GetDlgItem(hwnd, ID_EDT_SP)) + L")" }); break;
        case ID_BTN_SET_SPEED: SaveMemory(0); ExecuteCommandsInGame({ L"slow(" + GetWndTextW(GetDlgItem(hwnd, ID_EDT_SPEED)) + L")" }); break;
        case ID_BTN_SET_TIME: SaveMemory(0); ExecuteCommandsInGame({ L"settime(" + GetWndTextW(GetDlgItem(hwnd, ID_EDT_TIME)) + L",0)" }); break;

        case ID_BTN_HEAL: ExecuteCommandsInGame({ L"healme" }); break;
        case ID_BTN_REPAIR: ExecuteCommandsInGame({ L"RepairAllItems" }); break;
        case ID_BTN_KILLALL: ExecuteCommandsInGame({ L"killall" }); break;
        case ID_BTN_MUTATIONS: ExecuteCommandsInGame({ L"enablemutations(1)" }); break;
        case ID_BTN_GWENT_ALL: ExecuteCommandsInGame({ L"addgwintcards" }); break;
        case ID_BTN_GWENT_WIN: ExecuteCommandsInGame({ L"winGwint(true)" }); break;
        case ID_BTN_SHOW_FT: ExecuteCommandsInGame({ L"ShowAllFT(1)" }); break;
        case ID_BTN_BESTIARY: ExecuteCommandsInGame({ L"activateAllGlossaryBeastiary" }); break;
        case ID_BTN_SCHEMATICS: ExecuteCommandsInGame({ L"learnallschematics" }); break;
        case ID_BTN_KEYS: ExecuteCommandsInGame({ L"addkeys" }); break;
        case ID_BTN_TP_PROLOG: ExecuteCommandsInGame({ L"gotoProlog" }); break;
        case ID_BTN_TP_NOVIGRAD: ExecuteCommandsInGame({ L"gotoNovigrad" }); break;
        case ID_BTN_TP_SKELLIGE: ExecuteCommandsInGame({ L"gotoSkellige" }); break;
        case ID_BTN_TP_KAER: ExecuteCommandsInGame({ L"gotoKaerMorhen" }); break;

        case ID_BTN_ITEM_EXEC_NOW: {
            auto sel = CollectSelectedItems();
            if (sel.empty()) { MessageBoxW(hwnd, L"请先选择至少一件物品。", L"提示", MB_ICONINFORMATION); break; }
            std::vector<std::wstring> cmds; for (auto& q : sel) cmds.push_back(q.command);
            ExecuteCommandsInGame(cmds); break;
        }
        case ID_BTN_ITEM_ADD_QUEUE: {
            auto sel = CollectSelectedItems();
            if (sel.empty()) { MessageBoxW(hwnd, L"请先选择至少一件物品。", L"提示", MB_ICONINFORMATION); break; }
            for (auto& q : sel) AddToQueue(q.type, q.name, q.command);
            break;
        }
        case ID_BTN_ITEM_IMPORT_CSV: ImportCsvToDb(false); break;

        case ID_BTN_NPC_EXEC_NOW: {
            auto sel = CollectSelectedNpcs();
            if (sel.empty()) { MessageBoxW(hwnd, L"请先选择至少一个生物或 BOSS。", L"提示", MB_ICONINFORMATION); break; }
            std::vector<std::wstring> cmds; for (auto& q : sel) cmds.push_back(q.command);
            ExecuteCommandsInGame(cmds); break;
        }
        case ID_BTN_NPC_ADD_QUEUE: {
            auto sel = CollectSelectedNpcs();
            if (sel.empty()) { MessageBoxW(hwnd, L"请先选择至少一个生物或 BOSS。", L"提示", MB_ICONINFORMATION); break; }
            for (auto& q : sel) AddToQueue(q.type, q.name, q.command);
            break;
        }
        case ID_BTN_NPC_IMPORT_CSV: ImportCsvToDb(true); break;
        case ID_BTN_PRESET_WILDHUNT:
            AddToQueue(L"BOSS", L"狂猎之王 艾瑞丁", L"spawn('eredin', 1, 14, true)");
            AddToQueue(L"BOSS", L"狂猎将军 伊勒瑞斯", L"spawn('imlerith', 1, 14, true)");
            AddToQueue(L"BOSS", L"狂猎导航员 卡兰希尔", L"spawn('caranthir', 1, 16, true)");
            break;
        case ID_BTN_PRESET_HOS_BOSS:
            AddToQueue(L"BOSS", L"蟾蜍王子", L"spawn('mon_toad', 1, 14, true)");
            AddToQueue(L"BOSS", L"看门人", L"spawn('caretaker', 1, 12, true)");
            AddToQueue(L"BOSS", L"爱丽丝的最大恐惧", L"spawn('ethereal', 1, 12, true)");
            break;
        case ID_BTN_PRESET_BAW_VAMP:
            AddToQueue(L"BOSS", L"高阶吸血鬼 狄拉夫", L"spawn('dettlaff', 1, 14, true)");
            AddToQueue(L"精英", L"布鲁克萨 x2", L"spawn('bruxa', 2, 12, true)");
            AddToQueue(L"精英", L"阿尔卑 x2", L"spawn('alp', 2, 12, true)");
            break;

        case ID_BTN_CUSTOM_EXEC:
        case ID_BTN_CUSTOM_QUEUE: {
            std::wstringstream ss(GetWndTextW(g_hEdtCustomCmd));
            std::wstring line; std::vector<std::wstring> cmds;
            while (std::getline(ss, line)) { line = TrimW(line); if (!line.empty()) cmds.push_back(line); }
            if (cmds.empty()) break;
            if (id == ID_BTN_CUSTOM_EXEC) ExecuteCommandsInGame(cmds);
            else for (auto& c : cmds) AddToQueue(L"自定义", c, c);
            break;
        }

        case ID_BTN_Q_PRESET_WOLF:
            AddToQueue(L"护甲", L"宗师狼学派护甲", L"additem('Wolf Armor 4', 1)");
            AddToQueue(L"护甲", L"宗师狼学派裤子", L"additem('Wolf Pants 5', 1)");
            AddToQueue(L"护甲", L"宗师狼学派靴子", L"additem('Wolf Boots 5', 1)");
            AddToQueue(L"护甲", L"宗师狼学派手套", L"additem('Wolf Gloves 5', 1)");
            AddToQueue(L"武器", L"陶森特骑士钢剑", L"additem('Knights steel sword 3', 1)");
            AddToQueue(L"武器", L"湖女之剑(血与酒)", L"additem('Aerondight EP2', 1)");
            break;
        case ID_BTN_Q_PRESET_NEXTGEN:
            AddToQueue(L"4.04", L"宗师遗忘的狼护甲", L"additem('Netflix Armor 2', 1)");
            AddToQueue(L"4.04", L"宗师遗忘的狼裤子", L"additem('Netflix Pants 2', 1)");
            AddToQueue(L"4.04", L"宗师遗忘的狼靴子", L"additem('Netflix Boots 2', 1)");
            AddToQueue(L"4.04", L"宗师遗忘的狼手套", L"additem('Netflix Gloves 2', 1)");
            AddToQueue(L"4.04", L"宗师遗忘的狼钢剑", L"additem('Netflix steel sword 2', 1)");
            AddToQueue(L"4.04", L"宗师遗忘的狼银剑", L"additem('Netflix silver sword 2', 1)");
            break;
        case ID_BTN_Q_REMOVE: {
            std::vector<int> toDel; int idx = -1;
            while ((idx = ListView_GetNextItem(g_hLvQueue, idx, LVNI_SELECTED)) != -1) toDel.push_back(idx);
            std::sort(toDel.rbegin(), toDel.rend());
            for (int i : toDel) if (i >= 0 && i < (int)g_queue.size()) g_queue.erase(g_queue.begin() + i);
            RefreshQueueList();
            break;
        }
        case ID_BTN_Q_CLEAR: g_queue.clear(); RefreshQueueList(); break;
        case ID_BTN_Q_COPY: {
            std::wstring all; for (auto& q : g_queue) all += q.command + L"\r\n";
            if (!all.empty()) { CopyTextToClipboard(all); AppendLog(L"[剪贴板] 已复制 " + std::to_wstring(g_queue.size()) + L" 条命令。"); }
            break;
        }
        case ID_BTN_Q_EXECUTE: {
            if (g_queue.empty()) { MessageBoxW(hwnd, L"批量队列为空，请先添加物品或 BOSS。", L"提示", MB_ICONINFORMATION); break; }
            std::vector<std::wstring> cmds; for (auto& q : g_queue) cmds.push_back(q.command);
            ExecuteCommandsInGame(cmds);
            break;
        }
        }
        return 0;
    }

    case WM_DESTROY:
        SaveMemory(0);
        KillTimer(hwnd, ID_TIMER_SCAN);
        if (g_hCurItemPreview) DeleteObject(g_hCurItemPreview);
        if (g_hCurNpcPreview) DeleteObject(g_hCurNpcPreview);
        if (g_imlItems) ImageList_Destroy(g_imlItems);
        if (g_imlNpcs) ImageList_Destroy(g_imlNpcs);
        delete g_bmpItemAtlas;
        delete g_bmpNpcAtlas;
        if (g_brBg) DeleteObject(g_brBg);
        if (g_brHeader) DeleteObject(g_brHeader);
        if (g_brCard) DeleteObject(g_brCard);
        if (g_brInput) DeleteObject(g_brInput);
        if (g_hFont) DeleteObject(g_hFont);
        if (g_hFontBold) DeleteObject(g_hFontBold);
        if (g_hFontTitle) DeleteObject(g_hFontTitle);
        if (g_hFontSmall) DeleteObject(g_hFontSmall);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    g_hInst = hInst;
    GdiplusStartupInput gdiInput;
    GdiplusStartup(&g_gdiToken, &gdiInput, nullptr);
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.lpszClassName = L"W3NextGenTrainerV2DarkWnd";
    RegisterClassExW(&wc);

    int winW = 1180, winH = 795;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName,
        L"巫师3：狂猎 次世代重制版 (v4.04) 外部图鉴修改器 v2.0",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        sx, sy, winW, winH, nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    GdiplusShutdown(g_gdiToken);
    return (int)msg.wParam;
}
