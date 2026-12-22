#include "console.h"
#include "script_state.h"
#include "../templategen_fixture.h"

namespace templategen {
static U& W(U p) { return *reinterpret_cast<U*>(p); }
struct Record { Point p; U id; stats32::Text name; };
static_assert(sizeof(Record)==44);
struct Entries {
    Record *first,*last,*cap,*local;
    Record data[16];
};
static_assert(sizeof(Entries)==0x2d0);
struct Original {
    struct View {
        U pad[0x108/4];
        Entries entries;
        float width,height;
        U other[(0x560-0x3e0)/4];
    } view{};
    U units[limit][0x700/4]{},bp[limit][0x800/4]{},controller[16]{};
    script32::State ui;
    console32::Handler handler{0,[](U,const char* s){Print(s);}};
    Original() {
        static_assert(offsetof(View,width)==0x3d8);
        Check(!ui.Run(setup));
        W(0x18ca654)=controller[12]=view.pad[0x28/4]=P(ui.wrapper);
        W(0x18ca5d0)=P(controller);
        for (U init:{0x108a5d0,0x108a610}) Call(init);
        for (auto* name:{generate,clear}) {
            auto* cmd=console32::FindCommand(name);
            Check(cmd);
            std::printf("%s %s\n",cmd->name,cmd->help);
        }
        handler.Add();
        auto& v=view.entries;
        v.first=v.last=v.local=v.data;
        v.cap=v.data+16;
        Call(0x9c5d40,{0,0,0,0,P(&view)+0x4cc});
    }
    ~Original() {
        handler.Remove();
        Call(0xa8cd90,{0,0,0,0,P(&view)});
        Call(0xbbc8a0,{},{W(P(&view)+0x4d0)});
        for (U exit:{0x10bc190,0x10bc160}) Call(exit);
        for (auto* name:{generate,clear}) Check(!console32::FindCommand(name));
        W(0x18ca63c)=W(0x18ca5d0)=W(0x18ca654)=0;
    }
    void Begin(bool attached) {
        W(0x18ca63c)=attached?P(&view):0;
        Call(0xa8cd90,{0,0,0,0,P(&view)});
        auto& first=*view.entries.last++;
        first.p={1.5f,2,3};
        first.id=18;
        stats32::Init(first.name,"existing");
        view.width=2; view.height=3;
    }
    void Add(U k,const Item& item) {
        auto& def=bp[k];
        def[0xdc/4]=item.x+(item.z<<8);
        std::memcpy(def+0x784/4,item.skirt,16);
        stats32::Init(*reinterpret_cast<stats32::Text*>(def+2),item.name.c_str());
        auto& u=units[k];
        u[0]=0x13a094c;
        u[0x1c0/4]=0x13a09e4;
        u[0x1ac/4]=P(def);
        u[0x22c/4]=item.index;
        u[0x288/4]=item.movement;
        u[0x15c/4]=item.dead?0x100:0;
        std::memcpy(u+0x80/4,&item.point,12);
        U out[3]{};
        Call(0x9c5d70,{0,0,0,0,P(out)},{P(&view)+0x4cc,P(u)});
    }
    void Execute(const char* text) {
        console32::ExecuteCommand(text);
        auto& v=view.entries;
        Summary(U(v.last-v.first),U(v.cap-v.first),v.first==v.local,view.width,view.height);
        for (auto* e=v.first;e!=v.last;++e) Row(e->p,e->id,e->name.c_str());
    }
    void Release(U count) {
        U out[2]{},head=W(P(&view)+0x4d0);
        Call(0x9c7590,{0,0,0,0,P(&view)+0x4cc,P(out)},{W(head),head});
        for (U i=0;i<count;++i) Call(0x4034a0,{0,P(bp[i]+2)});
    }
};
} // namespace templategen
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result=templategen::Run<templategen::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
