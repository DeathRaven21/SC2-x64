#include "../src/moho/AiReconDB.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/InstanceCounter.h"
#include "blipstore_fixture.h"
#include <optional>
#include <stdexcept>

namespace blipstore {
using namespace Moho;
struct Native {
    using Values=decltype(ReconBlip::mPerArmy);
    std::optional<Values> v[3];
    std::shared_ptr<int> refs[3]{std::make_shared<int>(),std::make_shared<int>(),std::make_shared<int>()};
    void Counter(U n) {
        InstanceCounter c{"class Moho::ReconBlip"};
        c.Update(int(n));
        c.Update(-1);
        Out(U(ReconBlip::InstanceCount()));
        c.Update(1-int(n));
    }
    void Resize(U k,U n) { v[k]->resize(n); }
    void Start(U k,U n,U room) {
        v[k].emplace();
        v[k]->reserve(room);
        Resize(k,n);
    }
    void Set(U j,Row r) {
        auto& x=v[0]->at(j);
        x.mVisible=r.visible;x.mFlags=r.flags;
        x.mMesh=reinterpret_cast<RMeshBlueprint*>(std::uintptr_t(r.mesh));
        if (r.scm) x.mScmResource={refs[0],reinterpret_cast<RScmResource*>(refs[0].get())};
        if (r.first) x.mPoses[0]={refs[1],reinterpret_cast<CAniPose*>(refs[1].get())};
        if (r.last) x.mPoses[1]={refs[2],reinterpret_cast<CAniPose*>(refs[2].get())};
        std::memcpy(&x.mHealth,&r.hp,4);
        std::memcpy(&x.mMaxHealth,&r.max,4);
        std::memcpy(&x.mBuildProgress,&r.progress,4);
        x.mDead=r.dead;
    }
    void Copy() { v[2].emplace(*v[0]); }
    void Assign(U to,U from) { *v[to]=*v[from]; }
    void Insert(U pos,U n,U src) { v[0]->insert(v[0]->begin()+pos,n,v[0]->at(src)); }
    void Show(U k) {
        Out(U(v[k]->size()));
        for (auto& r:refs) Out(U(r.use_count()));
        for (const auto& x:*v[k]) {
            Row r{x.mVisible,x.mFlags,U(std::uintptr_t(x.mMesh)),bool(x.mScmResource),
                  bool(x.mPoses[0]),bool(x.mPoses[1]),Bits(x.mHealth),Bits(x.mMaxHealth),
                  Bits(x.mBuildProgress),x.mDead};
            r.Show();
        }
    }
    void End() {
        for (auto& a:v) a.reset();
        for (auto& r:refs) Out(U(r.use_count()));
    }
    void Contacts(U i) {
        decltype(CAiReconDBImpl::mOrdered) source,target;
        if (i&1) target.reserve(18);
        target.resize((i/3)%8);
        for (U j=0;j<i%15;++j) {
            auto* token=reinterpret_cast<ReconBlip*>(std::uintptr_t((j*3+i)%11));
            source.push_back(token);
        }
        U count=U(source.size());
        if (count && i%3) {
            U at=i%(count+1),copies=1+i%3;
            if (i&4) source.reserve(count+8);
            source.insert(source.begin()+at,copies,source.back());
        }
        auto copy=source;
        for (auto* p:{&source,&copy,&target}) {
            auto& self=*p;
            *p=self;
            if (p==&target) *p=source;
            Out(U(p->size()));
            for (auto* token:*p) Out(U(std::uintptr_t(token)));
        }
        auto cap=copy.capacity();
        copy.clear();
        Check(copy.empty() && copy.capacity()==cap);
        source=copy;
        Check(source.empty());
    }
};
} // namespace blipstore

int main(int argc,char** argv) {
    decltype(Moho::ReconBlip::mPerArmy) records;
    try { records.reserve(records.max_size()+1); return 3; }
    catch (const std::length_error&) {}
    return blipstore::Run<blipstore::Native>(argc,argv);
}
