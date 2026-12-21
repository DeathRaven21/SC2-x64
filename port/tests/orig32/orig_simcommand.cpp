#include "console.h"
#include "unit_runtime.h"
#include "../simcommand_fixture.h"

namespace simcmd {
using namespace bvser32;
struct Manager {
    U* vt;
    U slots[18]{};
    std::vector<char> bytes;
    Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Send)); }
    static void __thiscall Send(Manager* self,U* msg) {
        self->bytes.assign(reinterpret_cast<char*>(msg[0]),reinterpret_cast<char*>(msg[1]));
        Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
};
struct DB {
    struct Node {
        Node *left,*parent,*right;
        U key=0,value=0;
        unsigned char color=1,nil=0;
    };
    U unused=0;
    Node* head=&sentinel;
    U count=nEntities;
    Node sentinel{},nodes[nEntities]{};
    DB() {
        sentinel.nil=1;
        sentinel.left=sentinel.parent=nodes;
        sentinel.right=nodes+nEntities-1;
        for (U i=0;i<nEntities;++i) {
            Node& n=nodes[i];
            n.key=Id(i);n.left=head;
            n.parent=i ? &n-1:head;
            n.right=i+1<nEntities ? &n+1:head;
        }
    }
};
struct Original {
    Manager manager;
    U marshaller[2]{};
    U sim[0xad0/4]{},command[4]{},armySlots[2]{},armies[2]{P(armySlots),P(armySlots+1)};
    DB db;
    unit32::Unit units[nEntities];
    unit32::Entity plain;
    Original() {
        Check(Call(0x7f0970,{P(marshaller),P(&manager)})==P(marshaller));
        Call(0x861d70,{0,1,0,0,P(command)},{P("capture")});
        command[0]=0x13672bc;command[3]=P(reinterpret_cast<void*>(&Capture));
        sim[0]=0x1381b24;
        Word(P(sim)+0x9cc)=P(&db);
        Word(P(sim)+0x938)=P(armies);Word(P(sim)+0x93c)=P(armies+2);
        for (U i=0;i<nEntities;++i) {
            if (i==8) continue;
            U e=i==3?plain.Obj():units[i].Entity();
            Word(e+0x190)=Id(i);
            db.nodes[i].value=e;
        }
    }
    ~Original() {
        Call(0x861e90,{},{P(command)});
        Call(0x10b1370);
        Call(0x7f0980,{P(marshaller)});
        Call(0x7f0990,{P(marshaller)});
    }
    static void __cdecl Capture(U sim,console32::Args* args,void* pos,U army,U units) {
        U a=Word(sim+0x938);
        U index=army==Word(a)?0:army==Word(a+4)?1:~0u;
        Check(index!=~0u || !army);
        std::vector<U> selected;
        for (U p=Word(units+8);p!=Word(units+12);p+=4) selected.push_back(Word(Word(p)+0x190));
        std::vector<std::string> values;
        for (auto* p=args->begin;p!=args->end;++p) values.emplace_back(p->c_str(),p->size);
        Resolved(pos,index,selected,values);
    }
    struct Recording {
        U* vt;
        U cursors[6]{},slots[8]{};
        bool destroyed=false;
        Recording() : vt(slots) {
            slots[0]=P(reinterpret_cast<void*>(&Destroy));
            slots[7]=P(reinterpret_cast<void*>(&Write));
        }
        static void __thiscall Destroy(Recording* self,U release) {
            Check(release==1);
            self->destroyed=true;
        }
        static bool __thiscall Write(Recording*,const char* data,U size) {
            Packet(data,size);return true;
        }
    };
    void Receive(const Input& s) {
        auto bytes=manager.bytes;
        Unsorted(bytes,s);
        U msg[20]{P(bytes.data()),P(bytes.data()+bytes.size())};
        U decoder[7]{};
        Recording replay;
        U out=s.point[2]&1?P(&replay):0;
        Call(0x7ee400,{P(decoder),0,P(&out)},{P(sim),0,0});
        Check(!out && decoder[0]==0x137b574);
        Call(0x7ee490,{0,P(decoder)},{P(msg),0});
        Check(!replay.destroyed);
        Call(0x7ee440,{},{P(decoder)});
        Check(replay.destroyed==bool(s.point[2]&1));
        Call(0x7ee400,{P(decoder),0,P(&out)},{P(marshaller),0,0});
        Call(0x7ee4f0,{0,P(decoder)},{P(msg)});
        Call(0x7ee440,{},{P(decoder)});
    }
    void Run(const Input& s) {
        U ids[10]{},out[3]{};
        Call(0x402ec0,{0,P(ids+2)});
        for (U id:s.ids) Call(0x404650,{0,0,0,0,id,P(out)},{P(ids+2)});
        Call(0x7f1ef0,{0,P(marshaller)},{P(s.text.c_str()),P(s.point),s.army,P(ids)});
        Call(0x87d690,{0,P(sim)},{P(s.text.c_str()),P(s.point),s.army,P(ids)});
        Call(0x402df0,{0,P(ids+2)});
        Receive(s);
    }
};
} // namespace simcmd

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    console32::SetupCommands();
    int result=simcmd::Cases<simcmd::Original>(argc>1?std::atoi(argv[1]):512);
    console32::FinishCommands();
    return result;
}
