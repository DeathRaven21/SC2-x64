#include "abilitybp.h"
#include "../abilitybp_fixture.h"
#include <fcntl.h>
#include <io.h>

namespace abilitybp {
using namespace ability32;
struct Driver {
    script32::State vm;
    Spec spec;
    Ability bp{};
    U type=Lookup(0x15342b4);
    void Metadata() {
        Check(Word(type+0x30)-Word(type+0x2c)==20 && Word(Word(type+0x2c)+4)==Lookup(0x1534e9c));
        Check(Call(0x54ee60)==type && Call(0x54eea0)==Lookup(0x1534e9c));
        // Cached type lookups emitted separately from the field helpers.
        const U descriptor[]={0x1535450,0x1534fd0,0x1534ee4,0x15354f8,0x153507c,0x1535348,0x1535144,
            0x1534f48,0x153520c,0x1535298,0x1535008,0x15352b8,0x1534f78,0x1534fa0,0x15350b0,
            0x1535118,0x1535268,0x1535178,0x15351dc,0x153523c,0x1534ebc,0x1534f18};
        for (U i=0;i<sizeof(descriptor)/sizeof(*descriptor);++i) {
            U expected=Lookup(descriptor[i]);
            Check(expected && Call(0x54c570+32*i)==expected);
        }
        U state=3,ref[2]{};
        Check(Call(0x7a62c0,{P(&state),0,0,0,P(ref)})==P(ref));
        Check(ref[0]==P(&state) && ref[1]==Lookup(0x1535298));
        std::puts(Name(type));
        for (U f=Word(type+0x3c);f<Word(type+0x40);f+=20) {
            U rank=0;
            for (U p=Word(type+0x3c);p<Word(type+0x40);p+=20) rank+=Word(p+8)<Word(f+8);
            std::printf("%s %s %u %u %s\n",reinterpret_cast<char*>(Word(f)),Name(Word(f+4)),rank,
                        Word(f+12),Word(f+16) ? reinterpret_cast<char*>(Word(f+16)) : "");
        }
        for (int pass=0;pass<2;++pass) {
            U copy[25]{};
            Call(0xb5cb00,{0,P(copy)});
            copy[0]=Word(type);
            Call(Slot(type,9),{0,P(copy)});
            if (pass) Call(0x547be0,{0,0,0,0,P(copy)});
            else Call(Slot(type,2),{0,P(copy)},{0});
            Check(!copy[15] && !copy[11]);
        }
    }
    void Make(const std::string& name) {
        bp.Init(spec,name);
        auto self=P(&bp);
        U ref[2]{};
        Check(Call(Slot(self,0),{0,self})==type);
        Check(Call(Slot(self,1),{0,self},{P(ref)})==P(ref) && ref[0]==self && ref[1]==type);
        Check(Call(0x54bb60,{self,0,0,0,P(ref)})==P(ref) && ref[0]==self && ref[1]==type);
    }
    void Run(const std::string& s) { blueprint32::Run(vm,s); }
    bool Read(std::string& path,std::string& kind) {
        if (!bpdata::Read(stdin,vm.Get(),path,kind)) return false;
        U obj[5]{};
        Call(0x46f450,{0,P(obj)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Set(vm.Get(),obj,"input");
        Release(obj);
        return true;
    }
    void Load() { bp.base.Load(vm); }
    void Trace() {
        auto self=P(&bp);
        auto mask=[](U p) { std::printf(" %08x%08x",Word(p+4),Word(p)); };
        std::printf("%s %s %d",bp.base.id.c_str(),bp.resourceId.c_str(),bp.base.ordinal);
        for (U p=self+0x2c8;p<self+0x2e8;p+=8) mask(p);
        for (U p=Word(self+0xc8);p!=Word(self+0xcc);p+=32) mask(p+24);
        for (int k=-1;k<5;++k) std::printf(" %d",int(Call(0x547a90,{0,0,self,0,U(k)})&255));
        Run("result=encode(input)");
        std::printf(" %s\n",Result(vm).c_str());
    }
    void Drop() {
        Check(Call(0x547410,{0,P(&bp)},{0})==P(&bp));
        Check(!Word(Call(0x5488b0)+0x24));
    }
};
} // namespace abilitybp
int main(int argc,char** argv) {
    if (argc>1 && std::string(argv[1])=="--input") _setmode(_fileno(stdin),_O_BINARY);
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    ability32::RegisterAbility();
    int rc=abilitybp::Run<abilitybp::Driver>(argc,argv);
    Call(0x109dc20);
    ability32::EndTypes();
    return rc;
}
