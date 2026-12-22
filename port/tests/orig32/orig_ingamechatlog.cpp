#include "ingamechat_scene.h"
#include "../ingamechatlog_fixture.h"

namespace ingamechat {
using floats::Bits;
extern "C" __attribute__((used)) U __cdecl ChatMeasure(const char* text) { return Bits(Measure(text)); }
static __attribute__((naked)) void Width() {
    asm volatile("pushl 4(%esp);call _ChatMeasure;addl $4,%esp;movd %eax,%xmm0;ret $4");
}
static void __thiscall Play(U p,const Str* cue) { Check(p==0x18f0c20);Sound(cue->c_str()); }

struct OriginalLog {
    U font[12]{},definition[37]{},audio[8]{};
    explicit OriginalLog(LogTrial t) {
        Check(Call(0xbc1300)==self);
        Word(self)=P(scene);
        Byte(self+4)=t.Chatting();
        Byte(P(scene)+0x24)=t.Visible();
        Byte(P(scene)+0x25)=t.Active();
        scene[2]=scene[3]=P(layers);scene[4]=P(layers+count);
        stats32::Init(String(Node(3)+0x58),names[3]);
        Byte(Node(3)+0x78)=1;
        definition[35]=t.Wrap();
        font[1]=3;font[5]=Bits(10);
        Byte(0x18f2508)=1;
        for (int id:{3,4,6}) {
            U node=Node(id);
            if (id!=3) {
                std::memset(nodes[id],0,sizeof nodes[id]);
                Check(Call(0xb1aba0,{0,P(scene),0,0,0,P(definition)},{node,0})==node);
                Call(0x405770,{0,node+0x58},{P(names[id]),U(std::strlen(names[id]))});
                Word(node+8)=0;Word(node+12)=t.Width();
                Word(node+16)=0;Word(node+20)=t.Height(id);
                Word(node+0xe4)=P(font);
            }
            if (t.Has(id)) { Word(scene[3])=node;scene[3]+=4; }
        }
        Byte(Node(4)+0x78)=0;
        audio[7]=P(reinterpret_cast<void*>(Play));
        Word(0x18f0c20)=P(audio);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
    }
    ~OriginalLog() {
        Word(0x18f0c20)=0;
        Word(self)=0;
        stats32::Take(String(Node(3)+0x58));
        for (int id:{4,6}) Call(Word(Word(Node(id))),{0,Node(id)},{0});
        Check(font[1]==1);
        Call(0xbc13a0);
    }
    void Receive(const std::string& message) {
        Str arg{};
        stats32::Init(arg,message.c_str());
        U p[7]{};
        std::memcpy(p,&arg,sizeof p);
        Call(0xbc1b80,{},{p[0],p[1],p[2],p[3],p[4],p[5],p[6]});
    }
    void Update(float dt) {
        Call(0xbc1820,{},{Bits(dt)});
        Snapshot(Word(self+0x14),Byte(P(scene)+0x24),Byte(Node(3)+0x78),Byte(Node(4)+0x78),
                 String(self+0x18).c_str());
        for (int id:{4,6}) {
            if (!Label(id).size) { Scroll("",0,0);continue; }
            U first=Word(Node(id)+0x9c),end=Word(Node(id)+0xa0);
            Scroll(Label(id).c_str(),Word(Node(id)+0xf0),(end-first)/28);
            for (U p=first;p!=end;p+=28) Row(String(p).c_str());
        }
    }
};
} // namespace ingamechat
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    Call(0x1090050);
    HookJump(0x42a660,reinterpret_cast<void*>(ingamechat::Width));
    return ingamechat::LogCases<ingamechat::OriginalLog>(argc,argv);
}
