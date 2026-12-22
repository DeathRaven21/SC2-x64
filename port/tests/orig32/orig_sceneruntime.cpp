#include "scene_stack.h"
#include "console.h"
#include "../sceneruntime_fixture.h"

namespace sceneruntime {
using bvser32::Word;
using scenestack::Byte;
constexpr U stack=scenestack::stack;
void __thiscall Resume(U item,U suspend) {
    Check(!suspend);
    Layer(Word(Word(item+0x48)+28));
}
struct Original {
    Memory io;
    explicit Original(Case c) {
        scenestack::current=&io;
        scenestack::config=c;
        scenestack::opened=Open;
        io.data=c.Make();
        Call(0x108ee50);
        Check(!Word(stack+4) && !Word(stack+8) && !Word(stack+12));
        Check(Byte(0x18f2528) && Byte(0x18f2529) && !Byte(0x18f253c));
        Check(!Word(0x18f252c) && !Word(0x18f2530) && !Word(0x18f2538));
        Check(Word(0x18f2534)==scenestack::Bits(.3f));
        Check(!Byte(0x18f25ac) && !Word(0x18f24c8));
        Check(!std::strcmp(reinterpret_cast<stats32::Text*>(0x18f250c)->c_str(),"US"));
        Check(Byte(0x18f2508) && !Word(0x18f2500) && !Word(0x18f2504));
        Call(0xb0ebf0);
        Check(Word(0x18f2458)==9);
        Call(0xb25990,{1});
        Check(Byte(0x18f2570)==1);
        Call(0xb25990,{0});
    }
    ~Original() {
        Call(0xb26490);
        Call(0x10bee50);
        for (U p:{0x18f2434,0x18f2454,0x18f2460,0x18f2484,0x18f24a8,
                  0x18f24d0,0x18f2588,0x18f2594,0x18f25a0}) Check(!Word(p));
        scenestack::current=nullptr;
    }
    void Input(bool disabled,bool notify) {
        Word(0x18f24c8)=notify?scenestack::Address(Button):0;
        Call(0xb284d0,{U(disabled)});
        Hooks(disabled,Byte(0x18f25ac));
    }
    void Enter(const char* command) {
        console32::ExecuteCommand(command);
        U begin=0,end=0;
        Call(0xb28ee0,{P(&begin),stack});
        Call(0xb28ef0,{P(&end),stack});
        Check(begin==Word(stack+4) && end==Word(stack+8));
        Call(0xb28f00,{P(&end)});Call(0xb28f10,{P(&begin)});
        Check(begin==Word(stack+4) && end==Word(stack+8));
        for (U p=begin;p!=end;p+=8)
            Name(reinterpret_cast<stats32::Text*>(Word(p)+40)->c_str());
    }
    void Resume() {
        U methods[19]{};
        std::memcpy(methods,reinterpret_cast<void*>(0x13a509c),sizeof(methods));
        Check(methods[7]==0xb0f7d0);
        Call(methods[7],{0,Word(Word(Word(Word(stack+4))+8))},{0});
        methods[7]=scenestack::Address(sceneruntime::Resume);
        auto change=[&](U vt) {
            for (U p=Word(stack+4);p!=Word(stack+8);p+=8) {
                auto scene=Word(p);
                Byte(scene+0x24)=false;Byte(scene+0x25)=p==Word(stack+4);
                for (U q=Word(scene+8);q<Word(scene+12);q+=4) Word(Word(q))=vt;
            }
        };
        change(P(methods));
        Call(0xb270c0);
        change(0x13a509c);
    }
    void Choose() {
        U first=Word(Word(Word(Word(stack+4))+8));
        Word(0x18ca548)=Word(0x18f2568)=Word(0x18f252c)=first;
    }
    void Verify(bool removed) {
        Check(bool(Word(0x18ca548))!=removed && bool(Word(0x18f2568))!=removed);
        // The original leaves this separate focus pointer dangling.
        if (removed) Word(0x18f252c)=0;
        Hooks(bool(Word(0x18ca548)),bool(Word(0x18f2568)));
    }
};
void EmptyTree(U create,U destroy,U offset) {
    U tree[3]{};
    Check(Call(create,{0,0,0,0,P(tree)})==P(tree));
    U head=tree[1];
    Check(Byte(head+offset) && Word(head)==head && Word(head+4)==head && Word(head+8)==head);
    if (destroy!=0xb25da0) {
        bool owners=offset==21;
        U ref[23][3]{},out[2]{};
        for (U n=0;n<23;++n) {
            U i=n*7%23;
            ref[i][1]=ref[i][2]=1;
            U pair[2]={i+1,P(ref[i])};
            Call(owners?0xb29fe0:0xb29e90,{P(tree)},{P(out),P(pair)});
            Check((out[1]&255) && tree[2]==n+1);
        }
        for (U n=0;n<17;++n) {
            U root=Word(head+4);
            Check(Call(owners?0xb2f5f0:0xb2eb00,{root})==Word(head));
            Check(Call(owners?0xb2f5d0:0xb2f590,{root})==Word(head+8));
            U node=n&1?Word(head):Word(head+8),next=node;
            Call(owners?0xb2f710:0xb2e0f0,{0,0,P(&next)});
            Call(owners?0xb2dc50:0xb2d9f0,{0,0,0,0,P(tree),P(out)},{node,next});
            Check(out[0]==next && tree[2]==22-n);
        }
        Call(destroy,{P(tree)});
        for (auto& item:ref) Check(item[1]==1 && item[2]==1);
    } else Call(destroy,{P(tree)});
    Check(!tree[1] && !tree[2]);
}
void Storage() {
    EmptyTree(0xb295f0,0xb25da0,17);
    EmptyTree(0xb29e10,0xb25e30,17);
    EmptyTree(0xb29f80,0xb25e60,21);
    U pair[2]{~0u,~0u};
    Call(0xb259a0,{P(pair)});
    Check(!pair[0] && !pair[1] && Call(0xb259b0,{P(pair)})==P(pair+1));
    Call(0xb259c0,{0,0,0,0,0,P(pair)});
    Check(Call(0xb28e80)==stack);
    Memory io;
    scenestack::current=&io;
    scenestack::config=Case{3};
    io.data=scenestack::config.Make();
    Byte(0x18f2570)=1;
    for (U n=0;n<2;++n) {
        Check(Call(0xb26ad0,{},{P("alias"),P("file")}));
        Check(Word(stack+8)==Word(stack+4)+8);
        Word(stack+8)-=8;
        std::memcpy(pair,reinterpret_cast<void*>(Word(stack+8)),sizeof(pair));
        if (!n) {
            Call(0xb259c0,{0,0,0,0,0,P(pair)});
            Check(!pair[0] && !pair[1]);
        } else {
            Call(0xb25a00,{0,0,0,0,pair[0]});
            Call(0xb25a20,{pair[1]});
        }
    }
    Call(0xb28ea0);
    Byte(0x18f2570)=0;
    scenestack::current=nullptr;
    Check(!Word(stack+4) && !Word(stack+8) && !Word(stack+12));
}
} // namespace sceneruntime
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    console32::SetupCommands();
    scenestack::Prepare();
    sceneruntime::Storage();
    Call(0x108ee70);Call(0x108eeb0);
    for (const char* name:{"UILoadScene","UICloseScene"}) {
        auto* cmd=console32::FindCommand(name);
        sceneruntime::Check(cmd);
        std::printf("%s %s\n",cmd->name,cmd->help);
    }
    int result=sceneruntime::Run<sceneruntime::Original>(argc,argv);
    Call(0x10bee90);Call(0x10bee60);
    sceneruntime::Check(!console32::FindCommand("UILoadScene") && !console32::FindCommand("UICloseScene"));
    console32::FinishCommands();
    return result;
}