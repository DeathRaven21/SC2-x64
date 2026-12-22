#include "appwindow_mock.h"
#include "script_state.h"
#include "console.h"
#include "../unitcopy_fixture.h"

namespace unitcopy {
using appwin::Fn;
static U& W(U a) { return *reinterpret_cast<U*>(a); }
struct Original {
    script32::State vm;
    U view[0x550/4]{};
    U iface[9]{};
    static U __thiscall Blueprint(U self) { return W(self+4); }
    Original() {
        W(0x18ca654)=view[0x28/4]=P(vm.wrapper);
        iface[8]=P(Fn(Blueprint));
        Call(0x1088290);Call(0x10882d0);
        for (auto* name:names) {
            auto* c=console32::FindCommand(name);
            Check(c);
            std::printf("%s %s\n",c->name,c->help);
        }
        Check(!vm.Run(script));
    }
    ~Original() {
        Call(0x10ba670);Call(0x10ba640);
        for (auto* name:names) Check(!console32::FindCommand(name));
        W(0x18ca63c)=W(0x18ca654)=0;
    }
    static void RemoveLinks(U i) {
        U head=0,nodes[7][3]{};
        for (auto& node:nodes) {
            node[1]=P(&head);
            node[2]=head;
            head=P(node+1);
        }
        for (U n=0;n<7;++n) {
            U* link=nodes[(i+n*3)%7]+1;
            if ((i+n)&1) Call(0x9cce30,{0,P(link-1)});
            else Call(0x9cce50,{0,P(link)});
            Check(link[0]==P(&head));
            for (U p=head;p;p=W(p+4)) std::printf("%u",(p-P(nodes))/12);
            std::putchar('/');
        }
        Check(!head);
        U empty[3]{};
        Call(0x9cce30,{0,P(empty)});
        Call(0x9cce50,{0,P(empty+1)});
    }
    void Copy(const Plan& p) {
        W(0x18ca63c)=p.session?P(view):0;
        view[0x530/4]=p.enabled;
        U selected=P(view)+0x4cc;
        U units[Plan::size][0x200/4]{},bp[Plan::size][9]{};
        Call(0x9c5d40,{0,0,0,0,selected});
        for (U i=0;i<Plan::size;++i) {
            auto& item=p.items[i];
            auto* e=units[i];
            e[0]=item.prop?0x139f18c:0x13a094c;
            e[0x180/4]=P(&item.army);
            e[0x1a8/4]=item.id;
            e[0x1c0/4]=P(iface);
            e[0x1c4/4]=P(bp[i]);
            std::memcpy(e+0x70/4,item.pose,28);
            Call(0x4058a0,{0,P(bp[i]+2)},{P(item.name)});
            if (item.active) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{selected,P(e)});
            }
            if (item.expired) while (e[2]) {
                U link=e[2];
                e[2]=W(link+4);
                W(link)=W(link+4)=0;
            }
        }
        console32::ExecuteCommand(names[0]);
        std::printf(" live %u",W(selected+8));
        Call(0x9c5e30,{selected});
        for (U i=0;i<Plan::size;++i) {
            Check(!units[i][2]);
            Call(0x4034a0,{0,P(bp[i]+2)});
        }
    }
    void Paste() {
        console32::ExecuteCommand(names[1]);
        Check(vm.Top()==0);
        Call(0x46f8c0,{},{vm.Get(),P("count")});
        std::printf(" count %s",reinterpret_cast<char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace unitcopy

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);Call(0x420030);
    int result=unitcopy::Run<unitcopy::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
