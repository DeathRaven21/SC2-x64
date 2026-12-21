#include "effectfactory_fixture.h"
#include <ostream>
using namespace factory;

namespace factory {
static const EffectContext* current;
static U Owners() { return U(current->bytes.mData.use_count()); }

struct Hooks final : EffectDeviceHooks {
    void BeforeTechnique() override { std::abort(); }
    void AfterTechnique() override { std::abort(); }
    void BeforeTexture() override { Mark('D'); }
    ID3DXEffectStateManager* StateManager9() override { return &manager; }
};
class File final : public std::ostream {
    struct Buffer final : std::streambuf {
        std::streamsize xsputn(const char* data,std::streamsize n) override { return Write(data,U(n)); }
    } sink_;
public:
    File() : std::ostream(nullptr) { rdbuf(&sink_); }
    ~File() override { Mark(bad() ? '!' : 'X'); }
};
static std::unique_ptr<std::ostream> Open(const char* name) {
    Opened(name);
    if (!opened) return {};
    return std::make_unique<File>();
}

static void Dump(const EffectContext& c) {
    const auto& b=c.bytes;
    effectctx::Context(c.source,c.flag,c.name.c_str(),c.compiledPath.c_str(),
                       b.mData.get(),b.mBegin,b.mEnd,b.mData.use_count(),bool(c.pool),unsigned(c.macros.size()));
    for (const auto& m : c.macros) effectctx::Pair(m.name.c_str(),m.definition.c_str());
    std::puts("");
}
static void Test(const effectctx::Sample& s) {
    auto hooks=std::make_shared<Hooks>();
    auto p=std::make_shared<EffectPoolD3D9>("pool",&pool);
    auto data=gpg::AllocMemBuffer(length ? length+4 : 0);
    if (length) std::memcpy(data.mBegin+2,input,length);
    EffectContext c(s.flag,s.name,s.path,length ? data.SubBuffer(2,length) : gpg::MemBuffer<char>{},
                    {},usePool ? p.get() : nullptr);
    data={};
    c.source=source;
    for (U i=0;i<s.count;++i) c.AddMacro(i ? s.defs[i].key : "VERSION",s.defs[i].value);
    current=&c;
    {
        auto e=CreateEffect9(&device9,&manager,c,{Parse,Create9,Open},hooks);
        Mark(e?'Y':'N');
        if (e) {
            Check(e->Native()==&effect9 && e->shared_from_this()==e);
            Dump(e->GetContext());
        }
    }
    {
        auto e=CreateEffect10(&device10,c,{Create10},hooks);
        Check(bool(e));
        Mark(e->Native()?'Y':'N');
        Dump(e->GetContext());
    }
    Dump(c);
    current=nullptr;
}
} // namespace factory

#include "effectfactory_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 4096); }
