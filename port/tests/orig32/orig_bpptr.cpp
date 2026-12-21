#include "skirmish_bp.h"
#include "../bpptr_fixture.h"

namespace bpptrtest {
using bvser32::Word;
using bvser32::Lookup;
using bvser32::Slot;
void Run(U count) {
    abilityvec::RegisterVectors();
    skirmish32::RegisterBlueprints();
    auto storage=Call(0x606ee0);
    Check(storage==Call(0x606ee0));
    U t=Call(0x607820);
    Check(t==0x18f8730 && t==Call(0x607820) && t==Lookup(0x153d278));
    Check(Word(t+8)==4 && Word(t+0x60)==1 && !Word(t+20) && !Word(t+28) && !Word(t+0x5c));
    auto name=bptest::Name(t);
    Check(Call(0xb5c9c0,{},{P(name)})==t);
    U idx=Call(Slot(t,7),{0,t});
    Check(idx==t+100 && idx==Call(Slot(t,6),{0,t}) && !Call(0x607d30) && !Call(0x607d40));
    std::printf("%s %s %d\n",reinterpret_cast<char*>(storage),name,Word(t+12));
    bptest::ReleaseType(t);
    U raw[26]{},split[26]{};
    Call(0x607ee0,{P(raw)});
    Call(0x607f30,{P(split)});
    Call(0x607f40,{P(split)});
    for (U i=18;i<24;++i) {
        Check(raw[i]==Word(t+i*4));
        if (i!=20) Check(split[i]==raw[i]);
    }
    auto fn=[&](U i) { return Word(t+0x48+i*4); };
    rules32::Rules rules(0x70);
    U objects[3]{};
    U classes[]={Lookup(0x1534e9c),skirmish32::bpTypes[0],skirmish32::bpTypes[1]};
    for (int i=1;i<=2;++i) {
        auto& entry=skirmish32::blueprints[i-1];
        reftest::Text id;
        id.assign("id",2);
        U object=P(std::calloc(1,entry.size));
        Check(Call(entry.ctor,{0,P(&id)},{object,P(&rules)})==object);
        objects[i]=object;
    }
    for (U i=0;i<count;++i) {
        U p=objects[i%3],ref[2]{},target[2]{};
        Check(Call(0x608620,{},{P(ref),P(&p)})==P(ref));
        Check(ref[0]==P(&p) && ref[1]==t && Call(0x6087a0,{},{P(ref)})==P(&p));
        Check(Call(0x608540,{P(ref)})==P(&p));
        reftest::Text text;
        Call(Slot(t,4),{0,t},{P(&text),P(ref)});
        Print({reftest::Data(text),text.size},reinterpret_cast<void*>(p));
        Check(Call(Slot(idx,1),{0,idx},{P(&p)})==U(p!=0));
        Check(Call(Slot(idx,0),{0,idx},{P(target),P(&p),0})==P(target));
        Check(target[0]==p && target[1]==classes[i%3]);
        U source[]={p,target[1],0,0,1},slot=objects[2];
        Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
        Check(slot==p);
        source[0]=rules.ref[0];
        source[1]=rules.ref[1];
        Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
        Check(!slot);
        U out[2]{};
        Check(Call(fn(0),{},{P(out)})==P(out) && out[0] && out[1]==t);
        Call(fn(2),{},{out[0]});
        Check(Call(fn(1),{},{P(out),P(ref)})==P(out) && Word(out[0])==p && out[1]==t);
        Call(fn(2),{},{out[0]});
        slot=objects[1];
        Check(Call(fn(3),{},{P(out),P(&slot)})==P(out) && out[0]==P(&slot) && out[1]==t && slot==objects[1]);
        Check(Call(fn(4),{},{P(out),P(&slot),P(ref)})==P(out) && out[0]==P(&slot) && out[1]==t && slot==p);
        Check(Call(fn(4),{},{P(out),0,P(ref)})==P(out) && !out[0] && out[1]==t);
    }
    for (U i=1;i<=2;++i) Call(Slot(objects[i],2),{0,objects[i]},{1});
    for (U addr:{0x10a3290,0x10a3230,0x10a3200}) Call(addr);
    Check(Word(t)==0x131f4a4);
    skirmish32::EndBlueprints();
    abilityvec::EndVectors();
}
} // namespace bpptrtest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bpptrtest::Run(argc>1 ? std::atoi(argv[1]):256);
}
