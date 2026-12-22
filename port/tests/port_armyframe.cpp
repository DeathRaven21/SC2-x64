#include "armyframe_fixture.h"
#include <iterator>
#include <optional>
#include "../src/moho/SimFrame.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/UserResearch.h"

namespace armyframe {
using namespace Moho;
struct Side final : SimArmy {
    CEconomy economy;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CEconomy* GetEconomy() override { return &economy; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    Sim sim;
    Side army;
    UserArmyContext context{0};
    std::optional<UserArmy> active;
    UserArmy other;
    EntityDB entities;
    CCommandDB commands{&sim};
    CResearchCmdDB research{&sim};
    SimFramePublisher frames{sim};
    Native() {
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        sim.mEntities=&entities;
        sim.mArmies={&army};
    }
    ~Native() {
        ScopedWeakPtr<UserArmy> first(&*active),second(&*active);
        active.reset();
        Check(!first.Get() && !second.Get());
    }
    void Initialize(const Trial& q) {
        auto& c=army.mConstant;
        c.mIndex=q.i;c.mArmyName=q.name;c.mPlayerName="viewer";c.mCivilian=q.Flag(2);
        for (U j=0;j<q.Technologies();++j) {
            auto& r=army.mResearch[q.Key(j)];
            r.mName=q.Name(j);r.mLevel=q.Value(j+2);r.mFlags=q.Value(j);
        }
    }
    static void CopyDefinitions(const Trial& q,STIResearchDefinitions defs) {
        auto it=defs.end();
        while (it!=defs.begin()) Show((--it)->first);
        if (!defs.empty()) {
            std::advance(it,q.i%defs.size());
            auto next=defs.erase(it);
            Show(next==defs.end()?~0u:next->first);
        }
        if (defs.size()>1) {
            auto last=std::prev(defs.end());
            auto next=defs.erase(defs.begin(),last);
            Check(next==last);
        }
        for (auto& [id,v]:defs) { Show(id);Text(v.mName.c_str());Show(v.mFlags); }
        Show(U(defs.size()));
        defs.clear();
    }
    static void CopyResearch(const Trial& q,const UserArmy& player) {
        auto copy=player.mResearch;
        auto it=copy.end();
        while (it!=copy.begin()) {
            auto& [id,t]=*--it;
            Show(id);
            auto state=t;
            Text(state.name.c_str());
            Show(U(state.costs.size()));
            for (auto value:state.costs) Show(value);
        }
        if (copy.size()>1) {
            const auto last=std::prev(copy.end());
            auto next=copy.erase(copy.begin(),last);
            Check(next==last);
        }
        if (!copy.empty() && (q.i&1)) copy.erase(copy.begin(),copy.end());
        Show(U(copy.size()));
        for (const auto& [id,t]:copy) Show(id);
    }
    void Start(const Trial& q,const SimFrame& frame) {
        auto& c=frame.mNewArmies.at(0);
        Show(c.mIndex);Text(c.mArmyName.c_str());Text(c.mPlayerName.c_str());Show(c.mCivilian);
        auto& defs=frame.mResearchDefinitions.at(0);
        Show(U(defs.size()));
        for (auto& [id,v]:defs) { Show(id);Text(v.mName.c_str());Show(v.mFlags); }
        CopyDefinitions(q,defs);
        auto& player=active.emplace(context,c);
        Check(player.Player()==&context && player.mConstant.mIndex==c.mIndex);
        Check(player.mConstant.mArmyName==c.mArmyName && player.mConstant.mPlayerName==c.mPlayerName);
        Check(!player.mResearchSpent && player.mResearch.empty() && player.GetQuickSelect().empty());
        Check(player.mResearchQueue.Commands().empty());
        player.InitializeResearch(defs);
        player.mResearchSpent=q.Value(50);
        for (U j=0;j<q.Technologies();++j) {
            auto& t=player.mResearch.at(q.Key(j));
            t.count=q.Budget(j);
            for (U k=0;k<t.count;++k) t.costs.push_back(q.Value(11*j+k));
        }
        player.InitializeResearch(defs);
        CopyResearch(q,player);
    }
    void Tick(const Trial& q,U step) {
        auto& v=army.mVariable;
        Trial spec(q.i+step);
        auto& ec=army.economy;
        spec.Economy(&ec.mTotals);
        ec.mSharing=spec.Flag(3);
        v.mFaction=int(spec.Value(13));
        v.mPersonality=spec.name;
        v.mPoint164.x=spec.Number(30);
        if (spec.Signals()) std::memcpy(&v.mPoint164.x,&Trial::signal,4);
        v.mValues17C[3]=spec.Number(31);
        v.mCategories[0].mSet.Add(spec.Value(22)%392);
        v.mSets[1].Add(spec.Value(23)%235);
        for (U j=0;j<=q.Technologies();++j)
            army.mResearchSync[q.Key(j)]={spec.Value(j),q.Level(j,step)};
        auto frame=frames.Publish();
        if (!step) Start(q,frame);
        else Check(frame.mNewArmies.empty() && frame.mResearchDefinitions.empty());
        auto& out=frame.mUpdates.mArmies.at(0);
        Economy(&v.mEconomy);Show(v.mUnknown54);Economy(&out.mEconomy);Show(out.mUnknown54);
        Show(out.mFaction);Text(out.mPersonality.c_str());
        Show(Bits(out.mPoint164.x));Show(Bits(out.mValues17C[3]));
        for (auto* set:{&out.mCategories[0].mSet,&out.mSets[1]}) {
            Show(set->mFirstWord);Show(U(set->mWords.size()));
            for (auto x:set->mWords) Show(x);
        }
        auto& changes=frame.mResearchChanges[0];
        Show(U(army.mResearchSync.size()));Show(U(changes.size()));
        auto& player=*active;
        auto* focus=q.Focus(step)==0?&player:q.Focus(step)==1?&other:nullptr;
        player.ApplyResearch(changes,focus,q.Flag(step)?Changed:nullptr);
        Show(player.mResearchSpent);
        for (auto& [id,t]:player.mResearch) {
            Show(id);Text(t.name.c_str());Show(t.flags);Show(t.count);Show(t.completed);
            for (auto x:t.costs) Show(x);
        }
    }
};
} // namespace armyframe
int main(int argc,char** argv) {
    Moho::detail::CheckUserResearchSize(0x4444442);
    try { Moho::detail::CheckUserResearchSize(0x4444443); }
    catch (const std::length_error& e) {
        armyframe::Check(std::string(e.what())=="map/set<T> too long");
        return armyframe::Run<armyframe::Native>(argc,argv);
    }
    return 3;
}
