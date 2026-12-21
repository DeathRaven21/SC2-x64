#include "cmdgroups_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"

namespace cmdgroups {
using namespace Moho;
static SOCellPos Pos(Cell cell) { return {cell.x,cell.z}; }
static void Position(SOCellPos p) { Show(Pack({p.x,p.z})); }

struct Agent : NavigationAgent {
    U index=0;
    void JoinGroup(const std::weak_ptr<NavigationGroup>& group) override {
        auto p=group.lock();
        Check(bool(p));Show(10+index);Show(p->mType);
        ++p->mAgentCount;
        mGroup=group;
    }
};
struct Attacker : IAiAttacker {
    UnitWeapon weapon[2];
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { return 2; }
    UnitWeapon* WeaponAt(unsigned i) const override { return const_cast<UnitWeapon*>(weapon+i); }
};
struct Native : NavigationGroupPlanner {
    Sim sim;
    Unit units[count];
    Agent nav[count];
    Attacker attack[count];
    CUnitCommandQueue queue[count];
    CUnitCommand cmd;
    HeightMap heights{width,height};
    STIMap map{heights};
    PathGrid layers[3];
    PathGrids grids;
    std::shared_ptr<NavigationGroup> groups[slots];
    U available=3;
    static void Init() {}
    explicit Native(const Data& d) {
        for (auto& group:groups) {
            group=std::make_shared<NavigationGroup>();
            group->mType=42;group->mFlags=15;group->mAgentCount=3;
        }
        for (U i=0;i<3;++i) {
            layers[i]={width,height,{-2,1},d.zones[i]};grids.regions.push_back(layers+i);
        }
        sim.mGroupPlanner=this;sim.mPathGrids=&grids;sim.mWaterChecks=d.checks;
        map.SetWater(true,d.water?1.f:-1.f);sim.mMap=&map;
        cmd.mUnits.mMembers.resize(d.n,nullptr);
        cmd.mTarget.mType=2;cmd.mTarget.mPosition={float(d.target.x),0,float(d.target.z)};
        cmd.mUnknown120=d.formed;cmd.mUnknown121=d.queued;cmd.mVariable.mType=EUnitCommandType(d.type);
        for (U i=0;i<d.n;++i) {
            auto& m=d.members[i];
            auto& a=nav[i];
            auto& u=units[i];
            u.mSim=&sim;u.mUnknown9AF=m.flag;u.mVariable.mLayer=ELayer(m.layer);
            u.mNavigationAgent=m.agent?&a:nullptr;
            a.mTag=std::uint8_t(m.tag);a.index=i;a.mCell=Pos(m.cell);
            if (m.group) a.mGroup=groups[m.group];
            if (m.queue) {
                u.mCommandQueue=&queue[i];
                for (U j=0;j<m.queue;++j) queue[i].mCommands.emplace_back(&cmd);
            }
            auto& weapons=attack[i].weapon;
            weapons[0].mFlags7C=~0u;
            weapons[1].mEnabled=m.enabled;weapons[1].mFlags7C=m.mask;
            u.mAttacker=m.attack?&attack[i]:nullptr;
            cmd.mUnits.mMembers[i]=&u;
        }
    }
    ~Native() {
        for (auto& q:queue) q.mCommands.clear();
        cmd.mUnits.mMembers.resize(0,nullptr);
    }
    std::weak_ptr<NavigationGroup> CreateGroup() override {
        Check(available<slots);
        auto& group=groups[available++];
        group->mAgentCount=0;
        return group;
    }
    void LeaveGroup(NavigationAgent& agent) override {
        auto& a=static_cast<Agent&>(agent);
        Check(a.HasGroup()); Show(20+a.index); a.mGroup.reset();
    }
    void Probe(const Data& d) {
        std::vector<Unit*> v;
        for (U size:{d.n,d.n+1,d.n+2,2u,6u,15u,0u}) {
            auto n=v.size();
            ResizeCommandParticipants(v,size);
            Check(v.size()==size);
            for (U j=0;j<size;++j) {
                if (j<n) Check(v[j]==units+j%count);
                else v[j]=units+j%count;
            }
            Show(U(v.capacity()));
        }
        for (U i=0;i<d.n;++i) {
            auto p=Pos(d.members[i].cell),q=Pos(d.target);
            const auto& grid=layers[1+(i&1)];
            Position(ClampPathCell(grid,p));
            Show(SamePathRegion(grid,p,q));Position(p);Position(q);
            Show(attack[i].HasEnabledWeapon(1u<<(i%3)));
        }
    }
    void Plan() { FormCommandGroups(units[0],cmd); }
    void Leave() { LeaveCommandGroup(units[0]); }
    void Dump() {
        std::putchar('/');Show(cmd.mUnknown120);Show(cmd.mUnknown121);Show(available);
        for (U i=1;i<available;++i) { Show(groups[i]->mType);Show(groups[i]->mFlags); }
        for (auto& a:nav) {
            auto group=a.mGroup.lock();
            U i=0;
            if (group) for (i=1;i<available && groups[i]!=group;++i) {}
            Check(i<available); Show(i);
        }
    }
};
} // namespace cmdgroups
int main(int argc,char** argv) { return cmdgroups::Run<cmdgroups::Native>(argc,argv); }
