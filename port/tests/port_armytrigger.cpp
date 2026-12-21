#include "ai_brain_lua.h"
#include "armytrigger_fixture.h"
#include "../src/moho/ArmyTriggers.h"

namespace armytrigger {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    CArmyStats& stats=game.army.stats;
    RUnitBlueprint bp[4]{{names[0],&rules},{names[1],&rules},{names[2],&rules},{names[3],&rules}};
    EntityCategory category;
    Native() {
        game.Describe("RemoveArmyStatsTrigger","SetArmyStatsTrigger");
        game.Describe("SetGreaterOf","GetArmyStat",true);
        game.Initialize(init);
        PutCategory(game.L,rules,"even",{7,79});
        PutCategory(game.L,rules,"odd",{33,230});
        category.mHelper.mRules=&rules;
        for (U j=0;j<4;++j) {
            bp[j].mBlueprintOrdinal=int(ordinals[j]);
            if (j%2) category.Add(bp[j]);
        }
        stats.AddTriggerCondition("absent","Index",TRIGGER_GreaterThanOrEqual,0,category);
        Check(stats.Triggers().empty());
    }
    void Execute(const std::string& s) { aibrain64::Run(game.vm,s); }
    void Prepare(float f,const char* text) {
        auto* n=stats.CachedInt("Text");
        n->SetType(STAT_TYPE_STRING);
        SetStatValue(*n,std::string(text));
        stats.Set("Rating",f);
    }
    void Add(U j,float v) { stats.AddBlueprintStat("Units_Active",bp+j,v); }
    void Query() {
        for (auto name:{"Units_Active","Absent"})
            floats::Print(stats.GetBlueprintStat(name,category));
    }
    void Snapshot() {
        for (auto& entry:stats.Triggers()) {
            auto& name=entry->mName;
            auto found=stats.FindTrigger(name.c_str());
            Check(found==entry && entry.use_count()==2);
            auto copy=found;
            Check(copy==entry && copy.use_count()==3);
            auto& v=entry->mConditions;
            std::printf("[%s %u %u",name.c_str(),U(v.size()),U(v.capacity()));
            for (auto& c:v) {
                std::printf(" %u:%08x:%u",U(c.mOperator),floats::Bits(c.mValue),c.mCategory.mHelper.mRules!=nullptr);
                if (c.mCategory.mHelper.mRules) Check(c.mCategory.mHelper.mRules==&rules);
            }
            std::printf("]");
        }
    }
    void Poll() { stats.PollTriggers(); Check(!lua_gettop(game.L)); }
    void Finish() {
        Check(stats.Triggers().empty());
        std::puts(Result(game.vm).c_str());
    }
    void Removal() {
        auto owner=std::make_unique<CAiBrain>();
        CArmyStats temp(owner.get());
        for (auto key:{"Units_Active","OtherUnits","Unrelated"}) temp.CachedInt(key);
        auto* item=temp.Find("OtherUnits");
        SetStatMode(*item,STAT_PULSE_TICK);
        temp.EnsureTrigger("watched");
        temp.AddTriggerCondition("watched","Units_Active",TRIGGER_LessThan,1,{});
        temp.Remove("Units");
        Check(!temp.Find("Units_Active") && temp.Triggers().empty());
        Check(temp.Find("OtherUnits")==item && !item->mMode);
        temp.EnsureTrigger("invalidated");
        temp.AddTriggerCondition("invalidated","Unrelated",TRIGGER_LessThan,1,{});
        temp.EnsureTrigger("after");
        temp.AddTriggerCondition("after","Unrelated",TRIGGER_LessThan,1,{});
        lua_pushlightuserdata(game.L,&owner);
        lua_pushcclosure(game.L,[](lua_State* L) {
            auto* ptr=static_cast<std::unique_ptr<CAiBrain>*>(lua_touserdata(L,lua_upvalueindex(1)));
            ptr->reset();
            return 0;
        },1);
        lua_setglobal(game.L,"release");
        Execute("calls=0 listener={OnStatsTrigger=function() calls=calls+1 release() end}");
        Check(owner->Attach(Global(game.L,"listener")));
        temp.PollTriggers();
        Check(!owner && temp.Triggers().empty());
        Execute("assert(calls==1) release=nil listener=nil");
        temp.EnsureTrigger("expired");
        temp.AddTriggerCondition("expired","Unrelated",TRIGGER_LessThan,1,{});
        temp.PollTriggers();
        Check(temp.Triggers().empty());
    }
};
} // namespace armytrigger
int main(int argc,char** argv) {
    return armytrigger::Run<armytrigger::Native>(argc,argv);
}
