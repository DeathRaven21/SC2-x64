#include "ai_brain_lua.h"
#include "platoonform_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameSort.h"
#include "../src/moho/PlatoonBlueprint.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace platoonform {
using namespace aibrain64;
struct Native : Catalog {
    Trial t;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    EntityDB db;
    CPlatoon pool,dest;
    AiSkirmishBase bases[2];
    RPlatoonBlueprint bp{pattern,this};
    RUnitBlueprint targets[4]{{"a",this},{"b",this},{"c",this},{"d",this}};
    std::unique_ptr<Unit[]> units;
    std::string trace;
    gpg::Vector3 position{center.x,center.y,center.z};

    EntityCategory ParseCategory(const char* name) override {
        auto mask=t.Mask(name);
        trace+=name;
        EntityCategory result;
        for (U j=0;j<4;++j) if ((mask>>j)&1) result.mSet.Add(j+32);
        return result;
    }
    RPlatoonBlueprint* FindPlatoon(const RResId& name) override {
        trace+='['+name.mName+']';
        return t.Found() ? &bp:nullptr;
    }
    explicit Native(Trial trial) : t(trial),units(std::make_unique<Unit[]>(t.Count())) {
        sim.mEntities=&db;sim.mRules=this;
        pool.mSim=dest.mSim=&sim;pool.mArmy=dest.mArmy=&army;
        army.mPlatoons={&pool,&dest};
        bases[0].mPosition=bases[1].mPosition=position;
        bases[1].mPosition.y=-0.f;
        for (U j=0;j<t.Groups();++j)
            bp.mGlobalSquads.push_back({t.Category(j),t.Min(j),t.Max(j),t.Squad(j),t.Formation(j)});
        for (U j=0;j<4;++j) targets[j].mBlueprintOrdinal=j+32;
        for (U j=0;j<t.Count();++j) {
            auto& unit=units[j];
            unit.mArmy=&army;unit.mSim=&sim;
            unit.mConstant.mEntity.value=t.Id(j);
            unit.mConstant.mBlueprint=&targets[t.Type(j)];
            auto pos=t.Position(j);
            unit.mVariable.mTransform28.position={pos.x,pos.y,pos.z};
            unit.mVariable.mUnknown114=t.State(j)==1;
            unit.mVariable.mUnknown115=t.State(j)==2;
            unit.mUnknown1A1=t.State(j)==3;
            if (t.State(j)==4) unit.mUnitVariable.mUnknown20=1<<14;
            if (t.Base(j)<2) unit.mSkirmishBase=bases+t.Base(j);
            pool.Assign(unit,ESquadClass(t.Source(j)));
        }
    }
    ~Native() { army.mPlatoons.clear(); }
    bool CanForm() { return pool.CanForm(pattern,position,t.Radius()); }
    void Form() { pool.FormInto(dest,pattern,position,t.Radius()); }
    void Dump() {
        std::printf("%s ",trace.c_str());
        for (auto* p:{&pool,&dest}) {
            Value(U(p->mSquads.size()));
            for (auto* squad:p->mSquads) {
                Value(squad->mClass);
                std::printf("%s ",squad->mFormationName.c_str());
                for (auto* e:squad->mMembers) {
                    auto* unit=static_cast<Unit*>(e);
                    Check(unit->mPlatoon==p);
                    Value(unit->GetId().value);
                }
                std::printf("|");
            }
        }
    }
    void Insert() {
        auto v=SortInput(t);
        if (t.i%2) v.reserve(v.size()+1);
        else v.shrink_to_fit();
        auto value=NewValue(t);
        auto& input=UseExisting(t)?v[Source(t)]:value;
        v.insert(v.begin()+Offset(t),input);
        for (auto& entry:v) { Value(entry.id);Value(Bits(entry.distance)); }
    }
    void Sort() {
        auto v=SortInput(t);
        if (v.size()>1) {
            Sample value{v.back().id,v.back().distance};
            Value(value.id); Value(Bits(value.distance));
            Value(v[1].distance<value.distance);
            Value(value.distance<v[1].distance);
        }
        GameSort(v.begin(),v.end(),int(t.i%4),[](auto a,auto b){return a.distance<b.distance;});
        Sorted(v);
    }
};
}
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::AI_LUA_RegisterEnums();
    return platoonform::Cases<platoonform::Native>(argc,argv);
}
