#include "frontend_scene.h"
#include "blueprint.h"
#include "vector_length.h"
#include "../optionskeys_fixture.h"

namespace optionskeys {
using frontend32::Word;
using stats32::Text;
static U wrapper;
static std::string labels[count*2];
static U __cdecl Lua() { return wrapper; }
static void __stdcall SetLabel(U key,const Text* text,U a,U b) {
    Check(key && key<=count*2 && !a && !b);
    labels[key-1].assign(text->c_str(),text->size);
}
struct Original {
    script32::State vm;
    frontend32::Control groups[count],scroll;
    U rows[count][3]{};
    Original() {
        bvser32::Redirect();
        stats32::PrepareValues(true);
        wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
        Check(!vm.Run(script));
        for (int j=0;j<count;++j) {
            rows[j][0]=groups[j].Address();
            rows[j][1]=2*j+1;
            rows[j][2]=2*j+2;
        }
        Word(0x18f6d64)=P(rows);
        Word(0x18f6d68)=Word(0x18f6d6c)=P(rows+count);
        Word(0x18f6d70)=scroll.Address();
    }
    ~Original() {
        Word(0x18f6d64)=Word(0x18f6d68)=Word(0x18f6d6c)=Word(0x18f6d70)=0;
    }
    void Start(int i) {
        Check(!vm.Run(("build("+std::to_string(i)+")").c_str()));
        for (auto& s:labels) s="initial";
        for (int j=0;j<count;++j) groups[j].Flag(0x78)=(i+j)%5==3;
        Word(0x18f6d74)=i%4;
    }
    void Update(int id,float d) {
        constexpr U scrollCallbacks[]{0xc64a50,0xc64a90,0xc64ae0};
        if (id<0) Call(0xc638c0);
        else Call(scrollCallbacks[id],{},{0,0,floats::Bits(d)});
        Check(!vm.Top());
    }
    void Dump() {
        float range[4]{};
        std::memcpy(range,scroll.data+0xc4/4,sizeof(range));
        Range(Word(0x18f6d78),Word(0x18f6d74),range);
        for (int j=0;j<count;++j) Entry(groups[j].Flag(0x78),labels[2*j],labels[2*j+1]);
    }
    void Stop() { std::printf(" %s",blueprint32::Result(vm).c_str()); }
};
} // namespace optionskeys
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    auto result=optionskeys::Run<optionskeys::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    vector32::expectedMessage="map/set<T> too long";
    unsigned full[]{0,0,0x4444443};
    Call(0xc67a60,{0,0,0,0,0,P(full)},{0,1,0});
    optionskeys::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}
