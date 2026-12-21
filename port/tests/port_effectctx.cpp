#include "gpg/EffectContext.h"
#include "effectctx_fixture.h"
using namespace gpg::gal;

static void Dump(const EffectContext& c) {
    auto& b = c.bytes;
    effectctx::Context(c.source,c.flag,c.name.c_str(),c.compiledPath.c_str(),
                       b.mData.get(),b.mBegin,b.mEnd,b.mData.use_count(),bool(c.pool),unsigned(c.macros.size()));
    for (const auto& m : c.macros) effectctx::Pair(m.name.c_str(),m.definition.c_str());
    std::puts("");
}

static void Check(const effectctx::Sample& s) {
    gpg::MemBuffer<const char> data(gpg::CopyMemBuffer(s.data,s.length));
    if (s.length) { ++data.mBegin; --data.mEnd; }
    {
        EffectContext base;
        Dump(base);
        for (unsigned i=0; i<s.count; ++i) base.AddMacro(s.defs[i].key,s.defs[i].value);
        if (s.count) base.AddMacro(base.macros.front().name.c_str(),base.macros.front().definition.c_str());
        auto pool = s.pool ? reinterpret_cast<EffectPool*>(const_cast<effectctx::Sample*>(&s)) : nullptr;
        EffectContext file(s.flag,s.name,s.path,base.macros,pool);
        EffectContext mem(s.flag,s.path,s.name,data,file.macros,pool);
        if (mem.pool != pool || mem.bytes.mData != data.mData || file.pool != pool) std::abort();
        base = {};
        Dump(file);
        Dump(mem);
        {
            EffectContext copy(mem);
            if (s.count && !copy.macros.front().name.empty()) copy.macros.front().name[0] = '#';
            copy.AddMacro("DX","10");
            Dump(copy);
            Dump(mem);
            file = copy;
            Dump(file);
            auto& alias = file;
            file = alias;
            copy = mem;
            mem = {};
            Dump(copy);
        }
        file = base;
        Dump(file);
    }
    floats::Print(unsigned(data.mData.use_count()));
}

int main(int argc, char** argv) {
    EffectMacro def;
    effectctx::Pair(def.name.c_str(),def.definition.c_str());
    floats::Random r{0xb97cc0};
    unsigned n = argc > 1 ? std::atoi(argv[1]) : 5000;
    for (unsigned i = 0; i < n; ++i) Check(effectctx::Sample(i,r));
}
