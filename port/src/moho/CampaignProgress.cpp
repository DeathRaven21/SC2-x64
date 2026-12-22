#include "CampaignMenu.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject UserProfile(lua_State* L) {
    auto get=LuaImportedField(L,"/lua/user/prefs.lua","GetCurrentProfile");
    if (!get.Push()) return {};
    if (LuaCallback(L,0,1,"GetCurrentProfile")) {
        lua_pop(L,1);
        return {};
    }
    LuaObject profile(L,-1);
    lua_pop(L,1);
    return profile;
}

bool Passed(const LuaObject& campaign,const char* faction,const char* id) {
    auto mission=LuaRawField(LuaRawField(campaign,faction),id);
    auto primary=LuaRawField(mission,"allPrimary");
    if (!primary.Push()) return false;
    const bool passed=lua_toboolean(primary.State(),-1)!=0;
    lua_pop(primary.State(),1);
    return passed;
}
} // namespace

void CampaignMenu::Enable(ui::Element* e,bool enabled) {
    if (!e) return;
    e->enabled=enabled;
    if (host.refresh) host.refresh(*e);
}

void CampaignMenu::RefreshFactions() {
    auto campaign=LuaRawField(UserProfile(host.lua),"campaign");
    if (!selection) return;
    auto* illuminate=selection->Find("b_illuminate");
    auto* cybran=selection->Find("b_cybran");
    Enable(illuminate,unlock || Passed(campaign,"UEF","SC2_CA_U06"));
    Enable(cybran,unlock || Passed(campaign,"Illuminate","SC2_CA_I06"));
}

void CampaignMenu::RefreshProgress() {
    SetProgress(false);
    completed={"SC2_CA_TUT_01","SC2_CA_TUT_02","SC2_CA_U01"};
    auto profile=UserProfile(host.lua);
    auto campaign=LuaRawField(profile,"campaign");
    const auto last=Text(LuaRawField(profile,"LastCampaign"));
    if (menu) {
        if (last=="UEF") Check(menu->Find("campaign_uef"),true);
        else if (last=="Illuminate") Check(menu->Find("campaign_illuminate"),true);
        else if (last=="Cybran") Check(menu->Find("campaign_cybran"),true);
    }
    auto* illuminate=menu?menu->Find("campaign_illuminate"):nullptr;
    auto* cybran=menu?menu->Find("campaign_cybran"):nullptr;
    const auto open=[&](ui::Element* button,const char* first,bool allowed) {
        if (allowed) completed.emplace(first);
        if (!host.controller) {
            Enable(button,allowed);
            if (allowed) Check(button,true);
        }
    };
    open(illuminate,"SC2_CA_I01",Passed(campaign,"UEF","SC2_CA_U06"));
    open(cybran,"SC2_CA_C01",Passed(campaign,"Illuminate","SC2_CA_I06"));

    auto module=LuaImport(host.lua,"/lua/ui/campaign/campaignmanager.lua");
    if (module.Push()) {
        LuaObject manager(host.lua,-1);
        lua_pop(host.lua,1);
        auto sequence=LuaRawField(manager,"campaignSequence");
        if (LuaIsTable(sequence)) {
            for (LuaTableIterator it(sequence);it;++it) {
                const auto key=Text(it.Key());
                if (key.find("TEMP")!=std::string::npos || !LuaIsTable(it.Value())) continue;
                bool previous=false;
                for (int i=0;i<operationsPerFaction;++i) {
                    it.Value().Push();
                    lua_rawgeti(host.lua,-1,i+1);
                    LuaObject mission(host.lua,-1);
                    lua_pop(host.lua,2);
                    if (LuaIsNil(mission)) continue;
                    const auto id=Text(mission);
                    const auto name="progress_"+gpg::STR_ToLower(id.c_str());
                    auto* marker=menu?menu->Find(name.c_str()):nullptr;
                    if (!marker && !host.controller) continue;
                    const bool passed=Passed(campaign,key.c_str(),id.c_str());
                    const bool next=!passed && previous;
                    if (!host.controller) {
                        if (!next) Marker(marker,false);
                        Enable(marker,passed || next || completed.count(id));
                    }
                    if (!passed && !next) continue;
                    completed.emplace(id);
                    previous=passed;
                    if (next) SelectOperation(i);
                    if (!host.controller) {
                        if (key=="Illuminate") Enable(illuminate,true);
                        else if (key=="Cybran") Enable(cybran,true);
                    }
                }
            }
        }
    }
    SetProgress(true);
}
} // namespace Moho