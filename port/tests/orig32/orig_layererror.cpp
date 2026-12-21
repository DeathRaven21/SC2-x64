#include "orig32.h"
#include "../float_fixture.h"
#include <string>

struct Str {
    uint32_t proxy;
    union { char buf[16]; char* ptr; };
    uint32_t length, capacity;
    void Set(const std::string& s) {
        proxy = length = 0;
        buf[0] = 0;
        capacity = 15;
        Call(0x405770,{0,P(this)},{P(s.c_str()),unsigned(s.size())});
    }
    void Free() { if (capacity >= 16) std::free(ptr); }
};
struct Error {
    uint32_t vf, msg, own;
    Str file;
    int line;
    Str text;
};
static_assert(sizeof(Error) == 0x48);

static void Classes() {
    uint32_t a = 0, b = 0, g = 0;
    if (Call(0xb95260,{0,P(&a)}) != P(&a) || a != 0x13a6c74) std::abort();
    if (Call(0xb951c0,{0,P(&b)},{P(&a)}) != P(&b) || b != a) std::abort();
    if (Call(0xb951d0,{0,P(&b)},{P(&a)}) != P(&b)) std::abort();
    Call(0xb9a0c0,{P(&g)});
    if (g != 0x13a6d00) std::abort();
    a = b = g = 0;
    Call(0xb95270,{0,P(&a)});
    Call(0xb95200,{0,P(&b)},{0});
    Call(0xb9a0f0,{0,P(&g)});
    if (a != 0x13a6c74 || b != a || g != 0x13a6d00) std::abort();
    Call(0xb9a0d0,{0,P(&g)},{0});
}
static void Show(const Error& e) {
    bool graphics = e.vf == 0x13a6cdc;
    if (!graphics && e.vf != 0x13a6c5c) std::abort();
    Regs r = graphics ? Regs{P(&e)} : Regs{0,P(&e)};
    auto file = Call(graphics ? 0xb99230 : 0xb95190,r);
    auto line = Call(graphics ? 0xb99240 : 0xb951a0,r);
    auto msg = Call(reinterpret_cast<const uint32_t*>(e.vf)[1],{0,P(&e)});
    std::printf("%s/%d/%s\n", reinterpret_cast<char*>(file), int(line), reinterpret_cast<char*>(msg));
}
static void Errors(const std::string& f, int l, const std::string& m) {
    Str file{}, message{};
    file.Set(f);
    message.Set(m);
    Error a{}, b{}, g{}, h{}, copy{}, def{};
    Call(0xb95010,{0,P(&a)});
    Call(0xb99090,{},{P(&g)});
    Show(a);
    Show(g);
    Call(0xb950a0,{0,P(&b)},{P(&file),unsigned(l),P(&message)});
    Call(0xb99140,{},{P(&h),P(&file),unsigned(l),P(&message)});
    file.Free();
    message.Free();
    Show(b);
    Show(h);
    Call(0xb93950,{0,P(&copy)},{P(&b)});
    if (Call(0xb939e0,{0,P(&a)},{P(&b)}) != P(&a)) std::abort();
    Call(0xb95010,{0,P(&def)});
    Call(0xb939e0,{0,P(&b)},{P(&def)});
    Show(a);
    Show(copy);
    Show(b);
    Call(0xb95130,{0,P(&def)});
    Call(0xb93a20,{0,P(&copy)},{0});
    Call(0xb93a40,{0,P(&a)},{0});
    Call(0xb95130,{0,P(&b)});
    Call(0xb991d0,{0,P(&g)});
    Call(0xb99120,{0,P(&h)},{0});
}
#include "../layererror_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 5000);
}
