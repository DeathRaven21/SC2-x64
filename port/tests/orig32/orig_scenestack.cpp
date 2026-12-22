#include "scene_stack.h"

namespace scenestack {
struct Original {
    Memory io;
    U scenes[3]{};
    Original() {
        current=&io;
        Byte(0x18f2570)=1;
    }
    ~Original() {
        Check(!Word(0x18ca548) && !Word(0x18f2568));
        if (Word(stack+4)) Call(0xbbc8a0,{},{Word(stack+4)});
        Word(stack+4)=Word(stack+8)=Word(stack+12)=0;
    }
    void Empty(Bytes data) {
        io.data=std::move(data);
        U scene=Call(0xb26ad0,{},{P("empty"),P("file")});
        Check(scene && Word(scene+8)==Word(scene+12));
        Call(0xb26c20,{},{P("empty")});
    }
    void Insert(U i) {
        U list[4]{};
        for (U n=0;n<i%33;++n)
            Call(0xb21780,{P(&n)},{P(list),list[1]+4*((i+n*17)%(n+1))});
        std::printf(" %u",(list[3]-list[1])/4);
        for (U p=list[1];p!=list[2];p+=4) std::printf(".%u",Word(p));
        if (list[1]) Call(0xbbc8a0,{},{list[1]});
    }
    void Load(Case t,U j) {
        config=t;
        io.data=t.Make();
        U scene=Call(0xb26ad0,{},{P(Name(j).c_str()),P("file")});
        Check(scene && Byte(scene+0x24) && Byte(scene+0x25) && Word(scene+12)-Word(scene+8)==4*t.Count());
        scenes[j]=scene;
        Check(Word(scene+28)-Word(scene+24)==4*t.Animations());
        if (t.Animations()) Call(0xb212f0,{P("animation0"),scene},{j%2,0});
        Byte(scene+0x25)=t.i%3!=1;
        Byte(scene+0x24)=t.i%5!=2;
        U first=Word(Word(scene+8));
        Byte(first+4)=t.i%4!=2;
        Node(Word(Word(first+0x48)+28),int(Word(first+8)),int(Word(first+12)),
             int(Word(first+16)),int(Word(first+20)),Byte(first+0x78));
        Check(Byte(first+0x79));
    }
    void Move(U i) {
        Call(0xb26ee0,{0,stack,scenes[(i+1)%3]});
        Call(0xb26e50,{0,0,scenes[i%3]});
    }
    void Select(U i) {
        Word(0x18ca548)=Word(Word(scenes[(i+1)%3]+8));
        Word(0x18f2568)=Word(Word(scenes[i%3]+8));
    }
    void TickAll(U i) {
        for (U p=Word(stack+4);p!=Word(stack+8);p+=8)
            Call(0xb20f20,{0,0,0,0,0,Word(p)},{Bits((i%16)*.125f)});
    }
    void Remove(const char* name) { Call(0xb26c20,{},{P(name)}); }
    void Clear() { Call(0xb26490); }
    void Dump() {
        std::printf(" s%d%d%d:%u",int(bool(Word(0x18ca548))),int(bool(Word(0x18f2568))),
                    int(Byte(0x18f2570)),(Word(stack+8)-Word(stack+4))/8);
        for (U p=Word(stack+4);p!=Word(stack+8);p+=8) {
            U scene=Word(p);
            Check(Word(Word(p+4)+4)==1);
            auto& name=*reinterpret_cast<stats32::Text*>(scene+0x28);
            std::printf(" %s.%u/%u",name.c_str(),(Word(scene+28)-Word(scene+24))/4,
                        (Word(scene+32)-Word(scene+24))/4);
            for (U a=Word(scene+24);a!=Word(scene+28);a+=4) {
                U item=Word(a);
                float elapsed;
                std::memcpy(&elapsed,reinterpret_cast<void*>(item+16),4);
                Animation(Word(item+8),Word(item+12),Word(item+20),elapsed);
            }
        }
    }
};
void ControlLifetime() {
    U scene[17]{},def[27]{},plain[32]{},group[32]{};
    Check(Call(0xb115c0,{},{P(plain),P(def),P(scene),0,0})==P(plain));
    Check(Call(0xb177d0,{P(scene),0,0,0,P(group),P(def)})==P(group));
    Check(plain[0]==0x13a4ffc && group[0]==0x13a509c && group[31]==P(def));
    Check(plain[1]==1 && group[1]==1 && group[21]==3 && !plain[21]);
    plain[19]=~0u;
    Check(Call(0xb200b0,{P(plain),0,P(group)})==1);
    Check(Call(0xb200b0,{P(group),0,P(plain)})==0);
    Call(0xb11570,{0,P(plain)},{0});
    Call(0xb177f0,{0,P(group)},{0});
    U storage=Call(0xefe00e,{},{28});
    Check(Call(0xb200a0,{0,0,0,0,storage})==storage);
}
} // namespace scenestack
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    scenestack::Prepare();
    scenestack::ControlLifetime();
    int result=scenestack::Run<scenestack::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0xb21940);
    scenestack::Check(vector32::captured);
    std::puts(vector32::expectedMessage);
    return result;
}