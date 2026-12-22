#include "CampaignSummary.h"
#include "Localization.h"
#include "LuaPath.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "ObjectiveHud.h"
#include "UserOptions.h"
#include "gpg/Str.h"

namespace Moho {
void CampaignSummary::Capture() {
    auto profile=CurrentUserProfile(host.lua);
    campaign=LuaIsNil(profile)?profile:LuaRawField(profile,"campaign");
    auto skip=LuaRawField(profile,"NoNis");
    // A missing preference leaves the previous choice in place.
    if (skip.State() && !LuaIsNil(skip)) {
        noNis=skip.PushArgument().ToBoolean();
        LuaPop(skip.State(),1);
    }
    if (!host.scenario) return;
    auto name=LuaRawField(*host.scenario,"name");
    if (name.Push()) {
        const char* value=LuaArgument(name.State(),-1).ToString();
        operation=value?value:"";
        LuaPop(name.State(),1);
    } else operation.clear();
    auto level=LuaRawField(LuaRawField(*host.scenario,"Options"),"Difficulty");
    if (level.State()) {
        difficulty=level.PushArgument().ToInteger();
        LuaPop(level.State(),1);
    } else difficulty=0;
}

unsigned CampaignSummary::ObjectiveCount() const {
    if (host.objectiveCount) return host.objectiveCount();
    return host.objectives?unsigned(host.objectives->items.size()):0;
}
std::string CampaignSummary::Text(const char* key,const char* group) const {
    return host.text?host.text(group,key):std::string(key);
}

void CampaignSummary::RenderObjectives() {
    if (!scene) return;
    auto item=[&](const char* pattern,int index) {
        return scene->Find(gpg::STR_Printf(pattern,index).c_str());
    };
    for (int j=1;j<=6;++j)
        if (auto* group=item("g_obj_%d",j)) group->SetVisible(false);
    int done=0,total=0;
    if (host.objectives) for (auto& entry:host.objectives->items) {
        bool complete=entry && entry->complete=="complete";
        done+=complete;
        ++total;
        if (total<=scroll || !entry) continue;
        int index=total-scroll;
        if (auto* group=item("g_obj_%d",index)) group->SetVisible(true);
        if (auto* title=item("obj_%d_label",index)) {
            title->style.text=LOC(host.lua,entry->title.c_str());
            title->style.localize=false;
        }
        if (auto* check=item("obj_%d_check",index)) check->SetVisible(complete);
    }
    if (pad) if (auto* title=scene->Find("summ_objtitle")) {
        auto suffix=Text("objectives_postfix");
        auto prefix=Text("objectives_prefix");
        title->style.text=gpg::STR_Printf("%s%d/%d %s",prefix.c_str(),done,total,suffix.c_str());
        title->style.localize=false;
    }
}

LuaObject CampaignSummary::Field(const char* module,const char* key) const {
    auto* L=host.lua;
    if (!L) return {};
    auto object=LuaImport(L,module);
    if (!object.Push()) return {};
    auto result=LuaRawField(LuaObject(L,-1),key);
    LuaPop(L,1);
    return result;
}

bool CampaignSummary::NextOperation(std::string& next) const {
    if (host.nextOperation) return host.nextOperation(next);
    auto* L=host.lua;
    auto sequence=Field("/lua/ui/campaign/campaignmanager.lua","campaignSequence");
    if (!LuaIsTable(sequence)) return false;
    struct Route { const char* name; int count; };
    constexpr Route routes[]{{"Tutorial",2},{"UEF",6},{"Illuminate",6},{"Cybran",6}};
    bool found=false;
    for (auto route:routes) {
        auto operations=LuaRawField(sequence,route.name);
        if (!LuaIsTable(operations)) continue;
        auto progress=LuaRawField(campaign,route.name);
        for (int index=1;index<=route.count;++index) {
            auto entry=LuaRawIndex(operations,index);
            if (LuaIsNil(entry) || !entry.Push()) continue;
            auto* id=LuaArgument(L,-1).ToString();
            std::string candidate=id?id:"";
            LuaPop(L,1);
            if (found) {
                next=candidate;
                return true;
            }
            if (operation!=candidate) continue;
            // The PC computes a lowercase copy but uses the original name as
            // both the progress key and the exact operation comparison.
            auto primary=LuaRawField(LuaRawField(progress,candidate.c_str()),"allPrimary");
            if (primary.State()) {
                found=primary.PushArgument().ToBoolean();
                LuaPop(primary.State(),1);
            }
        }
    }
    return false;
}
} // namespace Moho
