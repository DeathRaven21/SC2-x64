#include "ai_brain_lua.h"
#include "armyresearch_fixture.h"
#include <windows.h>
#include <iterator>

namespace armyresearch {
using namespace Moho;

struct Native {
    struct Catalog : aibrain64::Catalog {
        EntityCategory ParseCategory(const char* name) override {
            EntityCategory out;
            out.mHelper.mRules=this;
            out.mSet.Add(Ordinal(name));
            return out;
        }
    } rules;
    ScriptState vm;
    Sim sim;
    CAiBrain brain;
    aibrain64::Army army{brain,&sim};
    ResearchChanges changes;

    Native() {
        ResearchDef blank;
        Verify(!blank.mLevel && !blank.mFlags && blank.mModifiers.empty() && blank.mName.empty());
        sim.mLua=vm.Get();
        sim.mRules=&rules;
        lua_settop(vm.Get(),0);
        aibrain64::Run(vm,init);
    }
    void Data(FILE* fp) {
        std::string path,kind;
        Verify(bpdata::Read(fp,vm.Get(),path,kind) && kind=="ResearchDefinitions");
        lua_setglobal(vm.Get(),"definitions");
    }
    void Load() {
        Verify(&army.GetResearchDefinitions()==&army.mResearch);
        army.LoadResearchDefinitions();
        Verify(!lua_gettop(vm.Get()));
    }
    U Count() const { return U(army.mResearch.size()); }
    void Sample(int i) { aibrain64::Run(vm,"sample("+std::to_string(i)+")"); }
    void Update(U id,U mask,bool enable,U value) {
        army.SetResearchFlag(id,mask,enable,value);
        Show(army.ResearchFlag(id,mask));
        Show(army.ResearchFlag(id,mask|2));
    }
    void Swap() {
        army.SwapResearchChanges(changes);
        Show(U(changes.size()));
        for (const auto& [id,value]:changes) {
            Show(id);Show(value.mWord0);Show(value.mWord4);
        }
    }
    void Describe() {
        Verify(!army.FindResearch(~0u));
        for (const auto& [key,def]:army.mResearch) {
            Verify(army.FindResearch(key)==&def);
            Show(key);std::printf("%s ",def.mName.c_str());Show(def.mLevel);Show(def.mFlags);
            Show(army.HasResearchedTechnology(def.mName));
            Show(U(def.mModifiers.size()));
            for (const auto& [index,cats]:def.mModifiers) {
                Show(index);
                Verify(cats.mHelper.mRules==&rules);
                Show(cats.mSet.GetNext(~0u));
            }
        }
    }
    void ReleaseDefinitions() {
        auto& defs=army.mResearch;
        while (!defs.empty()) {
            auto it=defs.end();
            for (U j=0;j<=defs.size()/2;++j) --it;
            auto copy=it->second.mModifiers;
            while (!copy.empty()) {
                auto last=std::prev(copy.end());
                Show(last->first);
                auto next=copy.erase(last);
                Verify(next==copy.end());
            }
            Show(it->first);
            auto next=defs.erase(it);
            Show(next==defs.end()?~0u:next->first);
        }
    }
    void Done() {
        army.SyncResearch();
        U digest[4]{};
        sim.mSync.Final(digest);
        for (U v:digest) Show(v);
        ReleaseDefinitions();
        army.mResearchSync.clear();
        changes.clear();
    }
};
} // namespace armyresearch
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return armyresearch::Cases<armyresearch::Native>(argc>1 ? std::atoi(argv[1]):256);
}
