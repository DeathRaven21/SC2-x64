#include "sim_owners.h"

namespace simowners {
struct Original {
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            World w;
            w.Create({i});
            Writer archive(f);
            U a=P(&archive),root[]{w.sim,Lookup(0x153feb4)},owner[2]{};
            Call(0xb67050,{P(root),0,0,0,0,a});
            Check(Call(0x88f740,{P(owner),w.Field(0x924)},{a})==a);
            for (U j=0;j<2;++j) Check(Call(0x88f990,{w.sim+0x8d4,P(owner)},{a})==a);
            Check(Call(0x88fa30,{P(owner),w.Field(0x9d0)},{a})==a);
            Check(Call(0x88fad0,{P(owner),w.Field(0x9d4)},{a})==a);
            Check(Call(0x88fe90,{P(owner),w.Field(0x9cc)},{a})==a);
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            World w;
            Reader archive(f);
            U a=P(&archive),root[]{w.sim,Lookup(0x153feb4)},owner[2]{},other[2]{};
            Call(0xb668c0,{0,0,0,0,0,a},{P(root)});
            if (i%2) {
                U p=Call(0xefe00e,{},{0x9cc});
                w.Field(0x924)=Call(0x411510,{i,0,p});
                Call(0x88ebf0,{0,0,0,0,w.sim+0x924,a},{P(owner)});
            } else Check(Call(0x88f6d0,{P(owner),0,0,0,0,a},{w.sim+0x924})==a);
            for (U slot:{w.sim+0x8d4,P(other)}) Call(0x88f810,{},{a,slot,P(owner)});
            Check(other[0]==w.Field(0x8d4) && other[1]==w.Field(0x8d8));
            U copy[2]{};
            Check(Call(0x88fec0,{P(other),0,0,0,P(copy)})==P(copy));
            Check(Call(0x88fec0,{P(other),0,0,0,P(copy)})==P(copy));
            Check(copy[0]==other[0] && copy[1]==other[1]);
            if (copy[0]) {
                U ref[]{copy[0],Lookup(0x153bf5c)};
                Check(Call(0x890340,{},{P(ref)})==copy[0]);
                Check(Word(copy[1]+4)==4);
            }
            Call(0x88fef0,{P(copy)});
            Check(!copy[0] && !copy[1]);
            Release(P(other));
            Check(Call(0x88f9c0,{P(owner),0,0,0,0,a},{w.sim+0x9d0})==a);
            Check(Call(0x88fa60,{P(owner),0,0,0,0,a},{w.sim+0x9d4})==a);
            Check(Call(0x88fe20,{P(owner),0,0,0,0,a},{w.sim+0x9cc})==a);
            for (auto p:{w.Field(0x9d0),w.Field(0x9d4)}) if (p) {
                U ref[]{p,Lookup(p==w.Field(0x9d0)?0x15572b0:0x155d310)};
                Check(Call(p==w.Field(0x9d0)?0x890550:0x890590,{},{P(ref)})==p);
            }
            w.Verify({i});
        }
    }
};
} // namespace simowners

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    simowners::RegisterOwners();
    int rc=anires::Run<simowners::Original>(argc>1?std::atoi(argv[1]):512,"simowners32.tmp");
    simowners::FinishOwners();
    return rc;
}
