#pragma once
#include "strategy_archive.h"
#include "../strategyteam_fixture.h"

namespace strategy32 {
namespace teams {
using strategyteam::Sample;
inline U team,armies,pick,picks,alert,alerts,member;
inline void Register() {
    VerifyHelper(0x18ea064,0x9779d0,0x9779f0,0x977a10,0x977f90,0x977a40,0x977a70);
    VerifyHelper(0x18ea0dc,0x977c20,0x977c40,0x977c60,0x9783d0,0x977c90,0x977cc0);
    for (U f:{0x10844e0,0x1084500,0x1084de0,0x1085870,0x1085890,0x10858b0,
              0x10858f0,0x1085910,0x1085950,0x1085970,0xb661b0}) Call(f);
    team=Lookup(0x156774c);
    member=Lookup(0x151cb20);
    armies=Lookup(0x1566330);
    pick=Lookup(0x156796c);
    picks=Lookup(0x15679b8);
    alert=Lookup(0x156798c);
    alerts=Lookup(0x1567a10);
    Require(team && member && armies && pick && picks && alert && alerts);
}
inline void Finish() {
    for (U f:{0x10b9240,0x10b92a0,0x10b91b0,0x10b9150,0x10b9120,0x10b90c0,0x10b9060,
              0x10b7f20,0x10b71a0,0x10b7190}) Call(f);
}
struct Point { float x,y,z; };
struct Alert { U army; Point position; U expiry; float priority,magnitude; U air; };
struct Pick { U army; std::int16_t threat; float distance,score; };
struct Team {
    Vector<U> members;
    U leader,target;
    Vector<Pick> enemies;
    Vector<Alert> warnings;
    void Fill(Sample d) {
        members.Resize(armies,d.Members());
        for (U j=0;j<d.Members();++j) members.At(armies,member,j)=d.Member(j);
        leader=d.Leader();
        target=d.Target();
        enemies.Resize(picks,d.Targets()+3);
        enemies.Resize(picks,d.Targets());
        for (U j=0;j<d.Targets();++j) enemies.At(picks,pick,j)={0,std::int16_t(j),1.f,2.f};
        warnings.Resize(alerts,d.Alerts()+4);
        warnings.Resize(alerts,d.Alerts());
        for (U j=0;j<d.Alerts();++j) warnings.At(alerts,alert,j)=d.Alert<Alert>(j);
    }
    void Check(Sample d,U transient) {
        members.CheckSize(armies,d.Members());
        for (U j=0;j<d.Members();++j) Require(members.At(armies,member,j)==d.Member(j));
        Require(leader==d.Leader() && target==d.Target());
        enemies.CheckSize(picks,transient);
        Require(Call(0x977d60,{0,enemies.Addr()})==transient);
        for (U j=0;j<transient;++j) {
            auto& p=enemies.At(picks,pick,j);
            Require(Call(0x977d70,{j,enemies.Addr()})==P(&p));
            Require(p.threat==std::int16_t(j) && p.score==2.f);
        }
        warnings.CheckSize(alerts,d.Alerts());
        Require(Call(0x9786e0,{0,warnings.Addr()})==d.Alerts());
        for (U j=0;j<d.Alerts();++j) {
            auto& p=warnings.At(alerts,alert,j);
            Require(Call(0x9786f0,{j,warnings.Addr()})==P(&p));
            d.Check(p,j);
        }
    }
};
static_assert(sizeof(Team)==0x38 && sizeof(Alert)==0x20 && sizeof(Pick)==0x10);
inline Team* Create() {
    U ref[2]{};
    Call(0x979640,{},{P(ref)});
    Require(ref[0] && ref[1]==team);
    return reinterpret_cast<Team*>(ref[0]);
}
inline void Delete(Team* p) { Call(0x9796c0,{},{P(p)}); }
} // namespace teams
} // namespace strategy32
