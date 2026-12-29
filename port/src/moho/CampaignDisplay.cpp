#include "CampaignMenu.h"
#include "LuaTable.h"
#include "Localization.h"
#include "LuaUtility.h"
#include "UISceneMovie.h"
#include "UISceneButton.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject FieldAt(const LuaObject& table,int index) {
    if (!LuaIsTable(table)) return {};
    auto* state=table.State();
    table.Push();
    lua_rawgeti(state,-1,index);
    LuaObject result(state,-1);
    lua_pop(state,2);
    return result;
}

int Integer(const LuaObject& value) {
    if (!value.Push()) return 0;
    const int result=LuaArgument(value.State(),-1).ToInteger();
    lua_pop(value.State(),1);
    return result;
}
} // namespace

LuaObject CampaignMenu::CurrentProfile() const {
    return host.preference?ProfileAt(host.preference("profile")):LuaObject{};
}

LuaObject CampaignMenu::ProfileAt(const LuaObject& root) const {
    if (!LuaIsTable(root)) return {};
    auto profiles=LuaRawField(root,"profiles");
    return FieldAt(profiles,host.preferenceInt?host.preferenceInt("profile.current",0):0);
}

void CampaignMenu::RefreshMedals() {
    const auto campaigns=LuaRawField(CurrentProfile(),"campaign");
    const auto missions=LuaRawField(campaigns,faction.c_str());
    const auto difficulties=LuaRawField(missions,operation.c_str());
    const auto summary=LuaRawField(FieldAt(difficulties,difficulty),"ScoreSummary");
    const int high=Integer(LuaRawField(summary,"HighMedals"));
    if (!menu) return;
    for (int i=0;i<5;++i) {
        const auto name=gpg::STR_Printf("medal_%d",i+1);
        if (auto* medal=menu->Find(name.c_str())) {
            medal->style.textures[0]=i<high?"/textures/ui/common/360/hd/common/medal_gold.dds"
                                             :"/textures/ui/common/360/hd/common/medal_grey.dds";
            if (host.prepare) host.prepare(*medal);
        }
    }
}

void CampaignMenu::SetProgress(bool selected) {
    const auto key=gpg::STR_Printf("progress_%s",operation.c_str());
    auto* button=menu?menu->Find(gpg::STR_ToLower(key.c_str()).c_str()):nullptr;
    Marker(button,selected);
}

void CampaignMenu::Marker(ui::Element* button,bool selected) {
    if (!button) return;
    // 0xc2daeb passes down before over to 0xb102c0. On these markers
    // the white highlight is "_w", and the pressed state is "_o".
    const char* current="/textures/ui/common/pc/frontend/campaign/progress_at.dds";
    ui::SetButtonTextures(*button,
        selected?current:"/textures/ui/common/pc/frontend/campaign/progress_unlocked_u.dds",
        selected?current:"/textures/ui/common/pc/frontend/campaign/progress_unlocked_o.dds",
        selected?current:"/textures/ui/common/pc/frontend/campaign/progress_unlocked_w.dds",
        selected?current:"/textures/ui/common/pc/frontend/campaign/progress_locked.dds",
        {},host.refresh);
    if (host.prepare) host.prepare(*button);
}

void CampaignMenu::ShowDifficulty() {
    const char* name=host.controller?"label_x_context":"label_difficulty";
    if (auto* label=menu?menu->Find(name):nullptr) {
        const auto lookup=[&](const char* key) {
            return host.tooltip?host.tooltip("difficulty",key):std::string(key);
        };
        std::string value;
        switch (difficulty) {
        case 1:value=lookup("easy");break;
        case 2:value=lookup("medium");break;
        case 3:value=lookup("hard");break;
        }
        label->style.text=lookup("difficulty_title")+value;
    }
    RefreshMedals();
}

void CampaignMenu::SelectOperation(int requested) {
    if (host.selectOperation) { host.selectOperation(requested);return; }
    SetProgress(false);
    if (requested>LastOperation() && faction!="Tutorial") return;

    auto* title=menu?menu->Find("t_op_title"):nullptr;
    auto* body=menu?menu->Find("t_op_text"):nullptr;
    auto* node=menu?menu->Find("op_movie"):nullptr;
    const auto movie=LuaRawField(Field(faction.c_str(),host.controller),"movie");
    const bool hasMovie=movie.State() && !LuaIsNil(movie);
    if (node) node->SetVisible(hasMovie);
    if (auto* preview=host.preview;preview && node==&preview->node) {
        if (!hasMovie) preview->Stop();
        else {
            const auto path=Text(movie);
            if (!preview->playing || preview->path!=path) {
                preview->Open(path.c_str(),false,true);
                preview->Play();
            }
        }
    }

    auto sequence=LuaImportedField(host.lua,"/lua/ui/campaign/campaignmanager.lua","campaignSequence");
    auto missions=LuaRawField(sequence,faction.c_str());
    auto id=FieldAt(missions,int(unsigned(requested)+1u));
    if (id.State() && !LuaIsNil(id)) {
        operation=Text(id);
        const auto path=gpg::STR_Printf("/maps/%s/%s_OpStrings.lua",operation.c_str(),operation.c_str());
        auto result=LuaImport(host.lua,path.c_str());
        if (result.Push()) {
            LuaObject strings(host.lua,-1);
            lua_pop(host.lua,1);
            if (!LuaIsNil(strings)) {
                auto name=LOC(host.lua,Text(LuaRawField(strings,"OPERATION_NAME")).c_str());
                if (host.controller) name=Text(LuaRawField(strings,"OPERATION_NUMBER"))+name;
                if (title) title->style.text=name;
                auto description=LOC(host.lua,Text(LuaRawField(strings,"OPERATION_DESC")).c_str());
                if (body) body->style.text=description;
            }
        }
    }
    RefreshMedals();
    index=requested;
    SetProgress(true);
}
} // namespace Moho