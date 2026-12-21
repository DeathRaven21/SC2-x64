#include "ai_brain_lua.h"
#include "blueprint_types.h"
#include "platoon_fixture.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/AiAttacker.h"

namespace platoontest {
using namespace aibrain64;
struct Attacker final : IAiAttacker {
    unsigned n=0;
    mutable unsigned calls=0;
    mutable UnitWeapon weapons[3];
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { ++calls; return n; }
    UnitWeapon* WeaponAt(unsigned j) const override {
        Check(j<n);
        ++calls;
        return weapons+j;
    }
};

struct Native {
    EntityDB db;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    Catalog catalog;
    RUnitBlueprint bp[3]{{prototype,&catalog},{other,&catalog},{prototype,&catalog}};
    Unit u[count];
    Attacker attack[count];
    struct CheckLinks {
        EntityDB& db;
        ~CheckLinks() { Check(db.mEntitySets.Empty()); }
    } links{db};
    CPlatoon p[groups];

    static int Instances() { return CPlatoon::InstanceCount(); }
    static void Describe() {
        CPlatoon::RegisterReflection();
        bptest::Describe<CSquad>();
        bptest::Describe<CPlatoon>();
        CSquad empty;
        Check(!empty.Class() && !empty.mSim && empty.Link().Empty());
        CSquad values[5];
        CSquad* items[]{values,values+1,values+2,values+3,values+4};
        gpg::fastvector_n<CSquad*,8> vector;
        std::vector<CSquad*> list;
        list.reserve(8);
        for (U j=0;j<3;++j) {
            U at=j==1 ? 2:0, n=j ? 2:3;
            vector.InsertRange(vector.begin()+at,items+j,items+j+n);
            list.insert(list.begin()+at,items+j,items+j+n);
        }
        for (auto* value:vector) Print(U(value-values)+1);
        for (auto* value:list) Print(U(value-values)+1);
        Print(Instances());
    }
    U LinkCount() {
        auto* head=&db.mEntitySets;
        auto* prev=head;
        U n=0;
        for (auto* item=head->mNext;item!=head;item=item->mNext) {
            Check(item->mPrev==prev && n<256);
            prev=item;
            ++n;
        }
        Check(head->mPrev==prev);
        return n;
    }
    static void Dump(const UnitSet& set) {
        for (auto* e:set.mMembers) Print(static_cast<Unit*>(e)->GetId().value);
        std::printf(". ");
    }
    void List(U n) {
        army.mPlatoons.clear();
        for (U j=0;j<n;++j) army.mPlatoons.push_back(&p[j]);
        auto copy=army.GetPlatoons();
        Check(copy.size()==n);
        for (U j=0;j<n;++j) Check(copy[j]==&p[j]);
        Print(n);
    }
    explicit Native(U trial) {
        sim.mEntities=&db;
        for (U k=0;k<groups;++k) {
            auto& group=p[k];
            group.mSim=&sim;
            group.mArmy=&army;
            group.mUniqueName=GroupName(k);
            group.mAI=GroupAI(k);
            group.mTemplateName=GroupTemplate(k);
            bptest::CheckObject(&group,gpg::RTYPE_Of<CPlatoon>());
            Check(group.mValueF4==7 && !group.mFlag12E && !group.mController);
        }
        List(0);
        List(trial%groups);
        List(groups);
        Print(Instances());
        for (auto* text:{"land","AIR","aa","EXAMPLE TEMPLATE NAME","GUARD",longName,"other"}) {
            auto* value=army.FindPlatoon(text);
            Print(value ? unsigned(value-p)+1:0);
            Print(army.CountPlatoonsWithTemplate(text));
            Print(army.CountPlatoonsWithAI(text));
        }
        if (trial%8) p[0].AddSquad(SQUADCLASS_Unassigned,"None");
        for (U j=0;j<11;++j) p[1].AddSquad(ESquadClass(1+j%5),Formation(j));
        p[2].AddSquad(SQUADCLASS_Unassigned,Formation(trial));
        Check(!p[1].GetSquad(SQUADCLASS_Unassigned));
        Print(LinkCount());
        for (U j=0;j<3;++j) {
            bp[j].mBlueprintOrdinal=int(Ordinal(j));
            bp[j].mAI.mGuardScanRadius=Radius(trial,j);
        }
        for (U j=0;j<count;++j) {
            auto& unit=u[j];
            unit.mUnitVariable.mUnknown20=static_cast<long long>(States(trial,j));
            unit.mConstant.mEntity.value=Id(j);
            unit.mConstant.mBlueprint=bp+Type(trial,j);
            auto pos=Position(trial,j);
            unit.mVariable.mTransform28.position={pos.x,pos.y,pos.z};
            U f=Flags(trial,j);
            unit.mVariable.mUnknown114=f==1;
            unit.mVariable.mUnknown115=f==2;
            unit.mUnknown1A1=f==3;
            auto& a=attack[j];
            a.n=Weapons(trial,j)%4;
            if (Weapons(trial,j)<4) unit.mAttacker=&a;
            for (U k=0;k<3;++k) {
                a.weapons[k].mEnabled=Enabled(trial,k+j);
                a.weapons[k].mAttributes.mMaxRadius=Max(trial,k+j);
            }
        }
        p[1].mValue104=p[1].mValue108=123;
        p[1].mValue10C=p[1].mValue110=123.f;
        p[1].Reset104();
        Check(!p[1].mValue104 && !p[1].mValue108 && !p[1].mValue10C && !p[1].mValue110);
    }
    void Assign(U owner,U kind,U j) {
        p[owner].SetFlag12E(true);
        p[owner].Assign(u[j],ESquadClass(kind));
        Check(!p[owner].mFlag12E);
    }
    void Beacons(U owner,U trial) {
        CUnitCommand cmd[count];
        CUnitCommandQueue queue[count];
        for (U j=0;j<count;++j) {
            auto mode=BeaconMode(trial,j);
            u[j].mUnitVariable.mUnknown20=mode==0?0:1u<<21;
            if (mode==1) continue;
            u[j].mCommandQueue=queue+j;
            if (mode!=2) {
                queue[j].mCommands.emplace_back(mode==3?nullptr:cmd+j);
                queue[j].mCommands.emplace_back(cmd);
            }
            if (mode!=4) cmd[j].mUnit.Set(&u[BeaconId(trial,j)]);
        }
        Dump(p[owner].GetFerryBeacons());
        for (auto& unit:u) unit.mCommandQueue=nullptr;
        for (auto& q:queue) q.mCommands.clear();
    }
    void Snapshot(U owner,U kind) {
        EntityCategory category;
        category.mSet.Add(110);
        Print(p[owner].Count("ueb001"));
        Print(p[owner].Count(category));
        auto* s=p[owner].GetSquad(ESquadClass(kind));
        for (int state:{0,13,21,32,63,64,277}) {
            if (s) Print(s->HasUnitState(state));
            for (U k=0;k<=7;++k) Print(p[owner].HasUnitState(ESquadClass(k),state));
        }
        if (!s) { std::printf("- "); return; }
        Print(s->Class());
        std::printf("%s ",s->mFormationName.c_str());
        Print(s->Size());
        Dump(*s);
        auto c=s->Position();
        Print(Point{c.x,c.y,c.z});
        Print(Bits(s->MinGuardScanRadius()));
        Print(Bits(s->MaxRange()));
        Print(Bits(s->MinRange()));
        U total=0;
        for (auto& a:attack) total+=a.calls;
        Print(total);
        for (auto& unit:u) Print(s->Contains(unit));
    }
    void Filter(int limit) {
        auto* s=p[1].GetSquad(SQUADCLASS_Attack);
        EntityCategory category;
        category.mSet.Add(32);
        category.mSet.Add(110);
        const char* text=limit%2 ? "ueb001":"zzg0123456789ABCDEF";
        Print(s->Count(text));
        Print(s->Count(category));
        UnitSet names,ordinals;
        s->Select(text,limit,names);
        s->Select(category,limit,ordinals);
        Dump(names);
        Dump(ordinals);
    }
    void Change(U trial) {
        UnitSet source;
        for (U k=0;k<4;++k) {
            Entity* member=&u[(trial+k*5)%count];
            source.mMembers.InsertRange(source.mMembers.end(),&member,&member+1);
        }
        if (trial%4==0) p[1].GetSquad(SQUADCLASS_Attack)->Remove(source);
        else if (trial%4==1) p[2].Assign(source,SQUADCLASS_Unassigned);
        else army.AssignToPlatoon(source,trial%4==2 ? longName:"missing");
        Assign(1,2,(trial+1)%count);
        Assign(1,0,(trial+2)%count);
        auto* squad=p[1].GetSquad(SQUADCLASS_Unassigned);
        Check(squad && squad->mFormationName=="None");
    }
    void CheckMembership() {
        Print(LinkCount());
        Print(U(p[1].mSquads.size()));
        for (auto& unit:u) {
            auto* value=unit.mPlatoon;
            Print(value ? unsigned(value-p)+1:0);
        }
    }
    void Transfer() {
        p[1].TransferTo(p[0]);
        p[2].TransferTo(p[0]);
    }
};
} // namespace platoontest

int main(int argc,char** argv) {
    return platoontest::Run<platoontest::Native>(argc,argv);
}
