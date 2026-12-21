#pragma once
#include <cstdint>
#include <string>

namespace gpg {
std::string SystemErrorMessage(uint32_t code); // 0xb83a80
void DisableThreadNames();                     // 0xb83b90
void NameCurrentThread(const char* name);       // 0xb83ba0
}
