#include "disk.h"

namespace disk_read {
using namespace disk32;
static Mount MountFile(const char* name, const char* alias = nullptr) { return Mount(name,alias); }
static Buffer Copy(const char* name) { return Buffer(name,true); }
static Buffer Read(const char* name) { return Buffer(name); }
static Stream Open(const char* name) { return Stream(name); }
static std::string Encode(U index) {
    char result[9];
    Call(0x471820,{index,P(result)});
    return result;
}
static U Decode(const char* name) { return Call(0x4718c0,{0,P(name)}); }
static void SetError(int code) { Call(0x471350,{},{U(code)}); }
static void Preload(const char* name) { Call(0x475260,{},{P(name)}); }
static void Evict(const char* name) { Call(0x475380,{},{P(name)}); }
static void Clear() { Call(0x475090); }
static Text* __thiscall Resolve(void*, Text* out, const char* name, U flag) {
    if (flag) std::abort();
    std::printf("R");
    stats32::Init(*out,Normalize(name).c_str());
    return out;
}
static void Begin() {
    static U table[] = {0,0,0,P(reinterpret_cast<void*>(Resolve))};
    static U resolver = P(table);
    Call(0x470e80,{disk,0,P(&resolver)});
    if (Call(0x4754e0)!=P(&resolver)) std::abort();
}
static void End() { Word(disk+0x58) = 0; }
} // namespace disk_read
#include "../diskread_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    disk32::Setup();
    int status = disk_read::Run(argc,argv);
    disk32::Finish();
    return status;
}
