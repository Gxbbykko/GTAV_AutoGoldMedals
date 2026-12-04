#include "Plugin.h"
#include "GameProfile.h"
#include "ScriptResolver.h"
#include "PatchManager.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <iomanip>
namespace agm {
namespace {
const char* Status(ResolveStatus s) noexcept {
    switch(s) {
    case ResolveStatus::Unique: return "UNIQUE";
    case ResolveStatus::Rejected: return "REJECTED";
    case ResolveStatus::Ambiguous: return "AMBIGUOUS";
    case ResolveStatus::Unreadable: return "UNREADABLE";
    default: return "IDLE";
    }
}
}
DWORD WINAPI Run(void* module) noexcept {
    try {
        // This diagnostic ASI is process-lifetime only, not hot-unloadable.
        HMODULE pinned{};
        if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
            reinterpret_cast<LPCWSTR>(module),&pinned)) return 1;
        std::wstring path(32768,L'\0');
        auto n=GetModuleFileNameW(static_cast<HMODULE>(module),path.data(),static_cast<DWORD>(path.size()));
        if(!n || n>=path.size()) return 1;
        path.resize(n);
        const auto ini=std::filesystem::path(path).replace_extension(L".ini");
        const auto logfile=std::filesystem::path(path).replace_extension(L".log");
        std::ofstream log(logfile,std::ios::trunc);
        if(!log) return 1;
        log << "BUILD=3.7.1 DUAL_EDITION\n" << std::flush;
        if(GetPrivateProfileIntW(L"General",L"OfflineStoryMode",0,ini.c_str()) != 1) {
            log << "STATUS=DISABLED_OFFLINE_OPT_IN_REQUIRED\n"; return 0;
        }
        const auto* profile=VerifyExecutable();
        if(!profile) { log << "STATUS=UNSUPPORTED_EXECUTABLE\n"; return 0; }
        log << "PROFILE=" << ProfileName(*profile) << " SHA256=PASS\n" << std::flush;
        const bool automatic=GetPrivateProfileIntW(L"General",L"EnableAutomaticPatch",0,ini.c_str())==1;
        const bool manual=GetPrivateProfileIntW(L"General",L"EnablePausedPatch",0,ini.c_str())==1;
        // The rejected exact-limit policy is retired; old INI keys have no effect.
        if(automatic && manual) {
            log << "STATUS=DISABLED_CONFLICTING_PATCH_MODES\n" << std::flush; return 0;
        }
        log << "PATCH_MODE=" << (automatic?"AUTOMATIC_EXPERIMENTAL":manual?"PAUSED_F8_EXPERIMENTAL":"READ_ONLY")
            << " TIME_POLICY=STRICT_ROUND_DOWN_5S ACCURACY_DISPLAY=SYNC VM_SAFE_POINT=UNVERIFIED\n" << std::flush;
        const auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        Result last{}; bool first=true, wasDown=true; AutoInstallGate gate;
        for(;;) {
            auto current=Resolve(base,*profile);
            if(first || current!=last) {
                log << "STATUS=" << Status(current.status) << " STATE=" << ToString(current.state)
                    << " PROGRAM=0x" << std::hex << current.program << " SLOT=0x" << current.slot
                    << " PAGE2=0x" << current.page2 << " PAGE3=0x" << current.page << " FIELD_5C=" << std::dec << current.field5C
                    << (profile->edition==Edition::Legacy && current.status==ResolveStatus::Unique ? " FULL_CODE_SHA256=PASS" : "")
                    << " NO_WRITE\n" << std::flush;
                last=current; first=false;
            }
            const bool down=manual && (GetAsyncKeyState(VK_F8)&0x8000)!=0;
            bool trigger=automatic && gate.Observe(current);
            if(manual && down && !wasDown && !gate.Blocked()) {
                DWORD foregroundPid{};
                GetWindowThreadProcessId(GetForegroundWindow(),&foregroundPid);
                trigger=foregroundPid==GetCurrentProcessId();
            }
            if(trigger) {
                const auto outcome=ApplyValidated(base,*profile,current);
                log << "PATCH_RESULT=" << ToString(outcome) << " PROGRAM=0x" << std::hex << current.program
                    << std::dec << "\n" << std::flush;
                // Any uncertain write stops all subsequent attempts, even on a new allocation.
                if(outcome==PatchResult::PartialOrUnverified || outcome==PatchResult::FailedNoWrite) {
                    gate.Block();
                    log << "PATCH_DISABLED_FOR_SESSION RESTART_REQUIRED\n" << std::flush;
                }
            }
            wasDown=down;
            Sleep(100);
        }
    } catch(...) { return 1; }
}
}