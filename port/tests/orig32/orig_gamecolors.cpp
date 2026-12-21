#include "vfs.h"
#include "script_state.h"
#include "../gamecolors_fixture.h"

namespace palette {
using namespace disk32;
struct Original {
    Original() {
        *reinterpret_cast<unsigned char*>(0x15337c7)=1;
        Word(0x1937620)=Word(0x19373b8)=0;
        U wrapper=Call(0x539af0);
        Check(wrapper==0x1937398);
        Check(!script32::Run(Word(wrapper+28),"dofile=nil loadfile=nil","@fixture"));
    }
    ~Original() {
        Call(0x109cd80);
        Call(0x109cde0);
    }
    int Count() { return Call(0x53aa40); }
    Color Civilian() { return Call(0x53ab30); }
    Color Unidentified() { return Call(0x53ac50); }
    Color Primary(int i,int f) { return Call(0x539b50,{0,U(i)},{U(f)}); }
    Color Secondary(int i,int f) { return Call(0x539fd0,{0,U(i)},{U(f)}); }
    Color Icon(int i,int f) { return Call(0x53a450,{0,U(i)},{U(f)}); }
    int Army(Color c) { return Call(0x53ad70,{0,0,0,0,0,c}); }
    std::string Name(int i) {
        Text value{};
        Check(Call(0x53a8d0,{0,0,0,0,P(&value)},{U(i)})==P(&value));
        return stats32::Take(value);
    }
    void CheckStack() { Check(!Call(0x41f670,{},{Word(0x1937398+28)})); }
};
} // namespace palette
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    vfs32::Prepare(nullptr);
    SetImport(0x10c53b0,reinterpret_cast<void*>(RtlUnwind));
    Call(0x1065f10);
    int result;
    {
        vfs32::Vfs mounts({},".");
        mounts.Add(palette::Directory,"/lua/common",true);
        result=palette::Run<palette::Original>(argc>1 ? std::atoi(argv[1]) : 512,
                                               argc>1 && !std::strcmp(argv[1],"--input"));
    }
    Call(0x109b920);
    disk32::Finish();
    return result;
}
