#include "Plugin.h"
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        // No game-memory reads, hashing, logging or waits under the loader lock.
        // /MT uses static CRT TLS: do not call DisableThreadLibraryCalls.
        if(HANDLE worker=CreateThread(nullptr,0,agm::Run,module,0,nullptr)) CloseHandle(worker);
        else return FALSE;
    }
    return TRUE;
}