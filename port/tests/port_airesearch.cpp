#include "ai_brain_lua.h"
#include "airesearch_fixture.h"
#include "../src/moho/ResearchQueue.h"
#include "../src/moho/STISnapshot.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace airesearch {
using namespace aibrain64;

struct Rules : Catalog {
    RUnitBlueprint bp[3]{{"alpha",this},{"beta",this},{"gamma",this}};
    RBlueprint* AtOrdinal(int index) const override {
        Check(index>=32 && index<=34);
        return const_cast<RUnitBlueprint*>(&bp[index-32]);
    }
    EntityCategory ParseCategory(const char* name) override {
        EntityCategory out;
        out.mHelper.mRules=this;
        U mask=Categories(name);
        for (U j=0;j<3;++j) if (mask&(1u<<j)) out.mSet.Add(32+j);
        return out;
    }
};
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& msg,const std::vector<std::string>&,int) override {
        if (!msg.compare(0,23,"HasResearchedTechnology")) std::printf("[%s] ",msg.c_str());
    }
};
struct Native : Host {
    Rules catalog;
    Vm game{*this};
    Army& army=game.army;
    CResearchCmdDB db{&sim};
    CResearchQueue queue{&army};
    Unit units[6];
    Logger logger;
    Native() {
        game.Describe("HasResearched","StartResearch",true);
        game.Initialize(init);
        gpg::GetLogBuffer()->AddTarget(&logger);
        sim.mRules=&catalog;
        sim.mLua=game.L;
        sim.mResearchCommands=&db;
        army.mConstant.mIndex=1;
        army.mResearchQueue=&queue;
        army.mFirstUnitOrdinal=32;
        army.mLastUnitOrdinal=34;
        army.mUnitSets.resize(3);
        army.LoadResearchDefinitions();
        Check(army.mResearch.size()==5);
        for (U j=0;j<6;++j) {
            auto& unit=units[j];
            Check(unit.CScriptObject::Attach(Global(game.L,("u"+std::to_string(j)).c_str())));
            unit.mConstant.mEntity.value=j+1;
            unit.mConstant.mBlueprint=catalog.bp+j/2;
            catalog.bp[j/2].mBlueprintOrdinal=32+j/2;
            Check(army.mUnitSets[j/2].Insert(&unit).second);
        }
    }
    ~Native() { army.mUnitSets.clear(); }
    void Step(U i) {
        for (U j=0;j<6;++j) {
            U flags=Flags(i,j);
            units[j].mVariable.mUnknown114=bool(flags&1);
            units[j].mVariable.mUnknown115=bool(flags&2);
            units[j].mUnknown1A1=bool(flags&4);
        }
        for (auto& [key,def]:army.mResearch) {
            def.mLevel=Level(i,key);
            def.mFlags=Status(i,key);
        }
        Run(game.vm,"exercise("+std::to_string(i)+")");
        if (i%3==1) army.UnlockAllResearch();
        if (i%3==2) army.UnlockAllUnitsNoResearch();
        Run(game.vm,"finish()");
        std::printf("%s ",Result(game.vm).c_str());
        Show(U(army.stats.CachedInt(learned)->mValue.load()));
        for (auto& [key,def]:army.mResearch) {
            Show(def.mLevel);Show(def.mFlags);
        }
        Show(U(army.mResearchSync.size()));
        for (const auto& [key,value]:army.mResearchSync) {
            Show(key);Show(value.mWord0);Show(value.mWord4);
        }
        army.mResearchSync.clear();
        Show(U(queue.Commands().size()));
        for (auto& link:queue.Commands()) {
            auto* cmd=link.Get();
            Show(cmd->Id().value);Show(cmd->mConstant.mWord4);Show(cmd->mConstant.mWord8);
            Show(U(cmd->mVariable.mUnknown00));Show(cmd->Type());Show(cmd->mVariable.mWord8);
        }
        queue.Clear();
        STISnapshotVectors frame;
        db.Update(false,frame);
        U digest[4]{};
        sim.mSync.Final(digest);
        for (U v:digest) Show(v);
        Check(db.mCommands.empty());
    }
};
} // namespace airesearch

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::RESEARCH_RegisterList();
    return airesearch::Cases<airesearch::Native>(argc>1 ? std::atoi(argv[1]):256);
}
