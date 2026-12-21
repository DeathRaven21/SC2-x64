#include "effect_layout.h"
using namespace effect32;

static void Check(const effectctx::Sample& s) {
    Buffer data{};
    Call(0xb5abb0,{0,s.length},{P(&data),P(s.data)});
    if (s.length) { ++data.first; --data.last; }
    Context base{}, file{}, mem{}, copy{};
    base.Init();
    base.Dump();
    for (unsigned i=0; i<s.count; ++i) base.Add(s.defs[i].key,s.defs[i].value);
    if (s.count) base.Add(base.macros.begin->name.Text(),base.macros.begin->definition.Text());
    auto pool = s.pool ? P(&s) : 0;
    Call(0xb97e80,{},{P(&file),s.flag,P(s.name),P(s.path),P(&base.macros),pool});
    Call(0xb97f50,{},{P(&mem),s.flag,P(s.path),P(s.name),P(&data),P(&file.macros),pool});
    if (mem.pool != pool || mem.bytes.block != data.block || file.pool != pool) std::abort();
    base.Drop();
    file.Dump();
    mem.Dump();
    Call(0xbb0b50,{0,P(&mem)},{P(&copy)});
    if (s.count && copy.macros.begin->name.length) copy.macros.begin->name.Text()[0] = '#';
    copy.Add("DX","10");
    copy.Dump();
    mem.Dump();
    Call(0xba4d10,{P(&copy),0,0,0,P(&file)});
    file.Dump();
    Call(0xba4d10,{P(&file),0,0,0,P(&file)});
    Call(0xba4d10,{P(&mem),0,0,0,P(&copy)});
    mem.Drop();
    copy.Dump();
    copy.Drop();
    base.Init();
    Call(0xba4d10,{P(&base),0,0,0,P(&file)});
    file.Dump();
    base.Drop();
    file.Drop();
    floats::Print(data.Owners());
    Call(0xb98180,{P(&data)});
}

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Macro def{};
    Call(0xb97cc0,{P(&def)});
    def.Dump();
    Call(0xb97ce0,{0,P(&def)},{0});
    floats::Random r{0xb97cc0};
    unsigned n = argc > 1 ? std::atoi(argv[1]) : 5000;
    for (unsigned i = 0; i < n; ++i) Check(effectctx::Sample(i,r));
}
