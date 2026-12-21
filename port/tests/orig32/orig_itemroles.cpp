#include "item_roles.h"

namespace strategyitem {
using namespace strategy32;
using namespace strategy32::items;
struct Original {
    condition32::Catalog spec;
    U brain=brain32archive::Create();
    ~Original() { Call(0x637f00,{},{brain}); }
    static U __thiscall Null(void*) { return 0; }
    void CheckBound(U j) {
        U storage[25]{},bp[0x160/4]{},vt[8]{};
        bp[0]=P(vt);
        vt[5]=P(reinterpret_cast<void*>(Null));
        Word(P(bp)+0x20)=15;
        Word(P(bp)+0x60)=U(-1);
        std::memcpy(reinterpret_cast<void*>(P(bp)+0xc),"test",5);
        const char* base="staging";
        Call(j?0x948930:0x948270,{P(base),brain,0,0,P(bp),P(storage)});
        CheckRole(P(storage),j);
        Require(storage[1]==brain && storage[18]==P(bp) && Byte(P(storage)+0x44));
        Require(Text(P(storage)+8)=="test" && Text(P(storage)+0x24)==base);
        Call(Word(roles[j]+0x5c),{},{P(storage)});
    }
    static void Register() {
        condition32::RegisterTasks();
        Call(0x1084de0);
        items::Register();
        RegisterLinks();
        RegisterRoles();
        Original sample;
        sample.CheckBound(0);
        sample.CheckBound(1);
        Item base;
        Require(Call(0x947700)==item);
        bptest::CheckObject(base.Addr(),item);
        static constexpr U init[]{0x948810,0x9492d0,0x949850};
        static constexpr U fini[]{0x9487d0,0x949290,0x949810};
        for (U j=0;j<3;++j) {
            U type=roles[j],t[26]{},ref[2]{},storage[25]{};
            bptest::Describe(0x15662b0+44*j,100);
            Call(0xb5cb00,{0,P(t)});
            t[0]=Word(type);
            for (U f:{init[j],0x949f00+j*0x80,0x94a690+j*32,0x94a6a0+j*32}) Call(f,{P(t)});
            for (U n:{0,2,3,5}) Require(t[18+n]==Word(type+0x48+n*4));
            Call(fini[j],{0,0,0,0,P(t)});
            bptest::ReleaseType(type);
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Require(ref[0]==P(storage) && ref[1]==type && Byte(P(storage)+0x44));
            CheckRole(P(storage),j);
            Call(0x94b720+48*j,{P(storage),0,0,0,P(ref)});
            Require(ref[0]==P(storage) && ref[1]==type);
            Call(Word(type+0x5c),{},{P(storage)});
            static constexpr U initStorage[]{0x948300,0x948950,0x949450};
            Call(initStorage[j],{0,0,0,0,P(storage)});
            CheckRole(P(storage),j);
            Call(Word(type+0x5c),{},{P(storage)});
        }
    }
    static void Finish() {
        Require(!Word(Call(0x632a40)+0x24));
        FinishRoles();
        FinishLinks();
        items::Finish();
        Call(0x10b7e60);
        Call(0x10b7f20);
        condition32::FinishTasks();
    }
    template<class A> void Transfer(A& a,U i,bool read) {
        spec.Bind(a,read);
        cmdlist32::Bind(a,read,brain,brain32archive::type);
        List<U> aliases;
        U owner[2]{},objects[3]{},mode=Plan{i}.Mode();
        bool owned=mode<=1;
        for (U j=0;j<3;++j) {
            if (read && owned) continue;
            U p=objects[j]=New(roles[j]);
            Require(Byte(p+0x44));
            Fill(p,{i+j*71+(read?33u:0u)},brain,P(spec.bp));
        }
        auto linksFirst=[&] {
            if (read) Call(0xb66560,{links,0,0,0,P(&a)},{aliases.Addr(),0});
            else {
                aliases.Resize(links,5);
                for (U j=0;j<4;++j) aliases.At(links,ptr,j)=objects[(j+1)%3];
                Call(0xb66df0,{P(&a),0,0,0,links},{aliases.Addr(),0});
            }
        };
        if (!mode) linksFirst();
        static constexpr U wrappers[]{0x948840,0x948890,0x949300,0x949350,0x949880,0x9498d0};
        for (U j=0;j<3;++j) {
            U& p=objects[j];
            if (owned) {
                if (read) Call(0x9528e0,{P(owner),0,0,0,0,P(&a)},{P(&p)});
                else Call(0x952950,{P(owner),p},{P(&a)});
            } else if (mode==2) {
                if (read) Call(0xb66560,{roles[j],0,0,0,P(&a)},{p,0});
                else Call(0xb66df0,{P(&a),0,0,0,roles[j]},{p,0});
            } else if (mode==3) {
                Call(wrappers[2*j+!read],{},{P(&a),p,1,0});
            } else if (mode==4) {
                U addr=(i/6)%2?0x94b2f0+176*j:0x94bcf0+80*j;
                if (read) Call(addr,{0,0,0,0,P(&a)},{p});
                else Call(addr+64,{P(&a),p});
            } else if (read) Call(0x94c950+144*j,{0,0,0,0,P(&a)},{p});
            else Call(0x94c990+144*j,{},{p,P(&a)});
            CheckRole(p,j);
            CheckItem(p,{i+j*71},brain,P(spec.bp));
        }
        if (mode==1) linksFirst();
        if (owned) {
            aliases.CheckSize(links,5);
            for (U j=0;j<4;++j) Require(aliases.At(links,ptr,j)==objects[(j+1)%3]);
            Require(!aliases.At(links,ptr,4));
            aliases.Resize(links,0);
        }
        for (U j=0;j<3;++j) Delete(roles[j],objects[j]);
    }
    void Write(FILE* f,U i) { Writer a(f); Transfer(a,i,false); }
    void Read(FILE* f,U i) { Reader a(f); Transfer(a,i,true); }
};
} // namespace strategyitem

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<strategyitem::Original>(argc>1?std::atoi(argv[1]):512,"itemroles32.tmp");
}