#include "blueprint.h"
#include "display_fixture.h"
#include "console_args.h"
#include "../gamedisplaysettings_fixture.h"

namespace displaysettings {
using bvser32::Word;
static U rendererTable[6],renderer[40],deviceTable[16],device=P(deviceTable);
static U capsTable[8],caps=P(capsTable),input[13];
static display32::Context32 context;
static display32::Head32 heads[2];
static U __thiscall GetContext(U self) { Check(self==P(renderer));Context();return P(&context); }
static void __thiscall GetModes(U self,display32::List<Mode>* out,U index) {
    Check(self==P(renderer) && out && !out->size());
    std::vector<Mode> values;
    Modes(index,values);
    if (values.empty()) return;
    auto bytes=U(values.size()*sizeof(Mode));
    out->first=reinterpret_cast<Mode*>(Call(0xefe00e,{},{bytes}));
    out->last=out->cap=out->first+values.size();
    std::memcpy(out->first,values.data(),bytes);
}
static U __cdecl GetDevice() { return P(&device); }
static U __thiscall GetRenderer(U self) { Check(self==P(&device));return P(renderer); }
static U __thiscall Adapter(U self,U index) { Check(self==P(&device) && !index);return Class(); }
static U __thiscall Shaders(U self) { Check(self==P(&device));return 0; }
static U __stdcall Capabilities(U self,U* out) {
    Check(self==P(&caps) && out);
    out[0x6c/4]=Anisotropy();return 0;
}
struct Original {
    script32::State vm;
    Original() {
        Word(0x18ca654)=input[12]=P(vm.wrapper);
        Word(0x18ca5d0)=P(input);
        rendererTable[2]=P(reinterpret_cast<void*>(GetContext));
        rendererTable[5]=P(reinterpret_cast<void*>(GetModes));
        renderer[0]=P(rendererTable);
        renderer[0x9c/4]=P(&caps);
        Word(0x18f3238)=P(renderer);
        deviceTable[1]=P(reinterpret_cast<void*>(GetRenderer));
        deviceTable[2]=P(reinterpret_cast<void*>(Adapter));
        deviceTable[15]=P(reinterpret_cast<void*>(Shaders));
        capsTable[7]=P(reinterpret_cast<void*>(Capabilities));
        HookJump(0x4332a0,reinterpret_cast<void*>(GetDevice));
        context.heads.first=heads;context.heads.last=context.heads.cap=heads+2;
        blueprint32::Run(vm,script);
    }
    ~Original() { Word(0x18ca654)=Word(0x18ca5d0)=Word(0x18f3238)=0; }
    std::string Options() {
        blueprint32::Run(vm,"result=''");
        Word(0x15277fc)=U(Graphics());
        Word(0x1527804)=U(Shadows());
        Word(0x152780c)=U(Water());
        *reinterpret_cast<unsigned char*>(0x151dc44)=Allow();
        context.pixelProfile=Pixel();
        auto samples=Samples();
        display32::Sample raw[5]{};
        for (unsigned i=0;i<samples.size();++i) {
            raw[i].type=samples[i].type;
            raw[i].quality=samples[i].quality;
            raw[i].description.Set(samples[i].description);
        }
        heads[0].samples={0,raw,raw+samples.size(),raw+5};
        Call(0xc9ce00,{},{U(Windowed())});
        console32::TempArgs args;
        args.Push("SC_SecondaryAdapter");
        Call(0xca19b0,{},{P(&args)});
        args.Push(Windowed()?"true":"TRUE");
        Call(0xca19b0,{},{P(&args)});
        Check(!vm.Top());
        for (auto& s:heads[0].samples) Call(0x4034a0,{0,P(&s.description)});
        heads[0].samples={};
        return blueprint32::Result(vm);
    }
};
} // namespace displaysettings
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return displaysettings::Run<displaysettings::Original>(argc,argv);
}
