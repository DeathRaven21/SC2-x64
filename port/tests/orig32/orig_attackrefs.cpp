#include "attacker_tasks.h"
#include "pointer_slot.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../attackrefs_fixture.h"

namespace attackrefs {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
struct Task {
    U data[0x34/4]{};
    Task() { Check(Call(0x696640,{},{P(data)})==P(data)); }
    ~Task() { Call(0x696780,{},{P(data)}); }
};
struct List {
    U unused=0,first=0,last=0,limit=0;
    U Count() const { return (last-first)/4; }
    void Resize(U id,U n) {
        Call(Slot(id+0x64,2),{0,id+0x64},{P(this),n});
        Check(Count()==n && Call(Slot(id+0x64,1),{0,id+0x64},{P(this)})==n);
    }
    U& At(U id,U ptr,U j) {
        U ref[2]{};
        Call(Slot(id+0x64,0),{0,id+0x64},{P(ref),P(this),j});
        Check(ref[0]==first+4*j && ref[1]==ptr);
        return Word(ref[0]);
    }
};

static U type[2],ptr[2],list[2];
struct Original {
    weaponunit32::Weapon guns[3];
    Task jobs[3];
    List refs[2];
    ~Original() {
        for (U k:{0u,1u}) {
            Call(k?0x699e80:0x699d40,{},{P(refs+k)});
            Check(!refs[k].Count());
            Call(k?0x699d90:0x699c40,{0,0,0,0,P(refs+k)});
            Check(!refs[k].first && !refs[k].last && !refs[k].limit);
        }
    }
    static void Init() {
        scripttask32::Setup();
        unit32::RegisterUnits(false,false);
        Call(0x107c620);
        attacker32::RegisterTypes();
        attacker32::RegisterTasks();
        Call(0x106fd60);Call(0x106fd80);Call(0xb661b0);
        Original d;
        for (U k:{0u,1u}) {
            type[k]=Lookup(k?0x1545e8c:0x1545264);
            ptr[k]=Call(k?0x69af90:0x69af10);
            Check(ptr[k]==bptest::Describe(k?0x1545ed4:0x1545eb4,4));
            list[k]=bptest::Describe(k?0x1545fc8:0x1545f70,16);
            Check(Word(list[k]+28)==(k?0x69a720:0x69a5c0));
            Check(Word(list[k]+20)==(k?0x69a870:0x69a6c0));
            if (k) bptest::TestPointerSlot(ptr[k],type[k],d.jobs,0x69c8d0,0x69c8e0,0x69f440);
            else bptest::TestPointerSlot(ptr[k],type[k],d.guns,0x69c8a0,0x69c8b0,0x69f410);
            bptest::ReleaseType(ptr[k]);bptest::ReleaseType(list[k]);
        }
    }
    static void Finish() {
        for (U f:{0x10a7300,0x10a7330,0x10a7480,0x10a74b0,0x10a73c0,0x10a7420,
                  0x10a74e0,0x10a7540}) Call(f);
        attacker32::ReleaseTasks();
        attacker32::ReleaseTypes();
        scripttask32::Finish();
    }
    U Value(U k,U n) { return n ? (k ? P(jobs+n-1):guns[n-1].Obj()):0; }
    void Visit(U n,bool fill) {
        for (U k:{0u,1u}) {
            auto& v=refs[k];
            auto id=list[k];
            if (fill) {
                v.Resize(id,7);
                v.Resize(id,2);
                v.At(id,ptr[k],1)=Value(k,2);
                v.Resize(id,4);
                Check(v.At(id,ptr[k],1)==Value(k,2) && !v.At(id,ptr[k],2));
                v.Resize(id,Count(n,k));
            }
            Check(v.Count()==Count(n,k));
            for (U i=0;i<v.Count();++i) {
                U expected=Value(k,Pick(n,k,i));
                auto& slot=v.At(id,ptr[k],i);
                if (fill) slot=expected;
                Check(slot==expected);
                if (!k) {
                    U ref[2]{};
                    Check(Call(0x69da10,{slot,0,0,0,P(ref)})==P(ref));
                    Check(ref[0]==slot && ref[1]==type[0]);
                }
            }
            if (fill) bptest::Lexical(id,P(&v));
        }
    }
    template<class Archive> void Bind(Archive& a,bool read) {
        for (U k:{0u,1u}) for (U j=1;j<=3;++j) cmdlist32::Bind(a,read,Value(k,j),type[k]);
    }
    void Save(FILE* f,U n) {
        Visit(n,true);
        bvser32::Writer a(f);Bind(a,false);
        for (U k:{0u,1u}) a.Write(list[k],&refs[k]);
        U owner[2]{},p=Value(1,n%4);
        Check(Call(0x69d5d0,{P(&p),P(owner)},{P(&a)})==P(&a));
    }
    void Load(FILE* f,U n) {
        for (U k:{0u,1u}) {
            refs[k].Resize(list[k],9);
            refs[k].At(list[k],ptr[k],3)=Value(k,1);
        }
        {
            bvser32::Reader a(f);Bind(a,true);
            for (U k:{0u,1u}) a.Read(list[k],&refs[k]);
            U owner[2]{},out=~0u;
            Check(Call(0x69d5b0,{P(owner),P(&a),0,0,0,P(&out)})==P(&a));
            Check(out==Value(1,n%4));
        }
        Visit(n,false);
    }
};
} // namespace attackrefs

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cmdactionser::Cases<attackrefs::Original>(argc,argv,"attackrefs32.tmp");
}
