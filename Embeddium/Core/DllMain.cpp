#include "Initializer.h"
#include "Log.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

static void WriteMarkerFile(const char* filename, const char* content) {
    char path[MAX_PATH]{};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    for (int i = lstrlenA(path) - 1; i >= 0; --i) {
        if (path[i] == '\\' || path[i] == '/') { path[i + 1] = '\0'; break; }
    }
    lstrcatA(path, filename);

    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD written;
    WriteFile(h, content, lstrlenA(content), &written, nullptr);
    CloseHandle(h);
}

static DWORD WINAPI EmbeddiumMain(LPVOID) {
    // SEH catches access violations and other hardware exceptions that
    // C++ try/catch cannot intercept.
    __try {
        Embeddium::Initializer::Run();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DWORD code = GetExceptionCode();

        // If Log itself crashed this call is a no-op (file is closed).
        char msg[128];
        wsprintfA(msg, "FATAL: unhandled exception in EmbeddiumMain — code 0x%08X", (unsigned)code);
        OutputDebugStringA(msg);

        char crashMsg[256];
        wsprintfA(crashMsg, "%s\r\nCheck Embeddium.log for last logged step.\r\n", msg);
        WriteMarkerFile("Embeddium_crash.txt", crashMsg);
    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID /*reserved*/) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        WriteMarkerFile("Embeddium_dllmain.txt", "DLL_PROCESS_ATTACH fired\r\n");

        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, EmbeddiumMain, nullptr, 0, nullptr);
        break;

    case DLL_PROCESS_DETACH:
        Embeddium::Initializer::Shutdown();
        break;

    default:
        break;
    }
    return TRUE;
}
