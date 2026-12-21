#pragma once
#include "brainlists_fixture.h"
#include "squadser_native.h"
#include "rootplan_native.h"
#include "../src/moho/AiBrainCollections.h"
#include "../src/moho/BuildReserve.h"
#include "../src/moho/CoordsReflect.h"

namespace brainlists {
using namespace Moho;
using namespace gpg;
using Points=std::vector<SPointVector>;

struct References {
    squadser::References refs;
    rootplan::Context context;
    template<class Archive> void Bind(Archive& a) {
        refs.Bind(a);
        for (auto& command:context.commands) rootplan::Context::Bind(a,&command);
    }
    Moho::Unit* Unit(U k) { return k<4 ? refs.units+k:nullptr; }
    SBuildReserveInfo Site(const Sample& d,U k) {
        SBuildReserveInfo info;
        info.mUnit.Set(Unit(d.Unit(k)));
        info.mCommand.Set(context.Command(d.Command(k)));
        return info;
    }
    void Fill(Points& list,BuildReserveMap& map,const Sample& d) {
        auto* indexed=RTYPE_Of<Points>()->IsIndexed();
        indexed->SetCount(&list,d.Points()+3);
        indexed->SetCount(&list,d.Points());
        for (U k=0;k<d.Points();++k) {
            auto ref=indexed->SubscriptIndex(&list,int(k));
            Require(ref.mObj==&list[k] && ref.mType==RTYPE_Of<SPointVector>());
            list[k]={{d.Axis(k,0),d.Axis(k,1),d.Axis(k,2)},{d.Axis(k,3),d.Axis(k,4),d.Axis(k,5)}};
        }
        for (U k=d.Sites();k>0;--k)
            Require(map.emplace(Vector2i{d.X(k-1),d.Y(k-1)},Site(d,k-1)).second);
    }
    void CheckPair(Vector2i cell,const SBuildReserveInfo& site,const Sample& d,U k) {
        Require(cell.x==d.X(k) && cell.y==d.Y(k));
        Require(site.mUnit.Get()==Unit(d.Unit(k)));
        Require(site.mCommand.Get()==context.Command(d.Command(k)));
    }
    void Verify(Points& list,BuildReserveMap& map,const Sample& d) {
        auto* indexed=RTYPE_Of<Points>()->IsIndexed();
        Require(indexed->GetCount(&list)==int(d.Points()));
        for (U k=0;k<d.Points();++k) {
            auto ref=indexed->SubscriptIndex(&list,int(k));
            auto& v=*static_cast<SPointVector*>(ref.mObj);
            Require(v.position.x==d.Axis(k,0) && v.position.y==d.Axis(k,1) && v.position.z==d.Axis(k,2));
            Require(v.velocity.x==d.Axis(k,3) && v.velocity.y==d.Axis(k,4) && v.velocity.z==d.Axis(k,5));
        }
        Require(map.size()==d.Sites());
        U k=0;
        for (auto& entry:map) CheckPair(entry.first,entry.second,d,k++);
    }
    ~References() { for (auto& u:refs.units) Require(!u.IUnit::mWeakHead && !u.Entity::mWeakHead); }
};
} // namespace brainlists