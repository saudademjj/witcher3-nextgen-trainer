#ifdef _WIN32

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <atomic>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "core/trainer_core.hpp"
#include "win32/win32_fixes.hpp"

namespace {

constexpr UINT kMsgProgress = WM_APP + 1;
constexpr UINT_PTR kTimerSearchDebounce = 101;
constexpr int kHotkeyCancel = 1;
constexpr int kHotkeyGodMode = 2;

enum ControlId : int {
    kIdBtnDetect = 1001,
    kIdBtnEnableIni,
    kIdBtnPresetGod,
    kIdBtnPresetMax,
    kIdBtnPresetExplore,
    kIdBtnPresetRich,
    kIdEditHour,
    kIdEditMin,
    kIdBtnSetTime,
    kIdEditSearch,
    kIdComboCat,
    kIdBtnImportCsv,
    kIdListCatalog,
    kIdEditQty,
    kIdBtnAddQueue,
    kIdListQueue,
    kIdBtnRunQueue,
    kIdBtnStopQueue,
    kIdBtnClearQueue,
    kIdStatusBar
};

struct CatalogEntry {
    std::string id;
    std::string name;
    std::string category;
    bool isNpc = false;
};

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (len <= 0) return L"";
    std::wstring out(static_cast<std::size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), len);
    return out;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return "";
    std::string out(static_cast<std::size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), len, nullptr, nullptr);
    return out;
}

void SendScanKey(WORD sc, bool keyUp) {
    INPUT inp{};
    inp.type = INPUT_KEYBOARD;
    inp.ki.wScan = sc;
    inp.ki.dwFlags = KEYEVENTF_SCANCODE | (keyUp ? KEYEVENTF_KEYUP : 0);
    SendInput(1, &inp, sizeof(inp));
}

void SendVkCombo(WORD modVk, WORD keyVk) {
    INPUT in[4]{};
    in[0].type = INPUT_KEYBOARD; in[0].ki.wVk = modVk;
    in[1].type = INPUT_KEYBOARD; in[1].ki.wVk = keyVk;
    in[2].type = INPUT_KEYBOARD; in[2].ki.wVk = keyVk; in[2].ki.dwFlags = KEYEVENTF_KEYUP;
    in[3].type = INPUT_KEYBOARD; in[3].ki.wVk = modVk; in[3].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(4, in, sizeof(INPUT));
}

void SendVkTap(WORD vk) {
    INPUT in[2]{};
    in[0].type = INPUT_KEYBOARD; in[0].ki.wVk = vk;
    in[1].type = INPUT_KEYBOARD; in[1].ki.wVk = vk; in[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, in, sizeof(INPUT));
}

class ConsoleGameBridge final : public w3trainer::IGameBridge {
public:
    void SetTargetWindow(HWND hwnd) { targetHwnd_.store(hwnd); }
    HWND GetTargetWindow() const { return targetHwnd_.load(); }

    bool IsGameReady() const override {
        HWND hwnd = targetHwnd_.load();
        return hwnd != nullptr && w3trainer::win32::IsValidWitcherMainWindow(hwnd);
    }

    w3trainer::BridgeResult ExecuteCommand(const std::string& command) override {
        HWND hwnd = targetHwnd_.load();
        if (!w3trainer::win32::IsValidWitcherMainWindow(hwnd)) {
            return {false, "Witcher 3 main window not ready"};
        }
        w3trainer::win32::ClipboardTransaction clipGuard(nullptr);
        std::wstring wcmd = Utf8ToWide(command);
        if (OpenClipboard(nullptr)) {
            EmptyClipboard();
            SIZE_T bytes = (wcmd.size() + 1) * sizeof(wchar_t);
            HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (hMem) {
                void* dst = GlobalLock(hMem);
                if (dst) {
                    std::memcpy(dst, wcmd.c_str(), bytes);
                    GlobalUnlock(hMem);
                    SetClipboardData(CF_UNICODETEXT, hMem);
                } else {
                    GlobalFree(hMem);
                }
            }
            CloseClipboard();
        }

        SetForegroundWindow(hwnd);
        Sleep(40);
        WORD consoleSc = w3trainer::win32::ResolveConsoleScanCode();
        SendScanKey(consoleSc, false);
        SendScanKey(consoleSc, true);
        Sleep(70);
        SendVkCombo(VK_CONTROL, 'V');
        Sleep(40);
        SendVkTap(VK_RETURN);
        Sleep(50);
        SendScanKey(consoleSc, false);
        SendScanKey(consoleSc, true);
        Sleep(40);
        return {true, ""};
    }

private:
    std::atomic<HWND> targetHwnd_{nullptr};
};

struct AppState {
    HWND hwndMain = nullptr;
    HWND hBtnDetect = nullptr;
    HWND hBtnEnableIni = nullptr;
    HWND hBtnPresetGod = nullptr;
    HWND hBtnPresetMax = nullptr;
    HWND hBtnPresetExplore = nullptr;
    HWND hBtnPresetRich = nullptr;
    HWND hEditHour = nullptr;
    HWND hEditMin = nullptr;
    HWND hBtnSetTime = nullptr;
    HWND hEditSearch = nullptr;
    HWND hComboCat = nullptr;
    HWND hBtnImportCsv = nullptr;
    HWND hListCatalog = nullptr;
    HWND hEditQty = nullptr;
    HWND hBtnAddQueue = nullptr;
    HWND hListQueue = nullptr;
    HWND hBtnRunQueue = nullptr;
    HWND hBtnStopQueue = nullptr;
    HWND hBtnClearQueue = nullptr;
    HWND hStatusBar = nullptr;

    HFONT hFont = nullptr;
    HBRUSH hBgBrush = nullptr;
    UINT dpi = 96;

    std::wstring detectedGameRoot;
    std::vector<CatalogEntry> catalog;
    std::vector<std::size_t> filteredIndices;
    std::vector<std::string> queueCommands;

    ConsoleGameBridge bridge;
    std::unique_ptr<w3trainer::win32::AsyncCommandQueue> executor;
    std::unique_ptr<w3trainer::win32::HotkeyManager> hotkeys;
};

AppState gApp;

int ScaleDpi(int px) {
    return MulDiv(px, static_cast<int>(gApp.dpi), 96);
}

void SetStatus(const std::wstring& msg) {
    if (gApp.hStatusBar) {
        SetWindowTextW(gApp.hStatusBar, msg.c_str());
    }
}

void InitDefaultCatalog() {
    gApp.catalog = {
        {"Aerondight EP2", "Aerondight (Silver Sword)", "Weapons", false},
        {"Steel sword 10", "Toussaint Knight's Steel Sword", "Weapons", false},
        {"Lynx Armor 4", "Grandmaster Feline Armor", "Armor", false},
        {"Wolf Armor 4", "Grandmaster Wolven Armor", "Armor", false},
        {"Bear Armor 4", "Grandmaster Ursine Armor", "Armor", false},
        {"Swallow 3", "Superior Swallow Potion", "Alchemy", false},
        {"White Raffards Decoction 3", "Superior White Raffard's Decoction", "Alchemy", false},
        {"Crowns", "Gold Crowns (addmoney)", "Currency", false},
        {"eredin", "Eredin (Wild Hunt King)", "Bosses", true},
        {"detlaff_vampire", "Dettlaff Higher Vampire", "Bosses", true},
        {"imlerith", "Imlerith", "Bosses", true},
        {"caranthir", "Caranthir", "Bosses", true},
        {"griffin", "Royal Griffin", "Creatures", true},
        {"leshen", "Ancient Leshen", "Creatures", true},
        {"fiend", "Fiend", "Creatures", true}
    };
}

void RefreshCategories() {
    SendMessageW(gApp.hComboCat, CB_RESETCONTENT, 0, 0);
    SendMessageW(gApp.hComboCat, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"All"));
    std::set<std::string> cats;
    for (const auto& e : gApp.catalog) {
        if (!e.category.empty()) {
            cats.insert(e.category);
        }
    }
    for (const auto& c : cats) {
        std::wstring wc = Utf8ToWide(c);
        SendMessageW(gApp.hComboCat, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(wc.c_str()));
    }
    SendMessageW(gApp.hComboCat, CB_SETCURSEL, 0, 0);
}

void ApplyCatalogFilter() {
    wchar_t qBuf[256]{};
    GetWindowTextW(gApp.hEditSearch, qBuf, 256);
    std::string query = WideToUtf8(qBuf);

    std::string selectedCat = "All";
    LRESULT idx = SendMessageW(gApp.hComboCat, CB_GETCURSEL, 0, 0);
    if (idx > 0) {
        wchar_t cBuf[128]{};
        SendMessageW(gApp.hComboCat, CB_GETLBTEXT, static_cast<WPARAM>(idx), reinterpret_cast<LPARAM>(cBuf));
        selectedCat = WideToUtf8(cBuf);
    }

    gApp.filteredIndices.clear();
    for (std::size_t i = 0; i < gApp.catalog.size(); ++i) {
        const auto& e = gApp.catalog[i];
        if (selectedCat != "All" && e.category != selectedCat) {
            continue;
        }
        if (w3trainer::FuzzyMatch(e.name + " " + e.id + " " + e.category, query)) {
            gApp.filteredIndices.push_back(i);
        }
    }
    (void)ListView_SetItemCountEx(gApp.hListCatalog, static_cast<int>(gApp.filteredIndices.size()), LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);
    InvalidateRect(gApp.hListCatalog, nullptr, TRUE);
}

void RefreshQueueUi() {
    SendMessageW(gApp.hListQueue, LB_RESETCONTENT, 0, 0);
    for (const auto& cmd : gApp.queueCommands) {
        std::wstring wc = Utf8ToWide(cmd);
        SendMessageW(gApp.hListQueue, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(wc.c_str()));
    }
}

void EnqueueCommands(std::vector<std::string> cmds) {
    if (cmds.empty()) return;
    if (!gApp.bridge.IsGameReady()) {
        SetStatus(L"Game not detected or not ready. Click 'Detect Witcher 3' first.");
        return;
    }
    gApp.executor->EnqueueBatch(std::move(cmds));
    SetStatus(L"Executing commands asynchronously... (Ctrl+Shift+E to emergency cancel)");
}

struct EnumCtx {
    DWORD pid = 0;
    HWND found = nullptr;
};

BOOL CALLBACK EnumMainWindowProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<EnumCtx*>(lParam);
    DWORD winPid = 0;
    GetWindowThreadProcessId(hwnd, &winPid);
    if (winPid == ctx->pid && w3trainer::win32::IsValidWitcherMainWindow(hwnd)) {
        ctx->found = hwnd;
        return FALSE;
    }
    return TRUE;
}

void DetectWitcher3() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        SetStatus(L"Failed to enumerate running processes.");
        return;
    }
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    DWORD foundPid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, L"witcher3.exe") == 0) {
                foundPid = pe.th32ProcessID;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);

    if (foundPid == 0) {
        gApp.bridge.SetTargetWindow(nullptr);
        SetStatus(L"witcher3.exe is not running.");
        return;
    }

    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, foundPid);
    if (hProc) {
        wchar_t pathBuf[MAX_PATH * 2]{};
        DWORD sz = MAX_PATH * 2;
        if (QueryFullProcessImageNameW(hProc, 0, pathBuf, &sz)) {
            std::string root = w3trainer::ResolveWitcherRootFromExe(WideToUtf8(pathBuf));
            gApp.detectedGameRoot = Utf8ToWide(root);
        }
        CloseHandle(hProc);
    }

    EnumCtx ctx{foundPid, nullptr};
    EnumWindows(EnumMainWindowProc, reinterpret_cast<LPARAM>(&ctx));
    gApp.bridge.SetTargetWindow(ctx.found);
    if (ctx.found) {
        SetStatus(L"Connected to Witcher 3 (PID " + std::to_wstring(foundPid) + L"). Ready.");
    } else {
        SetStatus(L"Found witcher3.exe (PID " + std::to_wstring(foundPid) + L"), waiting for main window.");
    }
}

void ImportCsvFile(HWND hwnd) {
    wchar_t fileBuf[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameW(&ofn)) return;

    std::ifstream in(fileBuf);
    if (!in) {
        SetStatus(L"Failed to open selected CSV file.");
        return;
    }
    std::string line;
    std::size_t added = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto fields = w3trainer::ParseCsvLine(line);
        if (fields.size() >= 3 && !fields[0].empty() && fields[0] != "id") {
            bool isNpc = (fields.size() >= 4 && w3trainer::ToLowerAscii(fields[3]) == "npc");
            gApp.catalog.push_back({fields[0], fields[1], fields[2], isNpc});
            ++added;
        }
    }
    RefreshCategories();
    ApplyCatalogFilter();
    SetStatus(L"Imported " + std::to_wstring(added) + L" entries from CSV.");
}

void ApplyFontToAll(HWND hwnd) {
    if (gApp.hFont) DeleteObject(gApp.hFont);
    gApp.hFont = CreateFontW(
        -ScaleDpi(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    EnumChildWindows(hwnd, [](HWND child, LPARAM lParam) -> BOOL {
        SendMessageW(child, WM_SETFONT, static_cast<WPARAM>(lParam), TRUE);
        return TRUE;
    }, reinterpret_cast<LPARAM>(gApp.hFont));
}

void LayoutControls(HWND hwnd) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int m = ScaleDpi(12);
    int btnH = ScaleDpi(30);
    int row1Y = m;
    int row2Y = row1Y + btnH + ScaleDpi(8);
    int row3Y = row2Y + btnH + ScaleDpi(10);
    int statusH = ScaleDpi(24);
    int contentH = std::max(ScaleDpi(200), h - row3Y - statusH - m * 2);
    int leftW = (w - m * 3) * 62 / 100;
    int rightX = m * 2 + leftW;
    int rightW = std::max(ScaleDpi(200), w - rightX - m);

    MoveWindow(gApp.hBtnDetect, m, row1Y, ScaleDpi(145), btnH, TRUE);
    MoveWindow(gApp.hBtnEnableIni, m + ScaleDpi(153), row1Y, ScaleDpi(165), btnH, TRUE);
    MoveWindow(gApp.hBtnPresetGod, m + ScaleDpi(326), row1Y, ScaleDpi(110), btnH, TRUE);
    MoveWindow(gApp.hBtnPresetMax, m + ScaleDpi(444), row1Y, ScaleDpi(110), btnH, TRUE);
    MoveWindow(gApp.hBtnPresetExplore, m + ScaleDpi(562), row1Y, ScaleDpi(110), btnH, TRUE);
    MoveWindow(gApp.hBtnPresetRich, m + ScaleDpi(680), row1Y, ScaleDpi(110), btnH, TRUE);

    MoveWindow(gApp.hEditSearch, m, row2Y, ScaleDpi(220), btnH, TRUE);
    MoveWindow(gApp.hComboCat, m + ScaleDpi(228), row2Y, ScaleDpi(140), ScaleDpi(200), TRUE);
    MoveWindow(gApp.hBtnImportCsv, m + ScaleDpi(376), row2Y, ScaleDpi(110), btnH, TRUE);
    MoveWindow(gApp.hEditHour, m + ScaleDpi(502), row2Y, ScaleDpi(48), btnH, TRUE);
    MoveWindow(gApp.hEditMin, m + ScaleDpi(556), row2Y, ScaleDpi(48), btnH, TRUE);
    MoveWindow(gApp.hBtnSetTime, m + ScaleDpi(610), row2Y, ScaleDpi(110), btnH, TRUE);

    MoveWindow(gApp.hListCatalog, m, row3Y, leftW, contentH - btnH - ScaleDpi(8), TRUE);
    int bottomLeftY = row3Y + contentH - btnH;
    MoveWindow(gApp.hEditQty, m, bottomLeftY, ScaleDpi(70), btnH, TRUE);
    MoveWindow(gApp.hBtnAddQueue, m + ScaleDpi(78), bottomLeftY, ScaleDpi(160), btnH, TRUE);

    MoveWindow(gApp.hListQueue, rightX, row3Y, rightW, contentH - btnH - ScaleDpi(8), TRUE);
    int qBtnW = (rightW - ScaleDpi(16)) / 3;
    MoveWindow(gApp.hBtnRunQueue, rightX, bottomLeftY, qBtnW, btnH, TRUE);
    MoveWindow(gApp.hBtnStopQueue, rightX + qBtnW + ScaleDpi(8), bottomLeftY, qBtnW, btnH, TRUE);
    MoveWindow(gApp.hBtnClearQueue, rightX + (qBtnW + ScaleDpi(8)) * 2, bottomLeftY, qBtnW, btnH, TRUE);

    MoveWindow(gApp.hStatusBar, m, h - statusH - ScaleDpi(4), w - m * 2, statusH, TRUE);
}

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            gApp.hwndMain = hwnd;
            gApp.hBgBrush = CreateSolidBrush(RGB(22, 24, 30));
            BOOL dark = TRUE;
            DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

            HINSTANCE hInst = GetModuleHandleW(nullptr);
            gApp.hBtnDetect = CreateWindowW(L"BUTTON", L"Detect Witcher 3", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnDetect)), hInst, nullptr);
            gApp.hBtnEnableIni = CreateWindowW(L"BUTTON", L"Safe Enable general.ini", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnEnableIni)), hInst, nullptr);
            gApp.hBtnPresetGod = CreateWindowW(L"BUTTON", L"God Preset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnPresetGod)), hInst, nullptr);
            gApp.hBtnPresetMax = CreateWindowW(L"BUTTON", L"Max Level", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnPresetMax)), hInst, nullptr);
            gApp.hBtnPresetExplore = CreateWindowW(L"BUTTON", L"Unlock Map", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnPresetExplore)), hInst, nullptr);
            gApp.hBtnPresetRich = CreateWindowW(L"BUTTON", L"+50k Crowns", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnPresetRich)), hInst, nullptr);

            gApp.hEditSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdEditSearch)), hInst, nullptr);
            gApp.hComboCat = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdComboCat)), hInst, nullptr);
            gApp.hBtnImportCsv = CreateWindowW(L"BUTTON", L"Import CSV", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnImportCsv)), hInst, nullptr);
            gApp.hEditHour = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"12", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdEditHour)), hInst, nullptr);
            gApp.hEditMin = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdEditMin)), hInst, nullptr);
            gApp.hBtnSetTime = CreateWindowW(L"BUTTON", L"Set Time", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnSetTime)), hInst, nullptr);

            gApp.hListCatalog = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_OWNERDATA, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdListCatalog)), hInst, nullptr);
            ListView_SetExtendedListViewStyle(gApp.hListCatalog, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
            LVCOLUMNW col{};
            col.mask = LVCF_TEXT | LVCF_WIDTH;
            col.cx = ScaleDpi(210); col.pszText = const_cast<LPWSTR>(L"Name"); ListView_InsertColumn(gApp.hListCatalog, 0, &col);
            col.cx = ScaleDpi(150); col.pszText = const_cast<LPWSTR>(L"ID"); ListView_InsertColumn(gApp.hListCatalog, 1, &col);
            col.cx = ScaleDpi(110); col.pszText = const_cast<LPWSTR>(L"Category"); ListView_InsertColumn(gApp.hListCatalog, 2, &col);

            gApp.hEditQty = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdEditQty)), hInst, nullptr);
            gApp.hBtnAddQueue = CreateWindowW(L"BUTTON", L"Add to Batch Queue", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnAddQueue)), hInst, nullptr);

            gApp.hListQueue = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdListQueue)), hInst, nullptr);
            gApp.hBtnRunQueue = CreateWindowW(L"BUTTON", L"Run Queue", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnRunQueue)), hInst, nullptr);
            gApp.hBtnStopQueue = CreateWindowW(L"BUTTON", L"Emergency Stop", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnStopQueue)), hInst, nullptr);
            gApp.hBtnClearQueue = CreateWindowW(L"BUTTON", L"Clear Queue", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdBtnClearQueue)), hInst, nullptr);

            gApp.hStatusBar = CreateWindowW(L"STATIC", L"Ready. Press Ctrl+Shift+E anytime to emergency cancel queue.", WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kIdStatusBar)), hInst, nullptr);

            InitDefaultCatalog();
            RefreshCategories();
            ApplyCatalogFilter();
            ApplyFontToAll(hwnd);

            gApp.executor = std::make_unique<w3trainer::win32::AsyncCommandQueue>(
                gApp.bridge,
                [hwnd](std::size_t done, std::size_t total, const std::string& cmd, bool ok) {
                    auto* text = new std::wstring(
                        L"[" + std::to_wstring(done) + L"/" + std::to_wstring(total) + L"] " +
                        (ok ? L"OK: " : L"FAIL: ") + Utf8ToWide(cmd));
                    PostMessageW(hwnd, kMsgProgress, 0, reinterpret_cast<LPARAM>(text));
                });

            gApp.hotkeys = std::make_unique<w3trainer::win32::HotkeyManager>(hwnd);
            gApp.hotkeys->Register(kHotkeyCancel, MOD_CONTROL | MOD_SHIFT, 'E');
            gApp.hotkeys->Register(kHotkeyGodMode, MOD_CONTROL | MOD_SHIFT, 'G');
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = ScaleDpi(860);
            mmi->ptMinTrackSize.y = ScaleDpi(540);
            return 0;
        }
        case WM_SIZE:
            LayoutControls(hwnd);
            return 0;
        case WM_DPICHANGED: {
            gApp.dpi = HIWORD(wParam);
            ApplyFontToAll(hwnd);
            auto* suggested = reinterpret_cast<RECT*>(lParam);
            SetWindowPos(hwnd, nullptr, suggested->left, suggested->top,
                         suggested->right - suggested->left, suggested->bottom - suggested->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            LayoutControls(hwnd);
            return 0;
        }
        case WM_TIMER:
            if (wParam == kTimerSearchDebounce) {
                KillTimer(hwnd, kTimerSearchDebounce);
                ApplyCatalogFilter();
            }
            return 0;
        case WM_HOTKEY:
            if (static_cast<int>(wParam) == kHotkeyCancel) {
                gApp.executor->RequestEmergencyCancel();
                SetStatus(L"Emergency cancel triggered via Ctrl+Shift+E.");
            } else if (static_cast<int>(wParam) == kHotkeyGodMode) {
                EnqueueCommands({"god"});
            }
            return 0;
        case kMsgProgress: {
            std::unique_ptr<std::wstring> text(reinterpret_cast<std::wstring*>(lParam));
            if (text) SetStatus(*text);
            return 0;
        }
        case WM_NOTIFY: {
            auto* nm = reinterpret_cast<NMHDR*>(lParam);
            if (nm->idFrom == kIdListCatalog && nm->code == LVN_GETDISPINFOW) {
                auto* di = reinterpret_cast<NMLVDISPINFOW*>(lParam);
                int row = di->item.iItem;
                if (row >= 0 && static_cast<std::size_t>(row) < gApp.filteredIndices.size()) {
                    const auto& e = gApp.catalog[gApp.filteredIndices[static_cast<std::size_t>(row)]];
                    std::wstring val;
                    if (di->item.iSubItem == 0) val = Utf8ToWide(e.name);
                    else if (di->item.iSubItem == 1) val = Utf8ToWide(e.id);
                    else if (di->item.iSubItem == 2) val = Utf8ToWide(e.category);
                    lstrcpynW(di->item.pszText, val.c_str(), di->item.cchTextMax);
                }
            }
            return 0;
        }
        case WM_COMMAND: {
            WORD id = LOWORD(wParam);
            WORD code = HIWORD(wParam);
            if (id == kIdEditSearch && code == EN_CHANGE) {
                SetTimer(hwnd, kTimerSearchDebounce, 150, nullptr);
            } else if (id == kIdComboCat && code == CBN_SELCHANGE) {
                ApplyCatalogFilter();
            } else if (id == kIdBtnDetect) {
                DetectWitcher3();
            } else if (id == kIdBtnEnableIni) {
                if (gApp.detectedGameRoot.empty()) {
                    DetectWitcher3();
                }
                if (gApp.detectedGameRoot.empty()) {
                    SetStatus(L"Game root unknown. Launch Witcher 3 and click Detect first.");
                } else {
                    std::wstring iniPath = gApp.detectedGameRoot + L"\\bin\\config\\base\\general.ini";
                    std::string err;
                    if (w3trainer::win32::EnableGeneralIniFileSafe(iniPath, err)) {
                        SetStatus(L"general.ini safely patched (original .bak preserved).");
                    } else {
                        SetStatus(L"general.ini patch failed: " + Utf8ToWide(err));
                    }
                }
            } else if (id == kIdBtnPresetGod) {
                EnqueueCommands({"god", "healme", "cat(1)"});
            } else if (id == kIdBtnPresetMax) {
                EnqueueCommands({"setlevel(100)", "addskillpoints(50)"});
            } else if (id == kIdBtnPresetExplore) {
                EnqueueCommands({"ShowAllFT(1)", "AllowFT(1)"});
            } else if (id == kIdBtnPresetRich) {
                EnqueueCommands({"addmoney(50000)"});
            } else if (id == kIdBtnSetTime) {
                int h = GetDlgItemInt(hwnd, kIdEditHour, nullptr, FALSE);
                int m = GetDlgItemInt(hwnd, kIdEditMin, nullptr, FALSE);
                EnqueueCommands({w3trainer::FormatSetTimeCommand(h, m)});
            } else if (id == kIdBtnImportCsv) {
                ImportCsvFile(hwnd);
            } else if (id == kIdBtnAddQueue) {
                int sel = ListView_GetNextItem(gApp.hListCatalog, -1, LVNI_SELECTED);
                if (sel >= 0 && static_cast<std::size_t>(sel) < gApp.filteredIndices.size()) {
                    const auto& e = gApp.catalog[gApp.filteredIndices[static_cast<std::size_t>(sel)]];
                    UINT qty = std::max<UINT>(1, GetDlgItemInt(hwnd, kIdEditQty, nullptr, FALSE));
                    std::string safeId = w3trainer::SanitizeConsoleArg(e.id);
                    std::string cmd = e.isNpc
                        ? ("spawn('" + safeId + "', " + std::to_string(qty) + ")")
                        : (e.id == "Crowns" ? ("addmoney(" + std::to_string(qty * 1000) + ")")
                                            : ("additem('" + safeId + "', " + std::to_string(qty) + ")"));
                    gApp.queueCommands.push_back(cmd);
                    RefreshQueueUi();
                }
            } else if (id == kIdBtnRunQueue) {
                EnqueueCommands(gApp.queueCommands);
            } else if (id == kIdBtnStopQueue) {
                gApp.executor->RequestEmergencyCancel();
                SetStatus(L"Emergency stop requested.");
            } else if (id == kIdBtnClearQueue) {
                gApp.queueCommands.clear();
                RefreshQueueUi();
            }
            return 0;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, RGB(220, 224, 232));
            SetBkColor(hdc, RGB(22, 24, 30));
            return reinterpret_cast<LRESULT>(gApp.hBgBrush);
        }
        case WM_ERASEBKGND: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            RECT rc{};
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, gApp.hBgBrush);
            return 1;
        }
        case WM_DESTROY:
            if (gApp.hotkeys) gApp.hotkeys->UnregisterAll();
            if (gApp.executor) gApp.executor->Stop();
            if (gApp.hFont) DeleteObject(gApp.hFont);
            if (gApp.hBgBrush) DeleteObject(gApp.hBgBrush);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

}  // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow) {
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"Witcher3NextGenTrainerV3";
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName, L"Witcher 3 Next-Gen External Trainer v3.0",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1080, 680,
        nullptr, nullptr, hInstance, nullptr);
    if (!hwnd) return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

#endif
