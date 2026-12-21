#include "abilitytypes.h"
#include "../abilitytypes_fixture.h"

namespace abilitytypes {
using namespace ability32;

struct Driver {
    script32::State vm;
    U types[16]{};
    void Metadata() {
        const U descriptors[]={0x1534f78,0x1534fa0,0x1534fd0,0x1535008,0x1535040,0x153507c,
            0x15350b0,0x15350e0,0x1535118,0x1535144,0x1535178,0x15351a8,0x15351dc,0x153520c,0x153523c,0x1535268};
        const U sizes[]={3,0x38,0x20,0x44,0x20,8,0x14,0x28,0x24,0x40,0x80,0x20,0x40,0x24,0x84,8};
        const U fields[]={0x5452d0,0x5454f0,0x545750,0x5458c0,0x545aa0,0x545c60,0x545dd0,0x545fd0,
                          0x5461d0,0x5463e0,0x546650,0x546900,0x546aa0,0x546d80,0x546f00,0x547110};
        const U drop[]={0x545290,0x5454b0,0x545710,0x545880,0x545a60,0x545c20,0x545d90,0x545f90,
                        0x546190,0x5463a0,0x546610,0x5468c0,0x546a60,0x546d40,0x546ec0,0x5470d0};
        for (U k=0;k<16;++k) {
            U t=types[k]=Lookup(descriptors[k]);
            Check(t==0x18cfe58+k*0x68 && Word(t+8)==sizes[k] && !Word(t+0x14) && !Word(t+0x1c));
            std::printf("%s %d\n",Name(t),int(Word(t+12)));
            for (U p=Word(t+0x3c);p!=Word(t+0x40);p+=20) {
                int rank=0;
                for (U q=Word(t+0x3c);q!=Word(t+0x40);q+=20) rank+=Word(q+8)<Word(p+8);
                Check(Word(p+8)+Word(Word(p+4)+8)<=sizes[k]);
                std::printf("%s %s %d %d %s\n",reinterpret_cast<char*>(Word(p)),Name(Word(p+4)),rank,
                            int(Word(p+12)),reinterpret_cast<char*>(Word(p+16)));
            }
            for (int pass=0;pass<2;++pass) {
                U copy[25]{};
                Call(0xb5cb00,{0,P(copy)});
                copy[0]=Word(t);
                if (!pass) {
                    Call(Slot(t,9),{0,P(copy)});
                    Call(Slot(t,2),{0,P(copy)},{0});
                } else {
                    Call(fields[k],{P(copy)});
                    Check(copy[16]-copy[15]==Word(t+0x40)-Word(t+0x3c));
                    Call(drop[k],{0,0,0,0,P(copy)});
                }
                Check(copy[0]==0x131f4a4 && !copy[15]);
            }
        }
    }
    bool Test(int k) {
        alignas(8) U item[34];
        std::memset(item,0xcc,sizeof(item));
        U p=P(item);
        const U init[]={0x545190,0x545330,0x545350,0x545530,0x545920,0x546690,0x545ae0,0x545e40,
                        0x546050,0x546230,0x546450,0x5466a0,0x5466e0,0x546ae0,0x546b30,0x546fa0};
        if (k<2 || (k>=4 && k<=6) || k==15) Check(Call(init[k],{p})==p);
        else Check(Call(init[k],{},{p})==p);
        U ref[]={p,types[k]},in[5]{},out[5]{};
        Get(P(vm.wrapper),in,"input");
        bool ok=Call(0x504220,{},{in[0],in[1],in[2],in[3],in[4],P(ref),0})&255;
        Check(Call(0x5041b0,{},{P(out),P(ref),P(vm.wrapper)})==P(out));
        Set(vm.Get(),out,"output");
        Release(out);
        Check(!vm.Top());
        const U drop[]={0,0x547530,0x545590,0x547510,0,0,0,0x545590,0x547580,0x5464a0,
                        0x5475b0,0x546740,0x547590,0x546bf0,0x5475d0,0};
        if (k==4) {
            U type=Lookup(0x1535450);
            U idx=Call(Slot(type,6),{0,type});
            Call(Slot(idx,2),{0,idx},{p+4,0});
            if (item[2]) Call(0xbbc8a0,{},{item[2]});
            Check(!item[6] && !item[7]);
        }
        if (k==1) Call(0x5474e0,{0,0,0,0,p});
        if (drop[k]) Call(drop[k],{0,0,0,0,p+(k==7 ? 4 : 0),p});
        return ok;
    }
    void Run(const std::string& src) { blueprint32::Run(vm,src); }
    std::string Result() { return blueprint32::Result(vm); }
};
} // namespace abilitytypes

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    ability32::RegisterTypes();
    int rc=abilitytypes::Run<abilitytypes::Driver>(argc>1 ? std::atoi(argv[1]) : 512);
    ability32::EndTypes();
    return rc;
}
