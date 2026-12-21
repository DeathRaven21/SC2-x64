// Win32 implementations of include/gpg/Platform.h (timing).
#include "gpg/Platform.h"
#include <windows.h>

uint32_t PLAT_GetTickCount() { return GetTickCount(); }
void PLAT_QueryPerformanceCounter(int64_t* ticks) { LARGE_INTEGER v; QueryPerformanceCounter(&v); *ticks = v.QuadPart; }
void PLAT_QueryPerformanceFrequency(int64_t* perSecond) { LARGE_INTEGER v; QueryPerformanceFrequency(&v); *perSecond = v.QuadPart; }
