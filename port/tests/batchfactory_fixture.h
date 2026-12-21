#pragma once
#include "batchtex_fixture.h"

using namespace batchtest;
static Bytes file;
static U reads, lookups;
static void Read(const char* name) {
    ++reads;
    std::printf("read(%s) ", name);
}
static void Lookup(const char* name, U flags) {
    ++lookups;
    std::printf("lookup(%s,%u) ", name, flags);
}
