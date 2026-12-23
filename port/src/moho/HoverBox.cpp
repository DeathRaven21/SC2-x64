#include "HoverBox.h"
#include "Disk.h"
#include "HoverInfo.h"
#include "Localization.h"
#include "UISceneConsole.h"
#include "UserFrame.h"
#include "VirtualFileSystem.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
constexpr const char* alias="hover_box";

void Visible(Element* item,bool value) {
    if (item) item->SetVisible(value);
}
void Caption(Element* item,const std::string& value) {
    if (item) item->style.text=value;
}
void Fill(Element* item,float value) {
    if (item) item->style.fill=value;
}
} // namespace

void HoverBoxHost::Attach(SceneRuntime& runtime) {
    load=[&runtime](const char* name,const char* file) { return runtime.stack.Load(name,file); };
    remove=[&runtime](const char* name) { runtime.stack.Remove(name); };
    textures=&runtime.textures;
    list=[](const char* root,const char* pattern,bool recurse) {
        return DISK_GetFileSystem()->List(root,pattern,recurse);
    };
}

HoverBox::HoverBox(HoverBoxHost& owner,ObjectiveController& input,LuaObject& env)
    : host(owner),controls(input),experience(env) {
    controls.secondary=nullptr;
    controls.secondaryActive=false;
    controls.secondaryAllowed=true;
    experience={};
}

HoverBox::~HoverBox() {
    Shutdown();
    experience={};
}

bool HoverBox::Initialize() {
    if (controls.secondary || !host.load) return false;
    auto* scene=host.load(alias,alias);
    if (!scene) return false;
    loaded=true;
    Bind(*scene);
    return true;
}

void HoverBox::Attach(Scene& scene) {
    Shutdown();
    Bind(scene);
}

void HoverBox::Bind(Scene& scene) {
    controls.secondary=&scene;
    host.transitions.SetVisible(scene,false);
    if (!host.controller) {
        int index=0;
        for (auto& row:rows) {
            auto suffix="_g"+std::to_string(++index);
            auto find=[&](const std::string& key) { return scene.Find((key+suffix).c_str()); };
            row.group=find("hoverunit");
            row.health=find("health");
            row.vet=find("vet");
            row.shield=find("shield");
            row.healthBar=find("health_bar");
            row.shieldBar=find("shield_bar");
            row.vetBar=find("vet_bar");
            row.name=find("label_name");
            row.casual=find("label_casual");
            row.devName=find("label_devname");
            row.healthLabel=find("label_health");
            row.shieldLabel=find("label_shield");
            row.rank=find("label_rank");
            row.mass=find("label_mass");
            row.energy=find("label_energy");
            row.research=find("label_research");
            row.count=find("label_count");
            row.icon=find("icon");
            int level=0;
            for (auto& rank:row.ranks) rank=find("vet_rank_"+std::to_string(++level));
        }
        iconRoot="/textures/ui/common/icons/hud/pc_units";
    } else {
        pad.healthBar=scene.Find("health_bar");
        pad.icon=scene.Find("icon");
        pad.name=scene.Find("label_name");
        pad.count=scene.Find("count_g4");
        pad.countLabel=scene.Find("label_count_g4");
        pad.resource=scene.Find("resource_g2");
        pad.massLabel=scene.Find("label_mass_g2");
        pad.mass=scene.Find("mass_g2");
        pad.energyLabel=scene.Find("label_energy_g2");
        pad.energy=scene.Find("energy_g2");
        pad.research=scene.Find("research_g2");
        pad.researchLabel=scene.Find("label_research_g2");
        int level=0;
        for (auto& rank:pad.ranks) rank=scene.Find(("vet_rank_"+std::to_string(++level)).c_str());
        iconRoot="/textures/ui/common/icons/hud/units";
    }
    if (host.list && host.textures) {
        for (const auto& name:host.list((iconRoot+"/").c_str(),"*.dds",false)) {
            if (!name.empty() && name.find("_h.dds")==std::string::npos &&
                name.find("_d.dds")==std::string::npos) host.textures->Queue(name);
        }
    }
    if (!host.lua) return;
    lua_newtable(host.lua);
    LuaReference env(host.lua,-1);
    LuaObject table(host.lua,-1);
    lua_pop(host.lua,1);
    constexpr auto path="/lua/sim/Experience.lua";
    if (host.script) host.script(host.lua,path,&env);
    else DoScript(host.lua,path,&env);
    // Even a script error leaves the new environment installed.
    experience=std::move(table);
}

void HoverBox::Shutdown() {
    if (loaded && host.remove) host.remove(alias);
    loaded=false;
    controls.secondary=nullptr;
    rows={};
    pad={};
}

void HoverBox::Show(bool show) {
    if (!controls.secondary) return;
    controls.secondaryActive=show;
    host.transitions.SetVisible(*controls.secondary,
        show && !host.hidden && (!host.frames || !host.frames->UIHidden()));
}

void HoverBox::Request(bool show) {
    if (controls.secondaryAllowed && controls.secondaryActive!=show) Show(show);
}

Element* HoverBox::SetDesktop(const HoverInfo& data) {
    if (data.group<=0 || data.group>int(rows.size())) return nullptr;
    auto& row=rows[data.group-1];
    for (auto& item:rows) Visible(item.group,&item==&row);
    Visible(row.health,data.health);
    Visible(row.shield,data.shield);
    Visible(row.vet,data.veterancy);
    Visible(row.devName,false);
    for (unsigned i=0;i<row.ranks.size();++i) Visible(row.ranks[i],i<data.rank);
    Caption(row.name,LOC_Fallback(data.title));
    Caption(row.casual,LOC_Fallback(data.description));
    Caption(row.healthLabel,data.healthText);
    Caption(row.shieldLabel,data.shieldText);
    Caption(row.rank,data.rankText);
    Caption(row.mass,data.mass);
    Caption(row.energy,data.energy);
    Caption(row.research,data.research);
    Caption(row.count,data.count);
    Fill(row.healthBar,data.healthFill);
    Fill(row.shieldBar,data.shieldFill);
    Fill(row.vetBar,data.rankFill);
    return row.icon;
}

} // namespace Moho::ui
