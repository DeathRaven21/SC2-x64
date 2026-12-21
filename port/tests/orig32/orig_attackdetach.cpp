#include "weapon_script.h"
#include "../attackdetach_fixture.h"

namespace attackdetach {
using bvser32::Word;
struct Original {
    U owner[0xb0/4]{},entries[6][2]{};
    explicit Original(U kind) {
        for (auto& v:entries) Call(0x6937d0,{P(v)});
        if (kind==2) Call(0x6936c0,{},{P(owner)});
        else Call(0x6937c0,{P(owner)});
    }
    void Attach(U j) {
        auto* node=entries[j];
        node[0]=owner[1];
        node[1]=P(owner+1);
        owner[1]=Word(node[0]+4)=P(node);
    }
    void Destroy(U kind) {
        switch (kind) {
        case 0: Call(0x692740,{0,P(owner)}); break;
        case 1: Call(0x692800,{0,P(owner)},{0}); break;
        case 2: Call(0x693990,{},{P(owner)}); break;
        }
        Check(owner[0]==0x1367d44 && owner[1]==P(owner+1) && owner[2]==owner[1]);
    }
    bool Linked(U j) {
        U p=P(entries[j]);
        Check(Word(Word(p)+4)==p && Word(Word(p+4))==p);
        return Word(p+4)!=p;
    }
    void Remove(U j) { Call(j&1 ? 0x692840 : 0x692860,{P(entries[j])}); }
};
} // namespace attackdetach

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int result=attackdetach::Run<attackdetach::Original>(argc>1 ? std::atoi(argv[1]) : 384);
    weaponvm::Finish();
    return result;
}
