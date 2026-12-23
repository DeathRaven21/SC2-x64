#include "frontend_scene.h"
#include "../strategicmarkers_fixture.h"

namespace strategicmarkers {
using frontend32::Byte;
using frontend32::Word;
using Text=stats32::Text;
static constexpr U slots[]{3,5,4,6,0,2,1,7};
static Text& String(U p) { return *reinterpret_cast<Text*>(p); }
static U __cdecl NoFont() { return 0; }
static void __cdecl NoTexture() {}
static void Show(U p) {
    Geometry bounds{};
    std::memcpy(bounds.data(),reinterpret_cast<const void*>(p+8),28);
    Report(String(p+0x58).c_str(),int(Word(p+0x4c)),int(Word(p+0x50)),Byte(p+0x79),
           Byte(p+0x7a),Byte(p+0x78),bounds);
}
struct Original {
    Trial t;
    frontend32::Scene scene;
    frontend32::Control shape,count;
    U group[16]{};
    explicit Original(Trial t):t(t) {
        Check(Call(0xc164b0)==0x18f4e10);
        Check(!Word(0x18f4e14) && !Word(0x18f4e18) && !Word(0x18f4e1c));
        Check(Word(0x18f4e24) && !Word(0x18f4e28) && Word(0x18f4e38)==1);
        Text entry[2]{};
        U out[2]{};
        stats32::Init(entry[0],"rollover");
        stats32::Init(entry[1],t.Sound().c_str());
        Call(0x60be10,{},{0x18f4e20,P(out),P(entry)});
        Check(Word(0x18f4e28)==1);
        Call(0x60b780,{0,0,0,0,P(entry)});
        Byte(0x151de62)=t.Visible();
        Word(0x151dec0)=Bits(t.Alpha());
        Word(0x18f4e2c)=scene.Address();
        scene.Reset(true,true);
        shape.Init("cb_lrg");
        count.Init("count_lrg");
        std::memcpy(shape.data+2,t.Bounds(false).data(),28);
        std::memcpy(count.data+2,t.Bounds(true).data(),28);
        for (U i=0;i<8;++i) stats32::Init(String(shape.Address()+0xb4+28*i),t.Texture(slots[i]).c_str());
        stats32::Init(String(count.Address()+0xa8),t.Font().c_str());
        Word(count.Address()+0xe8)=t.Color();
        scene.Add(shape);
        scene.Add(count);
    }
    ~Original() {
        for (U i=0;i<8;++i) stats32::Take(String(shape.Address()+0xb4+28*i));
        stats32::Take(String(count.Address()+0xa8));
        Word(0x18ca548)=Word(0x18f4e2c)=0;
        Call(0xc16540);
        Check(!Word(0x18f4e24) && !Word(0x18f4e28));
    }
    void Create() {
        group[7]=t.Id();
        Call(0xc14f00,{},{P(group)});
        U box=group[4],label=group[5];
        Check(box && label && scene.data[3]==P(scene.items+4));
        Check(scene.items[2]==box && scene.items[3]==label);
        Check(Word(box+0x28)+4==Word(box+0x2c) && Word(Word(box+0x28))==label);
        Check(Word(label+0x40)==box);
        Word(0x18ca548)=t.Current()?box:shape.Address();
    }
    void Dump() {
        U box=group[4],label=group[5];
        Show(box);
        Box(int(group[15]),int(group[14]),Word(box+0x80));
        const char* names[8]{};
        for (U i=0;i<8;++i) names[slots[i]]=String(box+0xb4+i*28).c_str();
        for (auto* name:names) std::printf(" %s",name);
        Check(Word(box+0x3c)==2);
        for (U key:{2u,22u}) {
            U node=0;
            Call(0xb124e0,{P(&node),box+0x34},{P(&key)});
            Check(node && node!=Word(box+0x38) && Word(node+12)==key);
            U first=Word(node+20);
            Check(first && Word(node+24)==first+56);
            Action(key,String(first).c_str(),String(first+28).c_str());
        }
        Show(label);
        Label(String(label+0xa8).c_str(),Word(label+0xe8),int(Call(0xb1ab70,{label})),int(Call(0xb1ab80,{label})));
    }
    void Remove() {
        Call(0xc15560,{},{P(group)});
        Check(!group[4] && !group[5] && scene.data[3]==P(scene.items+2));
        Check(scene.items[0]==shape.Address() && scene.items[1]==count.Address());
        Check(Word(0x18ca548)==(t.Current()?0:shape.Address()));
    }
};
} // namespace strategicmarkers
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xb279c0,reinterpret_cast<void*>(strategicmarkers::NoFont));
    HookJump(0xb10f60,reinterpret_cast<void*>(strategicmarkers::NoTexture));
    return strategicmarkers::Run<strategicmarkers::Original>(argc,argv);
}
