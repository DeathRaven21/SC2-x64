#pragma once
namespace pool {
using device_test::Trace;
using device_test::Require;
using U=uint32_t;

static unsigned id;
static bool fail;
static unsigned Image(char tag,U w,U h,U format,U source,U type,U usage,U levels,
                      U skip,U opt,bool flag) {
    Trace(tag,w,h,format,source,type,usage,levels,skip,opt,flag,fail);
    return fail ? 0 : ++id;
}
static void Log(const char* message) { std::printf("log[%s]",message); }
} // namespace pool
