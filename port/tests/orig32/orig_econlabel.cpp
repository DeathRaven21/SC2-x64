#include "econ_text.h"
#include "../econlabel_fixture.h"

namespace mauitest {
struct Original : TextRoot {
    U ops[4]{0,0,0,P(reinterpret_cast<void*>(Frames))},frame{},manager[13]{};
    U unit[0x8c/4]{},created[2]{},count=0;
    void Begin(const Label& v) {
        Run("root={}");
        Build();
        state=P(vm.wrapper);
        frame=v.HasRoot()?P(root):0;
        manager[0]=P(ops);
        manager[2]=P(&frame);
        manager[3]=P(&frame)+U(v.HasFrames())*4;
        manager[12]=state;
        Word(0x18ca5d0)=P(manager);
        Call(0xa5c080);
    }
    void Add(const Label& v) {
        unit[32]=Bits(v.x);unit[33]=Bits(v.y);unit[34]=Bits(v.z);
        Word(0x1526754)=v.point;Word(0x1526758)=Bits(v.duration);Word(0x152675c)=Bits(v.velocity);
        U text[7]{0,0,0,0,0,0,15};
        Call(0x405770,{0,P(text)},{P(v.text.c_str()),U(v.text.size())});
        const int top=vm.Top();
        Call(0xa5aa40,{},{text[0],text[1],text[2],text[3],text[4],text[5],text[6],P(unit),
                           Bits(v.dx),Bits(v.dy),Bits(v.dz),v.color});
        Check(vm.Top()==top);
        if (!frame || manager[2]==manager[3]) { Check(!Word(0x18efed0));return; }
        Check(Word(0x18efed0)==1);
        U key=P(unit);
        auto entry=Call(0xa5be70,{P(&key)});
        Check(Word(entry+8)==key && Word(entry+12) && Word(entry+12)!=child);
        child=Word(entry+12);
        Check(Word(child)==0x138f34c && Word(entry)==Bits(v.duration) && !Word(entry+4));
        auto& s=*reinterpret_cast<stats32::Text*>(child+0x134);
        Check(v.text==s.c_str());
        Check(Word(child+0x1d4)==Bits(float(v.point)) && econfont::family=="Courier New");
        created[count++]=child;
        Trace();
    }
    void Trace() {
        auto& text=*reinterpret_cast<stats32::Text*>(child+0x134);
        std::printf(" %s %x %x ",text.c_str(),Word(child+0x150),Byte(child+0x154));
        for (U off=0x1a8;off<=0x1e0;off+=4) std::printf("%08x ",Word(child+off));
        std::printf("%x %x %x %x ",Word(child+0xf0),Word(child+0xf8),Byte(child+0xeb),Byte(child+0xec));
    }
    void Step(float seconds) {
        if (!Byte(child+0xec)) Call(0x998430,{0,child},{Bits(seconds)});
        Trace();
    }
    void End() {
        Call(0x983dc0,{0,P(root)});
        while (count) {
            U p=created[--count];
            Check(Byte(p+0xec));
            Delete(p,true);
        }
        Delete(P(root));
        Call(0x10bce70);
        Word(0x18ca5d0)=0;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    return WithCamera([&] { return LabelCases<Original>(argc,argv); });
}
