#include "sti_snapshot.h"
#include "../framevectors_fixture.h"

namespace framevectors {
using bvser32::Word;
using stats32::Text;
static U Allocate(U size) {
    if (!size) return 0;
    U p=Call(0xefe00e,{},{size});
    Check(p!=0);
    std::memset(reinterpret_cast<void*>(p),0,size);
    return p;
}
static void String(U p,const std::string& name) {
    stats32::Init(*reinterpret_cast<Text*>(p),name.c_str());
}
static U Buffer(const std::string& name) {
    U p=Allocate(U(name.size())+1);
    std::memcpy(reinterpret_cast<void*>(p),name.c_str(),name.size()+1);
    return p;
}
struct Original {
    Trial q;
    snaps::PoseOwner owner{};
    void Release(U vec,U stride,U addr,bool eax=false) {
        auto trace=[&] {
            Show((Word(vec+8)-Word(vec+4))/stride,Word(vec+4)!=0,owner.control[1]);
        };
        trace();
        Call(addr,{eax ? vec:0,0,0,0,eax ? 0:vec});
        Check(!Word(vec+4) && !Word(vec+8) && !Word(vec+12) && owner.control[1]==1);
        trace();
    }
    template<class F> void Array(U stride,U fn,F fill,bool eax=false) {
        U first=Allocate(stride*q.Capacity());
        U vec[]={0,first,first+stride*q.Size(),first+stride*q.Capacity()};
        for (U j=0;j<q.Size();++j) fill(first+stride*j,j);
        Release(P(vec),stride,fn,eax);
    }
    void Plain(U stride,U fn) {
        Array(stride,fn,[&](U p,U j){ Word(p)=q.i+j; });
    }
    void Ref(U p,U j) {
        if (!q.Shared(j)) return;
        Word(p)=P(&owner.sample);
        Word(p+4)=P(owner.control);
        ++owner.control[1];
    }
    void Events() {
        Array(16,q.Other()?0x870ea0:0x870e60,[&](U p,U j){
            Word(p)=q.i+j;
            if (j%3) Word(p+4)=Buffer(q.Name(j));
            if (j%2) Word(p+12)=Buffer(q.Name(j+1));
        });
        Plain(40,q.Other()?0x871920:0x8718f0);
        Array(12,q.Other()?0x8719b0:0x871970,[&](U p,U j){ Ref(p+4,j); });
        Plain(4,q.Other()?0x871a40:0x871a10);
        Plain(8,q.Other()?0x871ac0:0x871a90);
        Plain(12,q.Other()?0x871b40:0x871b10);
        Plain(28,q.Other()?0x871bc0:0x871b90);
    }
    void Decals() {
        U first=Allocate(0x90*q.Capacity());
        U vec[]={0,first,first+0x90*q.Size(),first+0x90*q.Capacity()};
        for (U j=0;j<q.Size();++j) {
            U p=first+0x90*j;
            Check(Call(0x8b7260,{0,0,0,0,p})==p);
            String(p+0x24,q.Name(j));
            String(p+0x40,q.Name(j+1));
            String(p+0x68,q.Name(j+2));
        }
        U n=q.Keep(),start=first+0x90*n;
        if (n<q.Size()) {
            vec[2]-=0x90;
            Call(0x871c90,{vec[2]});
        }
        Call(0x871d60,{0,vec[2]},{start});
        for (U j=0;j<q.Size();++j) {
            for (U k:{0x24u,0x40u,0x68u}) {
                auto& name=*reinterpret_cast<Text*>(first+j*0x90+k);
                if (j>=n) Check(!name.size && name.capacity==15);
                else std::printf(" %u",name.size);
            }
        }
        vec[2]=start;
        Release(P(vec),0x90,q.Other()?0x871dd0:0x871d90);
    }
    void Updates() {
        Plain(4,0x872940);
        Plain(4,0x872970);
        Plain(16,0x8729f0);
        Plain(12,0x872ae0);
        Array(sizeof(cmd32::CommandPair),0x872b70,[&](U p,U j){
            reinterpret_cast<cmd32::CommandPair*>(p)->value.Init(q.i+j);
        });
        Array(60,0x872c10,[&](U p,U j){ String(p+32,q.Name(j)); });
        Plain(4,0x872ca0);
        Array(sizeof(snaps::UnitEntry),0x872d40,[&](U p,U j){
            auto& data=reinterpret_cast<snaps::UnitEntry*>(p)->value;
            data.Init();
            snaps::Set(data.strings[0],q.Name(j));
            if (q.Shared(j)) owner.Add(data.poses[0]);
        },true);
        Array(sizeof(snaps::EntityPair),0x872dc0,[&](U p,U j){
            auto& data=reinterpret_cast<snaps::EntityPair*>(p)->value;
            data.Init();
            U ids[]{q.i,j,q.i+j};
            auto* list=data.arrays.attach;
            Call(0x611f60,{4,P(ids),0,0,0,*list},{P(list),P(ids+(q.i+j)%4)});
        },true);
        Array(48,0x872e30,[&](U p,U j){ Ref(p+20,j); });
        Plain(16,0x872ec0);
        Array(sizeof(army32::Variable),0x872f60,[&](U p,U j){
            auto& data=*reinterpret_cast<army32::Variable*>(p);
            data.Init();
            data.SetName(q.Name(j));
            data.Add(0x58,250+j);
        },true);
        U first=Allocate(0x80*q.Capacity());
        U vec[]={0,first,first+0x80*q.Size(),first+0x80*q.Capacity()};
        for (U j=0;j<q.Size();++j) {
            U p=first+0x80*j;
            Call(0x81d910,{p});
            String(p+4,q.Name(j));
            String(p+0x20,q.Name(j+1));
        }
        U end=first+0x80*q.Keep();
        Call(0x873010,{end,0,0,0,0,vec[2]});
        vec[2]=end;
        Release(P(vec),0x80,0x873090,true);
        Array(sizeof(sounds::Request),q.Other()?0x873100:0x8730c0,[&](U p,U j){
            reinterpret_cast<sounds::Request*>(p)->Init(q.i+j);
        });
    }
};
} // namespace framevectors
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Call(0x106f570);
    return framevectors::Cases<framevectors::Original>(argc,argv);
}
