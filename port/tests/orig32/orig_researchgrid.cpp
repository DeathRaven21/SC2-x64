#include "frontend_scene.h"
#include "blueprint.h"
#include "../researchgrid_fixture.h"

namespace researchgrid {
using bvser32::Word;
using frontend32::Byte;
static auto& String(U address) { return *reinterpret_cast<stats32::Text*>(address); }
static U owner;
static U __cdecl Current() { return owner; }
static std::string Read(U object,const char* field) {
    U output[5]{};
    Call(0x46f3a0,{0,object},{P(output),P(field)});
    std::string value=reinterpret_cast<const char*>(Call(0xecd2d0,{0,P(output)}));
    blueprint32::Release(output);
    return value;
}
static void Collect(U node,U end,std::map<std::string,std::string>& sounds) {
    if (node==end) return;
    Collect(Word(node),end,sounds);
    sounds.emplace(String(node+12).c_str(),String(node+40).c_str());
    Collect(Word(node+8),end,sounds);
}

struct Original {
    script32::State ui;
    frontend32::Scene scene;
    frontend32::Control frame,bg;
    U keepDefinition[5]{},keepInitial[5]{};
    Original() {
        owner=P(ui.wrapper);
        Check(!ui.Run(script,"@grid"));
        Check(Call(0xbf8260)==0x18f4588);
        Check(!Word(0x18f458c) && !Word(0x18f4700) && Byte(0x18f470a));
        for (U addr:{0x18f4594u,0x18f45a8u,0x18f45bcu,0x18f45d0u,0x18f45e4u})
            Check(!Word(addr) && !Word(addr+4) && !Word(addr+8));
        for (U addr:{0x18f4730u,0x18f473cu,0x18f4748u})
            Check(Word(addr+4) && !Word(addr+8));
        frame.Init("grid_frame");bg.Init("bg");
        scene.Reset(true,true);
        scene.Add(frame);scene.Add(bg);
        Word(0x18f458c)=scene.Address();
    }
    void Load(U i,bool controller) {
        Check(!ui.Run(("populate("+std::to_string(i)+")").c_str(),"@load"));
        if (Word(0x18f4594)) blueprint32::Release(reinterpret_cast<U*>(0x18f4594));
        blueprint32::Get(owner,reinterpret_cast<U*>(0x18f4594),"ResearchDefinitions");
        Byte(0x18ca540)=controller;
        auto& style=String(0x18f45f8);
        stats32::Take(style);
        stats32::Init(style,controller?"x360_researchtree":"pc_researchtree");
        Call(0xbf9ca0);
        Check(Word(0x18f46e4)==frame.Address() && Word(0x18f46e8)==bg.Address());
        for (U k=0;k<8;++k) Emit(int(Word(0x18f4668+4*k)));
        Emit(int(Word(0x18f46dc)));
        for (U k=0;k<3;++k) Emit(String(0x18f4688+28*k).c_str());
        for (U k=0;k<5;++k) Emit(int(Word(0x18f46ec+4*k)));
        Emit(Read(0x18f45e4,"tag"));
        Emit(Read(0x18f45d0,"over"));
        std::map<std::string,std::string> sounds;
        U head=Word(0x18f4734);
        Collect(Word(head+4),head,sounds);
        Check(sounds.size()==Word(0x18f4738));
        Sounds(sounds);
        if (!keepDefinition[0]) {
            Check(Call(0xbf80c0,{},{P(keepDefinition)})==P(keepDefinition));
            Check(Call(0xbf8140,{},{P(keepInitial)})==P(keepInitial));
        }
        Check(!ui.Top());
    }
    void Release() {
        Word(0x18f458c)=0;
        Call(0xbf8530);
        for (U addr:{0x18f4594u,0x18f45d0u,0x18f45e4u,0x18f4734u,0x18f4740u,0x18f474cu})
            Check(!Word(addr));
        for (auto* object:{keepDefinition,keepInitial}) {
            Emit(Read(P(object),"tag"));
            blueprint32::Release(object);
        }
        Check(!ui.Top());
        owner=0;
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    Call(0x1065f10);
    HookJump(0xac1100,reinterpret_cast<void*>(researchgrid::Current));
    int result=researchgrid::Run<researchgrid::Original>(argc,argv);
    Call(0x109b920);
    return result;
}
