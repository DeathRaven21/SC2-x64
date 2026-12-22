#include "bvser.h"
#include "ui_list_box.h"
#include "../listboxevents_fixture.h"

namespace listboxevents {
extern "C" __attribute__((used)) U __cdecl ListAction(const char* name,const char* arg,U* list,U* event) {
    return Action(name,arg,event[6],int(list[52]),int(list[53]),list[54]);
}
static __attribute__((naked)) void Fire() {
    asm volatile("pushl 8(%esp);pushl 8(%esp);pushl %edi;pushl %edx;call _ListAction;addl $16,%esp;ret $8");
}
struct Original {
    Raw widget;
    U id=widget.Id(),data[32]{},nodes[4][9]{};
    stats32::Text pairs[10]{};
    static void Setup() {
        bvser32::Redirect();
        HookJump(0xb27300,reinterpret_cast<void*>(Fire));
    }
    void Node(U i,U key,U offset,U count) {
        auto* n=nodes[i];
        n[0]=P(nodes[0]);n[2]=P(nodes[0]);n[3]=key;
        n[5]=P(pairs+offset);n[6]=n[7]=P(pairs+offset+2*count);
    }
    explicit Original(Case t) {
        U j=0;
        for (auto* name:{"first","longer selection argument","Second button handler","last",
                         "leave","abc","Key","1234","again","m"}) stats32::Init(pairs[j++],name);
        Node(1,5,0,2);Node(2,3,4,1);Node(3,11,6,2);
        nodes[0][8]=0x100;nodes[0][1]=P(nodes[1]);
        nodes[1][0]=P(nodes[2]);nodes[1][2]=P(nodes[3]);
        widget.methods[15]=0xb1d4f0;widget.methods[16]=0xb1d550;
        widget.Metrics(t.Height(),t.Leading());
        auto* p=widget.data;
        p[4]=t.Top();p[5]=t.Bottom();
        p[14]=P(nodes[0]);p[15]=3;
        p[31]=P(data);data[29]=t.i&1;
        p[52]=t.Selected();p[53]=17;p[54]=t.First();
        for (U i=0;i<t.i%24;++i) Call(0xb1ced0,{0,0,P("item")},{id});
        Check(Call(0xb1c410,{id})==t.i%24);
    }
    ~Original() { for (auto& text:pairs) stats32::Take(text); }
    void Send(Input e) {
        U event[16]{e.type,0,0,floats::Bits(e.y),U(e.wheel),0,e.key};
        U result=Call(0xb1d1d0,{0,id},{P(event)})&255;
        Check(Call(0xb1c440,{id})==widget.data[52]);
        Update(result,int(widget.data[52]),int(widget.data[53]),widget.data[54]);
    }
};
} // namespace listboxevents

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return listboxevents::Run<listboxevents::Original>(argc,argv);
}