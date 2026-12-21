#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace restest {
using U=uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
static unsigned serial=0,live=0;
struct Item {
    unsigned id;
    Item() : id(++serial) { ++live; }
    ~Item() { --live; }
};
static std::string Resolve(const char* path) {
    std::printf(" R%s",path ? path : "(null)");
    if (!path || !*path || !std::strcmp(path,"/nomatch")) return {};
    return std::string("mount")+path;
}
static void Notify(const char*);
static void Step();
static bool fail=false,invalidate=false,poll=false;
static bool Invoke(char kind,U id,const char* path,U type,unsigned data=0) {
    std::printf(" %c%u:%u:%s:%u",kind,id,type,path,data);
    if (invalidate) { invalidate=false; Notify(path); }
    if (poll) { poll=false; Step(); }
    return !fail;
}
static uint64_t millis;
static void SetClock(uint64_t m);
} // namespace restest
