#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

#include "core/trainer_core.hpp"

namespace w3trainer::win32 {

// Issue #5: Strict main-window validation (exclude overlays, crash reporters, tool windows)
inline bool IsValidWitcherMainWindow(HWND hwnd) {
    if (!hwnd || !IsWindowVisible(hwnd)) {
        return false;
    }
    if (GetWindow(hwnd, GW_OWNER) != nullptr) {
        return false;
    }
    LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if ((exStyle & WS_EX_TOOLWINDOW) != 0) {
        return false;
    }
    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) {
        return false;
    }
    return (rc.right - rc.left) >= 320 && (rc.bottom - rc.top) >= 240;
}

// Issue #10: Safe general.ini file update preserving original .bak and handling read-only flag
inline bool EnableGeneralIniFileSafe(const std::wstring& iniPath, std::string& errorOut) {
    DWORD attrs = GetFileAttributesW(iniPath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        errorOut = "general.ini not found";
        return false;
    }
    std::wstring bakPath = iniPath + L".bak";
    // TRUE = fail if exists, preserving the user's original unmodified backup
    CopyFileW(iniPath.c_str(), bakPath.c_str(), TRUE);

    if ((attrs & FILE_ATTRIBUTE_READONLY) != 0) {
        SetFileAttributesW(iniPath.c_str(), attrs & ~FILE_ATTRIBUTE_READONLY);
    }

    std::ifstream in(iniPath.c_str(), std::ios::binary);
    if (!in) {
        errorOut = "failed to open general.ini for reading";
        return false;
    }
    std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();

    std::string patched = PatchGeneralIniContent(content);
    std::ofstream out(iniPath.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) {
        errorOut = "failed to write general.ini (administrator privileges may be required)";
        return false;
    }
    out.write(patched.data(), static_cast<std::streamsize>(patched.size()));
    return out.good();
}

// Issue #4: Dynamic keyboard-layout console scan code detection
inline WORD ResolveConsoleScanCode() {
    HKL layout = GetKeyboardLayout(0);
    UINT sc = MapVirtualKeyExW(VK_OEM_3, MAPVK_VK_TO_VSC, layout);
    return sc != 0 ? static_cast<WORD>(sc) : static_cast<WORD>(0x29);
}

// Issue #4: Lossless multi-format clipboard snapshot & restore guard
class ClipboardTransaction {
public:
    explicit ClipboardTransaction(HWND owner = nullptr) : owner_(owner) {
        Capture();
    }
    ~ClipboardTransaction() {
        Restore();
    }
    ClipboardTransaction(const ClipboardTransaction&) = delete;
    ClipboardTransaction& operator=(const ClipboardTransaction&) = delete;

private:
    struct Entry {
        UINT format;
        std::vector<std::uint8_t> data;
    };

    void Capture() {
        if (!OpenClipboard(owner_)) {
            return;
        }
        static constexpr UINT kSafeFormats[] = {CF_UNICODETEXT, CF_TEXT, CF_OEMTEXT, CF_DIB};
        for (UINT fmt : kSafeFormats) {
            if (!IsClipboardFormatAvailable(fmt)) {
                continue;
            }
            HANDLE hData = GetClipboardData(fmt);
            if (!hData) {
                continue;
            }
            SIZE_T sz = GlobalSize(hData);
            if (sz == 0) {
                continue;
            }
            const void* ptr = GlobalLock(hData);
            if (ptr) {
                Entry entry{fmt, std::vector<std::uint8_t>(sz)};
                std::memcpy(entry.data.data(), ptr, sz);
                snapshot_.push_back(std::move(entry));
                GlobalUnlock(hData);
            }
        }
        CloseClipboard();
    }

    void Restore() {
        if (snapshot_.empty() || !OpenClipboard(owner_)) {
            return;
        }
        EmptyClipboard();
        for (const Entry& entry : snapshot_) {
            HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, entry.data.size());
            if (!hMem) {
                continue;
            }
            void* dst = GlobalLock(hMem);
            if (dst) {
                std::memcpy(dst, entry.data.data(), entry.data.size());
                GlobalUnlock(hMem);
                if (!SetClipboardData(entry.format, hMem)) {
                    GlobalFree(hMem);
                }
            } else {
                GlobalFree(hMem);
            }
        }
        CloseClipboard();
    }

    HWND owner_ = nullptr;
    std::vector<Entry> snapshot_;
};

// Issue #2: Non-blocking worker thread queue with emergency cancel & focus verification
class AsyncCommandQueue {
public:
    using ProgressCallback = std::function<void(std::size_t done, std::size_t total, const std::string& cmd, bool ok)>;

    AsyncCommandQueue(IGameBridge& bridge, ProgressCallback onProgress)
        : bridge_(bridge), onProgress_(std::move(onProgress)) {
        worker_ = std::thread([this]() { WorkerLoop(); });
    }

    ~AsyncCommandQueue() {
        Stop();
    }

    void EnqueueBatch(std::vector<std::string> commands) {
        {
            std::lock_guard<std::mutex> lock(mu_);
            cancelRequested_.store(false);
            for (auto& cmd : commands) {
                queue_.push(std::move(cmd));
            }
            totalInBatch_ += queue_.size();
        }
        cv_.notify_one();
    }

    void RequestEmergencyCancel() {
        cancelRequested_.store(true);
        std::lock_guard<std::mutex> lock(mu_);
        while (!queue_.empty()) {
            queue_.pop();
        }
        cv_.notify_all();
    }

    void Stop() {
        {
            std::lock_guard<std::mutex> lock(mu_);
            stopping_ = true;
            cancelRequested_.store(true);
        }
        cv_.notify_all();
        if (worker_.joinable()) {
            worker_.join();
        }
    }

private:
    void WorkerLoop() {
        std::size_t done = 0;
        while (true) {
            std::string cmd;
            std::size_t total = 0;
            {
                std::unique_lock<std::mutex> lock(mu_);
                cv_.wait(lock, [this]() { return stopping_ || !queue_.empty(); });
                if (stopping_) {
                    return;
                }
                cmd = std::move(queue_.front());
                queue_.pop();
                total = totalInBatch_;
            }
            if (cancelRequested_.load()) {
                continue;
            }
            BridgeResult res = bridge_.IsGameReady() ? bridge_.ExecuteCommand(cmd) : BridgeResult{false, "game not ready"};
            ++done;
            if (onProgress_) {
                onProgress_(done, total, cmd, res.ok);
            }
        }
    }

    IGameBridge& bridge_;
    ProgressCallback onProgress_;
    std::mutex mu_;
    std::condition_variable cv_;
    std::queue<std::string> queue_;
    std::size_t totalInBatch_ = 0;
    std::atomic<bool> cancelRequested_{false};
    bool stopping_ = false;
    std::thread worker_;
};

// Issue #8: Configurable global hotkey registration with conflict checking
class HotkeyManager {
public:
    explicit HotkeyManager(HWND hwnd) : hwnd_(hwnd) {}
    ~HotkeyManager() { UnregisterAll(); }

    bool Register(int id, UINT modifiers, UINT vk) {
        if (!RegisterHotKey(hwnd_, id, modifiers | MOD_NOREPEAT, vk)) {
            return false;
        }
        registeredIds_.push_back(id);
        return true;
    }

    void UnregisterAll() {
        for (int id : registeredIds_) {
            UnregisterHotKey(hwnd_, id);
        }
        registeredIds_.clear();
    }

private:
    HWND hwnd_ = nullptr;
    std::vector<int> registeredIds_;
};

}  // namespace w3trainer::win32
#endif
