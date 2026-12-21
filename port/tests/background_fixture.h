#pragma once
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

static unsigned scenario;
static bool silence;
static uint32_t workerColor;
static void Check(bool ok) { if (!ok) std::abort(); }
static void Log(const char* fmt, va_list args) {
    if (!silence) {
        std::vprintf(fmt, args);
        std::putchar('|');
    }
}
static void Named(const char* name) {
    if (!silence) std::printf("name %s|", name);
}
