#include "bvser.h"
#include "statvalues.h"
#include "vector_unwind.h"
#include "../rangeregistry_fixture.h"

namespace rangereg {
using bvser32::Word;
static U finish;
static int __cdecl AtExit(U callback) { finish=callback;return 0; }

struct Key {
    stats32::Text text{};
    U value=0;
    explicit Key(const std::string& name) {
        text.capacity=15;
        Call(0x405770,{0,P(&text)},{P(name.data()),U(name.size())});
    }
    ~Key() { Call(0x4034a0,{0,P(&text)}); }
};
struct Original {
    static U Head() { return Word(0x18ed474); }
    static U Size() { return Word(0x18ed478); }
    static U At(U index) {
        U p=Word(Head());
        while (index--) Call(0x9f5c80,{0,0,P(&p)});
        return p;
    }
    static std::string Name(U p) {
        auto& text=*reinterpret_cast<stats32::Text*>(p+12);
        return {text.c_str(),text.size};
    }
    static U Type(U object) {
        if (!object) return 0;
        U table=Word(object);
        Check(table>=0x1394f58 && table<=0x1394ff8 && (table&15)==8);
        return table==0x1394f68 ? 100+Word(object+4) : (table-0x1394f48)/16;
    }
    static U Find(const std::string& name) {
        Key key(name);
        return Call(0x9f0100,{P(&key)});
    }
    static void Inspect(int i) {
        if (i&1) {
            finish=0;
            Call(0x1088a70);
            Check(finish==0x10bac50);
        } else Check(Call(0x9efa60)==0x18ed470);
        Check(Size()==15);
        for (U p=Word(Head());p!=Head();Call(0x9f5c80,{0,0,P(&p)})) {
            auto name=Name(p);
            auto object=Find(name);
            Check(object && object==Word(p+40));
            Record(name,Type(object));
        }
        for (const char* name:{"","allmilitary","Maximum","DIRECTFIRE","Omni","Shield",
                               "An unknown extractor"}) Record(name,Type(Find(name)));
        Call((i&1)?finish:0x9f0060);
        Check(!Head() && !Size());
    }
    Original() { Check(Call(0x9f2fb0)==0x18ed470); }
    ~Original() { Call(0x9f0130);Check(!Head() && !Size()); }
    void Insert(const std::string& name,bool direct) {
        Key key(name);
        U before=Size();
        if (direct) {
            U result[2]{};
            Call(0x9f4860,{0,0,0,0,0,P(&key)},{P(result)});
            Check(Name(result[0])==name && (result[1]&255)==Size()-before);
        } else {
            auto slot=Call(0x9f2ff0,{0,P(&key)});
            Check(!Word(slot) && Name(slot-40)==name);
        }
        std::printf("%u ",Size()-before);
    }
    void Erase(U first,U last) {
        U at=At(first),end=At(last),result=0;
        Call(0x9f4960,{0,0,0,0,P(&result)},{at,end});
        Check(result==end);
    }
    void Dump() {
        auto head=Head();
        U count=Size(),node=Word(head);
        for (U i=0;i<count;++i) {
            Check(node!=head);
            Record(Name(node),0);
            Call(0x9f5c80,{0,0,P(&node)});
        }
        Check(node==head);
        while (count) {
            Call(0x9f5c20,{0,0,P(&node)});
            Check(node==At(--count));
        }
    }
    static void Limits() {
        vector32::Cleanup(0x9f5b60,{0x9f5bcd});
        Check(Call(0x9f5fb0)==0x7ffffff && vector32::Read(0x9f4a5e)==0x7fffffe);
        Check(!std::strcmp(reinterpret_cast<const char*>(vector32::Read(0x9f4a73)),
                           "map/set<T> too long"));
    }
};
} // namespace rangereg

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xefdfec,reinterpret_cast<void*>(rangereg::AtExit));
    return rangereg::Run<rangereg::Original>(argc,argv);
}
