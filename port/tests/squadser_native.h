#pragma once
#include "squadser_fixture.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/PlatoonArchive.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"

namespace squadser {
using namespace Moho;
using namespace gpg;

struct References {
    Sim sim;
    Unit units[4];
    template<class Archive> void Bind(Archive& a) {
        auto bind=[&](auto* src) {
            if constexpr (std::is_same_v<Archive,BinaryReadArchive>) a.PreRegister(REF_Make(src));
            else a.PreRegisterOwned(REF_Make(src));
        };
        bind(&sim);
        for (auto& unit:units) bind(&unit);
    }
    void Fill(CSquad& s,const Sample& d,U k) {
        s.mSim=&sim;
        s.mClass=ESquadClass(d.Class(k));
        s.mFormationName=d.Formation(k);
        for (U j=0;j<d.Size(k);++j) {
            Entity* unit=units+j;
            s.mMembers.InsertRange(s.mMembers.end(),&unit,&unit+1);
        }
        s.mTargetPriorities.resize(d.Priorities(k));
        for (U j=0;j<d.Priorities(k);++j) s.mTargetPriorities[j].mSet.Add(d.Bit(k,j));
    }
    void Check(CSquad& s,const Sample& d,U k) {
        Require(s.mSim==&sim && U(s.Class())==d.Class(k) && s.mFormationName==d.Formation(k));
        Require(U(s.Size())==d.Size(k));
        for (U j=0;j<d.Size(k);++j) Require(s.mMembers[j]==&units[j]);
        Require(s.mTargetPriorities.size()==d.Priorities(k));
        for (U j=0;j<d.Priorities(k);++j) Require(s.mTargetPriorities[j].mSet.Contains(d.Bit(k,j)));
    }
    void Populate(CPlatoon& p,const Sample& d) {
        for (U k=0;k<d.Count();++k) {
            auto obj=std::make_unique<CSquad>();
            Fill(*obj,d,k);
            auto* squad=obj.get();
            p.mSquads.InsertRange(p.mSquads.end(),&squad,&squad+1);
            obj.release();
        }
    }
    void Verify(CPlatoon& p,const Sample& d) {
        Require(p.mSquads.size()==d.Count());
        for (U k=0;k<d.Count();++k) Check(*p.mSquads[k],d,k);
    }
};
} // namespace squadser
