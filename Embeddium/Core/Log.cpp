#include "Log.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <intrin.h>

// ─────────────────────────────────────────────────────────────────────────────
// All state is POD / zero-initialized — no C++ static constructors.
// Synchronization uses a pure-CPU spinlock (InterlockedCmpXchg + YieldProcessor)
// so there are zero OS/kernel calls involved.  This matters because Unreal's
// fiber scheduler cannot tolerate CRITICAL_SECTION / Win32 mutex objects on
// its own threads; those eventually call NtWaitForSingleObject which confuses
// the fiber context.  A spinlock is just a 'lock cmpxchg' instruction — fully
// transparent to UE.
// ─────────────────────────────────────────────────────────────────────────────

namespace Embeddium::Log {

static HANDLE         sLogFile    = INVALID_HANDLE_VALUE;
static volatile LONG  sSpinlock   = 0;
static bool           sHasConsole = false;

static void SpinlockAcquire() {
    while (InterlockedCompareExchange(&sSpinlock, 1, 0) != 0)
        YieldProcessor(); // 'pause' hint — pure CPU, no kernel call
}

static void SpinlockRelease() {
    InterlockedExchange(&sSpinlock, 0);
}

// ── Internal write ───────────────────────────────────────────────────────────

static void Write(const char* level, WORD color, const char* msg, DWORD msgLen) {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    char ts[10]{};
    wsprintfA(ts, "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);

    // Build line into a fixed stack buffer — no heap allocation.
    // Format: "[HH:MM:SS][LEVEL] <msg>\r\n"
    const DWORD kOverhead = 20;
    DWORD lineLen = msgLen + kOverhead;

    char  stackBuf[512];
    char* line = (lineLen <= sizeof(stackBuf))
                     ? stackBuf
                     : static_cast<char*>(HeapAlloc(GetProcessHeap(), 0, lineLen));
    if (!line) return;

    int hdr = wsprintfA(line, "[%s][%s] ", ts, level);
    for (DWORD i = 0; i < msgLen; ++i) line[hdr + i] = msg[i];
    int total = hdr + (int)msgLen;
    line[total++] = '\r';
    line[total++] = '\n';
    line[total]   = '\0';

    OutputDebugStringA(line);

    SpinlockAcquire();

    if (sLogFile != INVALID_HANDLE_VALUE) {
        DWORD wr;
        WriteFile(sLogFile, line, (DWORD)total, &wr, nullptr);
    }

    if (sHasConsole) {
        HANDLE con = GetStdHandle(STD_OUTPUT_HANDLE);
        SetConsoleTextAttribute(con, color);
        DWORD wr;
        WriteConsoleA(con, line, (DWORD)total, &wr, nullptr);
        SetConsoleTextAttribute(con, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    }

    SpinlockRelease();

    if (line != stackBuf) HeapFree(GetProcessHeap(), 0, line);
}

static void Dispatch(const char* level, WORD color, std::string_view msg) {
    Write(level, color, msg.data(), static_cast<DWORD>(msg.size()));
}

// ── Public API ───────────────────────────────────────────────────────────────

void Init(bool allocConsole) {
    char path[MAX_PATH]{};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    for (int i = lstrlenA(path) - 1; i >= 0; --i) {
        if (path[i] == '\\' || path[i] == '/') { path[i + 1] = '\0'; break; }
    }
    lstrcatA(path, "Embeddium.log");

    sLogFile = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (allocConsole) {
        AllocConsole();
        FILE* f = nullptr;
        freopen_s(&f, "CONOUT$", "w", stdout);
        freopen_s(&f, "CONOUT$", "w", stderr);
        SetConsoleTitleA("Embeddium");
        sHasConsole = true;
    }

    Info("Embeddium log started");
}

void Shutdown() {
    Info("Log closing");
    SpinlockAcquire();
    if (sLogFile != INVALID_HANDLE_VALUE) {
        CloseHandle(sLogFile);
        sLogFile = INVALID_HANDLE_VALUE;
    }
    SpinlockRelease();
}

void Info (std::string_view msg) { Dispatch("INFO ", FOREGROUND_GREEN | FOREGROUND_INTENSITY,                    msg); }
void Warn (std::string_view msg) { Dispatch("WARN ", FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY, msg); }
void Error(std::string_view msg) { Dispatch("ERROR", FOREGROUND_RED | FOREGROUND_INTENSITY,                    msg); }
void Debug(std::string_view msg) { Dispatch("DEBUG", FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY, msg); }

} // namespace Embeddium::Log
