#include "script_state.h"
#include "statvalues.h"
#include "bvser.h"
#include "../summarydata_fixture.h"

namespace summarydata {
using bvser32::Word;
using stats32::Text;
constexpr U self=0x18f32d8;
static U wrapper;
static U __cdecl State() { return wrapper; }
static Text& Field(U p) { return *reinterpret_cast<Text*>(p); }
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Node {
    U data[56]{};
    std::string text;
};
static void __stdcall Label(Node* node,const Text* value,U a,U b) {
    Check(!a && !b);
    node->text=value->c_str();
}
extern "C" __attribute__((used)) U __cdecl TranslateObjective(const char* alias,const char* key,Text* out) {
    Check(!std::strcmp(alias,"campaign_summary"));
    stats32::Init(*out,lookup(key));return P(out);
}
static __attribute__((naked)) void Translate() {
    asm volatile("pushl 4(%esp);pushl %edi;pushl %ecx;call _TranslateObjective;addl $12,%esp;ret $4");
}

struct Original {
    script32::State vm;
    U world[0x568/4]{},scene[20]{},layers[count]{},children[count][2]{};
    U items[16]{},goals[16][64]{};
    Node nodes[count];
    Original() {
        wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(State));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Label));
        HookJump(0xb27a70,reinterpret_cast<void*>(Translate));
        stats32::PrepareValues(true);
        Check(!vm.Run(setup));
        Check(Call(0xbbcb40)==self);
        Word(self)=P(scene);
        Word(0x18ca63c)=P(world);
        scene[2]=P(layers);scene[4]=P(layers+count);
        for (int j=0;j<count;++j) {
            U p=P(nodes+j);
            stats32::Init(Field(p+0x58),Control(j).c_str());
            if (j<count-1 && j%3==0) {
                children[j][0]=P(nodes+j+1);children[j][1]=P(nodes+j+2);
                Word(p+0x28)=P(children[j]);
                Word(p+0x2c)=P(children[j]+2);
            }
        }
        // 0xbc1260 compares the tag against the absent-slot sentinel.
        for (int tag:{-1,0,9,10,3,4,1,5}) {
            U slot[]{wrapper,U(tag),0,0,0};
            Check(bool(Call(0xbc1260,{P(slot)})&255)==(tag==-1));
        }
    }
    ~Original() {
        for (auto& node:nodes) stats32::Take(Field(P(&node)+0x58));
        Call(0xbbcbd0);
        Word(0x18ca63c)=Word(0x18f4260)=Word(0x18f4264)=0;
    }
    void Test(Trial t) {
        Check(!vm.Run(t.Script().c_str()));
        U ref=P(world)+0x460;
        Call(0x46f8c0,{},{vm.Get(),P("scenario")});
        Call(0x46f450,{0,ref},{wrapper,U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Byte(0x18ca540)=t.Pad();
        Call(0xbbd070);
        Call(0x4a1990,{ref});
        int marker=0;
        if (Word(self+0x24) && Word(self+0x28)) {
            U value[5]{};
            Call(0x46f3a0,{0,self+0x24},{P(value),P("marker")});
            marker=int(Call(0xecc260,{0,P(value)}));
            Call(0x4a1990,{P(value)});
        }
        Profile(Field(self+8).c_str(),int(Word(self+0x38)),Byte(self+0x3d),marker);
        scene[3]=scene[2];
        for (int j=0;j<count;++j) {
            nodes[j].text.clear();
            U p=P(nodes+j);
            Byte(p+0x78)=1;
            if (t.Has(j)) { Word(scene[3])=p;scene[3]+=4; }
        }
        for (int j=0;j<t.Goals();++j) {
            U p=items[j]=P(goals[j]);
            stats32::Init(Field(p+0x38),t.Title(j).c_str());
            stats32::Init(Field(p+0xc0),t.Complete(j));
        }
        Word(0x18f4260)=P(items);
        Word(0x18f4264)=P(items+t.Goals());
        Word(self+4)=t.Scroll();
        Call(0xbbf3e0);
        for (auto& node:nodes) std::printf(" %d%s",Byte(P(&node)+0x78),node.text.c_str());
        for (int j=0;j<t.Goals();++j) {
            stats32::Take(Field(items[j]+0x38));
            stats32::Take(Field(items[j]+0xc0));
        }
        Check(!vm.Top());
    }
};
} // namespace summarydata

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return summarydata::Run<summarydata::Original>(argc,argv);
}
