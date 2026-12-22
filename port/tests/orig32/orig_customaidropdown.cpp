#include "custom_ai_menu.h"
#include "campaign_menu.h"
#include "ui_list_box.h"
#include "../customaidropdown_fixture.h"

namespace customaidropdown {
using customaimenu::self;
using customaimenu::Byte;
static U __thiscall HighlightEvent(U* node,U* event) {
    Check(event[0]==23 && !Byte(P(node)+0x84));
    Highlight(node[1]);
    return 0;
}
static void __cdecl Redraw() {}
struct Original {
    struct Runtime {
        script32::State vm;
        Runtime() {
            campaignmenu::wrapper=P(vm.wrapper);
            HookJump(0xac1100,reinterpret_cast<void*>(campaignmenu::State));
            HookJump(0xb11c10,reinterpret_cast<void*>(HighlightEvent));
            HookJump(0xb10f60,reinterpret_cast<void*>(Redraw));
            HookJump(0x42a660,reinterpret_cast<void*>(listbox::Measure));
            Check(!vm.Run("function import(path) return {} end"));
        }
    };
    Runtime& runtime;
    customaimenu::Menu menu;
    listbox::Raw list;
    U nodes[12][44]{},layers[12]{},scene[16]{},controls[2][10]{};
    Option first{1},second{1},other{0},helper{3};
    customaimenu::Label labels[2];
    U* Node(U id) { return id==1?list.data:nodes[id]; }
    Original(Case t,Runtime& vm) : runtime(vm) {
        list.Metrics(t.Height(),t.Leading());
        scene[2]=P(layers);scene[3]=scene[4]=P(layers+12);
        Field(self+0x10)=P(scene);
        for (U j=0;j<12;++j) {
            auto* n=Node(j);
            layers[j]=P(n);
            n[1]=n[19]=j;n[30]=j!=1;
        }
        Field(self+0x5c)=layers[0];Field(self+0x60)=layers[1];
        for (U j=0;j<4;++j) Field(self+0x6c+4*j)=layers[j+2];
        for (U j=0;j<2;++j) {
            U item=j?second.Address():first.Address();
            Field(item+4)=1;Field(item+8)=1;Field(item+0xc8)=P(controls[j]);
            if (t.Difficulty(j)) Set(item+12,"difficulty");
            U* track=Node(8+j);
            track[2]=t.X(j);track[3]=t.X(j)+165;track[4]=t.Y(j);track[5]=t.Y(j)+28;
            track[8]=floats::Bits(t.Rotation(j));
            controls[j][7]=P(track);controls[j][8]=layers[6+j];controls[j][9]=P(labels+j);
            Byte(controls[j][8]+0x84)=t.Highlight(j);
            menu.Element(controls[j][8],item);
            for (U k=0;k<t.Count(j);++k) StringCall(0xc32020,item+0x44,t.Name(j,k));
        }
        menu.Element(layers[10],other.Address());
        menu.Request("theme",second.Address());
        Set(helper.Address()+12,"theme");Set(helper.Address()+40,"modified setting");
        menu.Category({helper.Address()});
    }
    ~Original() { Check(!runtime.vm.Top()); }
    void Show(U id) { Call(0xc37e20,{},{self,P(Node(id)),0}); }
    void Close() { Call(0xc37e20,{},{self,0,1}); }
    void Pick(int row) { list.data[52]=row;Call(0xc38120,{},{list.Id()}); }
    void Trace() {
        U visible=0,selection=Field(self+0x64);
        for (U j=0;j<6;++j) if (Node(j)[30]&255) visible|=1u<<j;
        State(visible,selection?Field(selection+4):0,Byte(P(Node(6))+0x84)+2*Byte(P(Node(7))+0x84),
              int(list.data[52]),list.data[54],int(Field(self+0x24)));
        for (U i=0;i<2;++i) {
            const auto* n=Node(i);
            Box(int(n[2]),int(n[4]),int(n[3]),int(n[5]),floats::FromBits(n[8]),int(n[19]));
            Text(Read((i?second.Address():first.Address())+0x64));Text(labels[i].text);
        }
        for (U node:layers) listbox::Index(Field(node+4));
        for (U v=list.data[49];v!=list.data[50];v+=28) Text(Read(v));
    }
};
} // namespace customaidropdown

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    customaimenu::Setup();
    return customaidropdown::Run<customaidropdown::Original>(argc,argv);
}