#include "HudCommandSlots.h"
#include "HudCommandNames.h"
#include "STIUnitVariable.h"
#include "UISceneButton.h"
#include "UnitBlueprint.h"
#include <algorithm>

namespace Moho::ui {
namespace {
void SetClock(Element& clock,float value,unsigned color) {
    clock.style.fill=std::clamp(value,0.f,1.f);
    clock.style.color=color;
    clock.SetVisible(true);
}

void Movement(Element& clock,bool jump,int tick,float cooldown,float now,bool& enabled) {
    // Both timestamps are truncated to seconds before testing the end.
    // Jump adds two floats, teleport adds two integers.
    const int base=tick/10,duration=int(cooldown);
    bool running=jump ? float(base)+float(duration)>float(int(now)) :
                       int(unsigned(base)+unsigned(duration))>int(now);
    if (!running || now==0) {
        clock.SetVisible(false);
        return;
    }
    SetClock(clock,1.f-(now-float(base))/float(duration),0xffff0000u);
    enabled=false;
}

void Textures(Element& button,const std::string& order,const std::function<void(Element&)>& refresh) {
    const std::string prefix="/textures/ui/common/icons/orders/pc_";
    if (order.empty()) {
        auto empty=prefix+"empty.dds";
        SetButtonTextures(button,empty.c_str(),empty.c_str(),empty.c_str(),empty.c_str(),{},refresh);
    } else {
        auto id=prefix+order.substr(8);
        SetButtonTextures(button,(id+"_u.dds").c_str(),(id+"_w.dds").c_str(),
                         (id+"_o.dds").c_str(),(id+"_d.dds").c_str(),{},refresh);
    }
}
} // namespace

void HudCommandSlots::Update(Scene& scene,Names& names,const std::vector<Member>& selected,
                              int tick,float fraction,const SEconValue* stored,HudCommandCost& stock,
                              bool keepIcons,const std::function<void(Element&)>& refresh) {
    stock.offensive=stock.defensive={};
    const float now=(float(tick)+fraction)*.1f;
    for (unsigned i=0;i<names.size();++i) {
        auto& name=names[i];
        auto key="orders_abil_0"+std::to_string(i+1);
        auto* button=scene.Find(key.c_str());
        auto* count=scene.Find((key+"_num").c_str());
        auto* clock=scene.Find(("sb_"+key).c_str());
        if (!button || !count || !clock) continue;
        count->SetVisible(false);
        clock->SetVisible(false);
        bool enabled=true;
        int queued=0;
        const auto cap=HudCommandCap(name);
        if (!name.empty()) for (const auto& unit:selected) {
            const auto& data=unit.frame;
            auto mask=unsigned(data.mAttributes.mCommandCaps)&~0x3fu;
            if (!(mask&unsigned(cap)) || cap==RULEUCC_Dock ||
                (cap==RULEUCC_Invalid && name!="RULEUCC_Invalid")) {
                name.clear();
                break;
            }
            if (cap==RULEUCC_Teleport || cap==RULEUCC_Jump ||
                (cap==RULEUCC_Transport && unit.teleportation)) {
                if (!unit.blueprint) continue;
                auto& g=unit.blueprint->mGeneral;
                bool jump=cap==RULEUCC_Jump;
                Movement(*clock,jump,data.mUnknown04[jump?3:4],jump?g.mJumpCooldown:g.mTeleportCooldown,now,enabled);
            } else if (cap==RULEUCC_Nuke || cap==RULEUCC_EMP) {
                enabled=data.mUnknown3C[1][2]>0;
            } else {
                const bool offense=cap==RULEUCC_SiloBuildNuke || cap==RULEUCC_SiloBuildEMP;
                if (!offense && cap!=RULEUCC_SiloBuildAntiNuke && cap!=RULEUCC_SiloBuildRedirectNuke) continue;
                auto& pool=offense ? stock.offensive:stock.defensive;
                const unsigned j=offense?2:1;
                pool.current=int(unsigned(pool.current)+unsigned(data.mUnknown3C[1][j]));
                pool.capacity=int(unsigned(pool.capacity)+unsigned(data.mUnknown3C[2][j]));
                // Stock is accumulated. Only the last building supplies the label.
                queued=data.mUnknown3C[0][j];
                float progress=data.mUnknown2C[3];
                if (progress<1) SetClock(*clock,progress,offense?0xffffff00u:0xff00ff00u);
                else clock->SetVisible(false);
            }
        }
        if (!name.empty() && !selected.empty()) {
            button->userData=1;
            if (selected.size()>1) clock->SetVisible(false);
            if (enabled) enabled=HudCommandCost::Affordable(name,nullptr,selected.front().blueprint,
                                                           unsigned(selected.size()),stored);
            if (queued>0) {
                count->SetVisible(true);
                count->style.text=std::to_string(queued);
                count->style.color=0xffffffffu;
            }
            button->enabled=enabled;
            if (refresh) refresh(*button);
        }
        if (!keepIcons) Textures(*button,selected.empty()?std::string{}:name,refresh);
    }
}
} // namespace Moho
