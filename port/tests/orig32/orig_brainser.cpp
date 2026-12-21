#include "brain_archive.h"

namespace brainser {
using namespace brain32archive;
struct Original {
    References refs;
    static void Register() {
        brain32archive::Register();
        bptest::Describe(0x153fab0,0xf8);
        Require(Call(0x6316f0)==type && Call(0x631770)==brainperson32::profile);
        Require(Call(0x631f80,{0,0x18d56a4})==type && Call(0x632140,{0,0x18d571c})==type);
        U p=Create(0x637f20),ref[2]{};
        Require(Call(0x637f30,{p,0,0,0,P(ref)})==P(ref));
        Require(ref[0]==p && ref[1]==type);
        Call(0x637f00,{},{p});
        U stage=Stage();
        Call(0x6316d0,{P(&stage)});
    }
    static void Finish() {
        Require(!Word(Call(0x632a40)+0x24) && !Word(Call(0x675c60)+0x24));
        Require(!Word(Call(0x901310)+0x24));
        brain32archive::Finish();
    }
    static void Transfer(U a,U army,const Sample& d,bool read) {
        U p=Word(army+0x26c),owner[2]{},ref[]{p,type};
        switch (d.Mode()) {
        case 0:
        case 2:
            if (read) Call(0xb66560,{d.Mode()?type:armyType,0,0,0,a},{d.Mode()?p:army,0});
            else Call(0xb66df0,{a,0,0,0,d.Mode()?type:armyType},{d.Mode()?p:army,0});
            break;
        case 1:
            if (read) {
                U q=Call(0xb66610,{},{a,P(owner)});
                Require(Word(q) && Word(q+4)==type);
                Word(q+16)=2;
                Word(army+0x26c)=Word(q);
            } else Call(0xb66e90,{0,0,0,0,0,a},{P(ref),2,P(owner)});
            break;
        case 3: Call(read?0x62b600:0x62b620,{},{a,p,U(d.Version()),0}); break;
        case 4: Call(read?0x637f60:0x637f70,{U(d.Version()),p},{a}); break;
        case 5: Call(read?0x639a10:0x639a20,{U(d.Version()),p},{a}); break;
        default: Call(read?0x63ad20:0x63b180,{0,a},{p,U(d.Version())}); break;
        }
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        armyserde32::Army army;
        Word(army.p+0x268)=refs.Sim();
        Word(army.p+0x26c)=Create();
        refs.Fill(Word(army.p+0x26c),army.p,d);
        Writer a(f);
        refs.BindRefs(a,army.p,false);
        Transfer(P(&a),army.p,d,false);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        armyserde32::Army army;
        if (d.Mode()>1) {
            Word(army.p+0x26c)=Create();
            refs.Preload(Word(army.p+0x26c),d);
        }
        Reader a(f);
        refs.BindRefs(a,army.p,true);
        Transfer(P(&a),army.p,d,true);
        U p=Word(army.p+0x26c);
        refs.Verify(p,army.p,d);
        if (d.Version()<2) {
            // The reference map never claims its newly created objects.
            // Let the reader dispose of them without a second deletion by
            // the brain during isolated teardown.
            U n=0;
            for (U j=Word(P(&a)+0x18);j<Word(P(&a)+0x1c);j+=20)
                if (Word(j+4)==net32::net) { Require(Word(j+16)==1); ++n; }
            Require(n==d.Size());
            Call(0x634dd0,{p+0x78});
        }
    }
};
} // namespace brainser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<brainser::Original>(argc>1 ? std::atoi(argv[1]):512,"brainser32.tmp");
}