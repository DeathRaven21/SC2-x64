#include "skirmish_vectors.h"

namespace abilityvec {
namespace {
U owner[2]{};

// Only the four retail record types without archive callbacks use these
// fixture callbacks. Conditions, events and nested vectors use the real ones.
void __cdecl SaveValue(U a,U obj,int version,U context) {
    Check(!version && context==P(owner));
    U code=kind==2 || kind==3 ? Word(obj+28):kind==5 ? Word(obj+20):
           U(floats::FromBits(Word(obj+4)));
    Sample(kind==3 ? 2:kind,obj,code,false);
    Call(Slot(a,8),{0,a},{code});
}
void __cdecl LoadValue(U a,U obj,int version,U context) {
    Check(!version && context && !Word(context) && !Word(context+4));
    U code=0;
    Call(Slot(a,9),{0,a},{P(&code)});
    Sample(kind==3 ? 2:kind,obj,code,true);
}
} // namespace

struct Vectors {
    Vector v;
    U type=types[kind],item=items[kind],index=indices[kind];
    const VectorSlots& slot=slots[kind];
    const char* name=bptest::Name(type);
    Vectors() {
        Check(bptest::Name(type)==name && Call(0xb5c9c0,{},{P(name)})==type);
        bptest::ReleaseType(type);
        constexpr U lookup[]={0,0x5895f0,0,0x589690,0x5896f0,0x589750,0x589770,0x589790};
        if (lookup[kind]) Check(Call(lookup[kind])==type);
        if (!kind || kind==4) {
            U raw[25]{};
            Call(kind ? 0x581cb0:0x581230,{P(raw)});
            Call(kind ? 0x581cc0:0x581240,{P(raw)});
            for (int j=18;j<24;++j) Check(raw[j]==Word(item+4*j));
        }
        std::printf("%s %u\n",name,Word(type+12));
        owner[0]=P(&v);
        owner[1]=type;
    }
    ~Vectors() { DropVector(kind,v); }
    void Verify(bool fill) {
        Check(Call(Slot(index,1),{0,index},{P(&v)})==Count());
        constexpr U count[]={0x57f920,0x57f290,0x582620,0x580c60,0x580d70,0x580eb0,0x581010,0x581160};
        constexpr U at[]={0x57f940,0x57f2a0,0x582630,0x580c70,0x580d90,0x580ed0,0x581030,0x581170};
        constexpr U alt[]={0x57f940,0x5829f0,0x5840e0,0x582cf0,0x583010,0x583360,0x583660,0x583920};
        Check(Call(count[kind],{P(&v),P(&v)})==Count());
        for (U i=0;i<Count();++i) {
            U ref[2]{},other[2]{};
            Check(Call(Slot(index,0),{0,index},{P(ref),P(&v),i})==P(ref));
            Check(ref[0]==v.begin+i*Word(item+8) && ref[1]==item);
            for (U fn:{at[kind],alt[kind]})
                Check(Call(fn,kind==7 ? Regs{P(&v),0,i}:Regs{i,P(&v)})==ref[0]);
            Check(Call(slot.ref,{ref[0],0,0,0,P(other)})==P(other));
            Check(other[0]==ref[0] && other[1]==item);
            Sample(kind,ref[0],Code(i),fill);
        }
    }
    void Save(FILE* file,U n) {
        bvser32::Writer out(file);
        for (trial=0;trial<n;++trial) {
            U p=P(&v),n=Count();
            if (!(trial&1)) Resize(index,p,n);
            else switch (kind) {
            case 1: Call(0x580b30,{0,0,p},{n}); break;
            case 2: Call(0x5825d0,{},{p,n}); break;
            case 3: Call(0x580c30,{0,0,p},{n}); break;
            case 4: Call(0x580d40,{},{p,n}); break;
            case 5: Call(0x580e70,{0,0,p},{n}); break;
            case 6: Call(0x580fa0,{},{p,n}); break;
            case 7: Call(0x5838d0,{0,n,p},{38,floats::Bits(1.f)}); break;
            default: Resize(index,p,n); break;
            }
            Verify(true);
            reftest::Text result;
            Call(Slot(type,4),{0,type},{P(&result),P(owner)});
            Lexical(name,std::string(reftest::Data(result),result.size),&v);
            Call(0xb66df0,{P(&out),0,0,0,type},{P(&v),P(owner)});
            if (!Count()) continue;
            Check(Call(slot.write,{0,0,0,0,0,P(&out)},{v.begin,P(owner)})==P(&out));
            Call(slot.save,{},{P(&out),v.begin,P(owner)});
        }
    }
    void Load(FILE* file,U n) {
        bvser32::Reader in(file);
        for (trial=0;trial<n;++trial) {
            in.Read(type,&v);
            Verify(false);
            if (!Count()) continue;
            U blank[2]{};
            Check(Call(slot.read,{P(&in)},{v.begin,P(blank)})==P(&in));
            Call(slot.load,{0,0,0,0,P(&in)},{v.begin,P(blank)});
            Verify(false);
        }
    }
};
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    RegisterVectors();
    for (U j:{2,5,6,7}) {
        U t=items[j];
        Check(!Word(t+20) && !Word(t+28));
        Word(t+20)=P(reinterpret_cast<void*>(SaveValue));
        Word(t+28)=P(reinterpret_cast<void*>(LoadValue));
    }
    for (U i=0;i<8;++i) Cases<Vectors,8>(argc>1 ? unsigned(std::atoi(argv[1])):512,"skirmishvec32.tmp",i);
    EndVectors();
}
