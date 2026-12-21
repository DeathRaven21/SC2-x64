#pragma once
#include "float_fixture.h"
#include <string>

static void Verify(bool pass, const char* file, int line) {
    if (!pass) {
        std::fprintf(stderr, "tasktypes error %s line %d\n", file, line);
        std::abort();
    }
}
#define Check(test) Verify((test), __FILE__, __LINE__)

static void VerifyText(const std::string& text, const char* name, const void* target) {
    if (!target) {
        Check(text == "NULL");
        return;
    }
    auto prefix = std::string("[") + name + " at 0x";
    Check(!text.compare(0, prefix.size(), prefix));
    char* end;
    auto address = std::strtoull(text.c_str() + prefix.size(), &end, 16);
    Check(address == reinterpret_cast<uintptr_t>(target) && !std::strcmp(end, "]"));
}
