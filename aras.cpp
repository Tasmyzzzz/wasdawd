#include <windows.h>
#include <thread>
#include <chrono>

// ==================== YOUR OFFSETS ====================
constexpr uintptr_t dwLocalPlayerPawn = 0x206A9E0;
constexpr uintptr_t m_fFlags          = 0x3F8;
constexpr uintptr_t dwJumpButton      = 0x2063C70;
// =====================================================

bool bhopEnabled = true;
uintptr_t clientBase = 0;

void BhopThread() {
    while (true) {
        if (bhopEnabled) {
            uintptr_t localPawn = *(uintptr_t*)(clientBase + dwLocalPlayerPawn);
            if (localPawn) {
                int flags = *(int*)(localPawn + m_fFlags);
                bool onGround = (flags & 1);

                if (GetAsyncKeyState(VK_SPACE) & 0x8000) {  // SPACE is held
                    if (onGround) {
                        // ON GROUND → force jump (this is the perf moment)
                        *(int*)(clientBase + dwJumpButton) = 65537;
                    } else {
                        // IN AIR → release jump completely
                        *(int*)(clientBase + dwJumpButton) = 256;
                    }
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::microseconds(60)); // tight loop
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        clientBase = (uintptr_t)GetModuleHandleA("client.dll");

        // Start bhop thread
        CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)BhopThread, nullptr, 0, nullptr);

        // Simple menu toggle (INSERT key)
        std::thread([]() {
            while (true) {
                if (GetAsyncKeyState(VK_INSERT) & 1) {
                    bhopEnabled = !bhopEnabled;
                    // You can add a simple MessageBox or console print if you want feedback
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }).detach();
    }
    return TRUE;
}   