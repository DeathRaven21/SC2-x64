#include "bvser.h"
#include "../unitweak_fixture.h"
#include <cstring>

namespace unitweak {
using bvser32::Word;
using bvser32::Slot;
struct Ref { U object,type; };
struct Link { U owner,next; };
struct Target { U vptr,head; };
struct Descriptor { U vt,pad; char name[24]; };
struct Locator { U tag,offset,cd; Descriptor* type; U hierarchy; };
static Descriptor descriptor{0,0,".?AVTestUnit@@"};
static Locator locator{0,16,0,&descriptor,0};
static U derivedTable[]{P(&locator),0};
static U typeVtbl[11],derived[25],baseType,weak;
static const char* __thiscall Name(void*) { return "TestUnit"; }

struct State {
    unitweak::Link links[12]{};
    struct Full { U pad[4]; Target unit; } objects[4]{};
    U units[4]{};
    State() {
        for (U i=1;i<4;++i) {
            units[i]=P(&objects[i].unit);
            Call(0x795830,{units[i]});
            Verify(Word(units[i])==0x1375984 && !Word(units[i]+4));
            if (i>1) Word(units[i])=P(derivedTable+1);
        }
    }
    ~State() { for (U i=1;i<4;++i) if (units[i]) Destroy(i); }
    static void Setup() {
        bvser32::Redirect();
        Call(0x5e4070);
        Call(0x5e4740);
        baseType=bvser32::Lookup(0x153b8e8);
        weak=bvser32::Lookup(0x153b904);
        std::memcpy(typeVtbl,reinterpret_cast<void*>(0x13a5f90),sizeof typeVtbl);
        typeVtbl[3]=P(reinterpret_cast<void*>(&Name));
        Call(0xb5cb00,{0,P(derived)});
        derived[0]=P(typeVtbl);
        U base[]{P("IUnit"),baseType,16,0,0};
        Call(0xb5c720,{0,0,0,0,P(base)},{P(derived)});
        Call(0xb5c470,{},{P(&descriptor),P(derived)});
        Verify(bvser32::Lookup(P(&descriptor))==P(derived));
        Call(0xb661b0);
        Verify(Word(baseType+8)==8 && Word(weak+8)==8);
        Verify(Word(weak+0x14)==0x5e4580 && Word(weak+0x1c)==0x5e4550);
        Verify(Call(0x5e44c0,{0,weak})==weak+0x64 && Call(0x5e44d0,{0,weak})==weak+0x64);
        Verify(Call(0x5e45c0)==baseType);
        auto name=[](U type) { return reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})); };
        std::printf("%s %u %s %u\n",name(baseType),Word(baseType+12),name(weak),Word(weak+12));
    }
    void LinkTo(U i,U ptr) { Call(0x5e45f0,{P(&links[i]),ptr}); }
    void Link(U i,U j) { LinkTo(i,units[j]); }
    void Destroy(U i) {
        Call(0x795840,{0,units[i]});
        Verify(!Word(units[i]+4));
        units[i]=0;
    }
    U Id(U ptr) const {
        for (U i=0;i<4;++i) if (units[i]==ptr) return i;
        std::abort();
    }
    Ref Dynamic(U ptr) {
        Ref ref{};
        Verify(Call(0x5e4690,{ptr,0,0,0,P(&ref)})==P(&ref));
        return ref;
    }
    void Trace() {
        for (auto& link:links) {
            U slot=P(&link);
            U target=Call(0x5e45e0,{slot});
            auto id=Id(target);
            Ref ref{},w{slot,weak};
            Call(0x5e4510,{0,weak+0x64},{P(&ref),slot,U(-7)});
            Verify(ref.object==(id>1 ? target-16 : target));
            Verify(ref.type==(id>1 ? P(derived) : baseType));
            Verify(Call(0x5e44e0,{0,weak+0x64},{slot})==U(id!=0));
            Verify(Call(0x5e4aa0,{},{P(&ref)})==target);
            struct String { U proxy; union { char small[16]; char* heap; }; U size,cap; } out{};
            Call(0x5e4340,{0,weak},{P(&out),P(&w)});
            Text(std::string(out.cap<16 ? out.small : out.heap,out.size),reinterpret_cast<void*>(ref.object));
            Call(0x4034a0,{0,P(&out)});
            std::printf("%u",id);
        }
        for (auto unit:units) {
            std::putchar('/');
            for (U p=unit ? Word(unit+4) : 0;p;p=Word(p+4))
                std::printf("%x",(p-P(links))/8);
        }
    }
    void Save(FILE* f) {
        bvser32::Writer writer(f);
        for (U i=1;i<4;++i) {
            Ref ref=Dynamic(units[i]);
            Call(0xb67050,{P(&ref),0,0,0,0,P(&writer)});
        }
        for (U i=0;i<12;++i) {
            auto target=Call(0x5e45e0,{P(&links[i])});
            switch (i%4) {
            case 0: writer.Write(weak,&links[i]); break;
            case 1: Verify(Call(0x5e46d0,{P(&target)},{P(&writer)})==P(&writer)); break;
            case 2: Call(0x5e47c0,{P(&target),0,0,0,0,P(&writer)}); break;
            case 3: Verify(Call(0x5e4a70,{0,target},{P(&writer)})==P(&writer)); break;
            }
        }
        Call(Slot(P(&writer),16),{0,P(&writer)});
    }
    void Load(FILE* f) {
        bvser32::Reader reader(f);
        for (U i=1;i<4;++i) {
            Ref ref=Dynamic(units[i]);
            Call(0xb668c0,{0,0,0,0,0,P(&reader)},{P(&ref)});
        }
        for (U i=0;i<12;++i) {
            if (!(i%4)) reader.Read(weak,&links[i]);
            else {
                U target=0;
                U addr=i%4==1 ? 0x5e46c0 : i%4==2 ? 0x5e47b0 : 0x5e4a00;
                Verify(Call(addr,{0,P(&reader),0,0,P(&reader),P(&target)})==P(&reader));
                LinkTo(i,target);
            }
        }
    }
};
} // namespace unitweak

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return unitweak::Run<unitweak::State>(argc>1 ? std::atoi(argv[1]) : 256,"unitweak_orig.tmp");
}
