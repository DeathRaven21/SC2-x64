// Operating-system services the ported gpg code calls. The original calls the Win32 imports directly; the port goes
// through these so a test can supply deterministic stand-ins. Real implementations: src/plat/.
#pragma once
#include <cstdint>

uint32_t PLAT_GetTickCount(); // import slot 0x10c55a8
void PLAT_QueryPerformanceCounter(int64_t* ticks);       // import slot 0x10c5464
void PLAT_QueryPerformanceFrequency(int64_t* perSecond); // import slot 0x10c5468

void PLAT_OutputDebugStringA(const char* text); // slot 0x10c536c

// Files (the Win32 calls of gpg::FileStream, same arguments and results).
void* PLAT_CreateFileW(const wchar_t* name, uint32_t access, uint32_t share, uint32_t creation, uint32_t flags);  // slot 0x10c5558; (void*)-1 on failure
bool PLAT_SetFilePointerEx(void* handle, int64_t distance, int64_t* newPosition, uint32_t method);                 // slot 0x10c5368
bool PLAT_ReadFile(void* handle, void* buffer, uint32_t size, uint32_t* got);                                      // slot 0x10c5550
bool PLAT_WriteFile(void* handle, const void* buffer, uint32_t size, uint32_t* written);                           // slot 0x10c5514
void PLAT_CloseHandle(void* handle);                                                                               // slot 0x10c55bc
