#include "gpg/Platform.h"
#include <windows.h>

void PLAT_OutputDebugStringA(const char* text) { OutputDebugStringA(text); }
