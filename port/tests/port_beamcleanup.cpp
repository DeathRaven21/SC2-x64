#include "beamcleanup_fixture.h"
#include "../src/moho/WeaponBeam.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityScript.h"
#include "../src/moho/LuaCallObserver.h"
#include "../src/moho/ScriptState.h"
#include <stdexcept>

namespace beamcleanup {
using namespace Moho;
struct Native {
    Entity entities[3];
    ScopedWeakPtr<Entity> sentinels[3];
    std::vector<BeamHit> hits;
    void Fill(Plan plan) {
        hits.reserve(plan.Capacity());
        hits.resize(plan.Count());
        for (U i=0;i<hits.size();++i) {
            auto& h=hits[i];
            auto point=[&](U k) {
                return gpg::Vector3{plan.Sample(i,k),plan.Sample(i,k+1),plan.Sample(i,k+2)};
            };
            h.kind=EImpactType(i%7);
            h.target.mType=i%3;
            h.target.mBone=int(i)-1;
            h.target.mMobile=i%2;
            h.target.mPosition=point(0);
            h.position=point(3);
            h.length=plan.Sample(i,6);
            h.segment={point(7),point(10),plan.Sample(i,13)};
            if (U id=plan.Target(i,0)) hits[i].target.mEntity.Set(&entities[id-1]);
            if (U id=plan.Target(i,1)) hits[i].entity.Set(&entities[id-1]);
        }
        for (U j=0;j<3;++j) sentinels[j].Set(&entities[j]);
    }
    void Insert(U pos,U src) {
        auto it=InsertBeamHit(hits,pos,hits[src]);
        Check(it==hits.begin()+pos);
    }
    void Trace() {
        std::printf(" C%u",U(hits.capacity()));
        for (const auto& h:hits) {
            std::printf(" %u/%u/%d/%u ",U(h.kind),U(h.target.mType),h.target.mBone,U(h.target.mMobile));
            auto point=[](gpg::Vector3 v) { PrintFloat(v.x);PrintFloat(v.y);PrintFloat(v.z); };
            point(h.target.mPosition);
            point(h.position);PrintFloat(h.length);
            point(h.segment.center);point(h.segment.direction);PrintFloat(h.segment.extent);
        }
        for (U j=0;j<3;++j) {
            U n=0;
            for (auto* v=entities[j].mWeakHead;v;v=v->mNext) {
                Check(v->mOwner==&entities[j].mWeakHead && n<80);
                if (v==&sentinels[j]) std::printf(" S");
                else {
                    U i=0;
                    while (i<hits.size() && v!=&hits[i].target.mEntity && v!=&hits[i].entity) ++i;
                    Check(i<hits.size());
                    std::printf(" %c%u",v==&hits[i].target.mEntity?'t':'e',i);
                }
                ++n;
            }
            std::printf(" %u",n);
        }
    }
    void Drop(Plan plan) {
        if (plan.i%3==1) hits.clear();
        if (plan.i%3==2) while (!hits.empty()) hits.pop_back();
        std::vector<BeamHit>{}.swap(hits);
        Check(hits.empty() && !hits.capacity());
    }
};
struct Observer final : LuaCallObserver {
    bool failed=false;
    void OnError(const char* method,const char* reason) noexcept override {
        failed=!std::strcmp(method,"OnImpact") && std::strstr(reason,"beam test failure");
    }
};
static void Errors() {
    std::vector<BeamHit> hits;
    try { hits.reserve(hits.max_size()+1);std::abort(); }
    catch (const std::length_error&) {}
    ScriptState vm;
    auto* L=vm.Get();
    CScriptObject::Register(L);
    Check(!vm.Run("beam={OnImpact=function() error('beam test failure') end}","@beamtest"));
    Entity beam;
    lua_getglobal(L,"beam");
    Check(beam.CScriptObject::Attach(LuaObject(L,-1)));
    int top=lua_gettop(L);
    auto* head=beam.mWeakHead;
    Observer observer;
    CallEntityMethod(beam,"OnImpact","Air",LuaObject{});
    Check(observer.failed && lua_gettop(L)==top && beam.mWeakHead==head);
    lua_pop(L,1);
}
} // namespace beamcleanup
int main(int argc,char** argv) {
    beamcleanup::Errors();
    return beamcleanup::Run<beamcleanup::Native>(argc,argv);
}
