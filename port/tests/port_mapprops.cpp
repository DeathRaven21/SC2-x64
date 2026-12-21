#include "../src/moho/MapProps.h"
#include "../src/moho/MapSection.h"
#include "../src/moho/Console.h"
using BaseIO=gpg::BdfIO;
#include "mapprops_fixture.h"

namespace mapprops {
using namespace Moho;
struct Native {
    gpg::Bdf file;
    std::vector<SimInitialProp> props;
    static void Console() {
        auto& console=Moho::Console::Get();
        auto* c=console.Find(variable);
        Verify(c && WLD_IgnorePropsWhenLoading==0);
        std::printf("%s %s\n",c->Name(),c->Help());
    }
    static void Finish() { WLD_IgnorePropsWhenLoading=0; }
    explicit Native(mapbdf::Reader& input):file(input) {
        std::int64_t ticks=0;
        unsigned bytes=0;
        Verify(file.Load("entry.win.bdf",ticks,bytes)==0 && file.Count()==1);
        props.resize(2);
        Verify(props.front().flag && props.front().scale==1 && props.front().transform.rotation.w==1);
    }
    void Sample(int mode) {
        WLD_IgnorePropsWhenLoading=mode;
        for (unsigned i=0;i<8;++i) std::putchar(IgnoreMapProp(i));
        Verify(ReadMapProps({file,file.Data(0),file.Size(0)},props));
        U count=U(props.size());
        std::fwrite(&count,4,1,stdout);
        for (auto& p:props) Emit(p.name.c_str(),&p.transform,p.scale,p.flag);
    }
};
} // namespace mapprops
int main(int argc,char** argv) { return mapprops::Run<mapprops::Native>(argc,argv); }
