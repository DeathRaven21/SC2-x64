#include "ResearchRollover.h"
#include "Localization.h"
#include "LuaTable.h"
#include "UserOrder.h"
#include "UserResearch.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
std::string Text(const LuaObject& value) {
    if (!value.Push()) return {};
    auto* L=value.State();
    auto* text=lua_tostring(L,-1);
    std::string result=text?text:"";
    lua_pop(L,1);
    return result;
}
unsigned Levels(const LuaObject& entry) {
    auto boosts=LuaRawField(entry,"BOOSTS");
    unsigned level=1;
    if (LuaIsTable(boosts) && boosts.Push()) {
        auto* L=boosts.State();
        for (;;) {
            lua_rawgeti(L,-1,int(level));
            bool end=lua_isnil(L,-1);
            lua_pop(L,1);
            if (end) break;
            ++level;
        }
        lua_pop(L,1);
    }
    return level;
}
}

void ResearchRollover::Show(Element& button) {
    auto* army=orders.player?orders.player->Army(orders.view.army):nullptr;
    if (!army) {
        hover.Clear(&button);
        return;
    }
    auto& key=button.name;
    auto id=panel.Id(key);
    auto* state=army->FindResearch(id);
    if (!state || state->name!=key) {
        hover.Clear(&button);
        return;
    }
    hover.Enter(button);
    bool pad=hover.controller;
    auto* scene=pad?hover.tree:hover.tip;
    if (!scene) return;
    auto entry=LuaRawField(definitions,key.c_str());
    if (!LuaIsTable(entry)) return;
    auto visible=[&](const char* name,bool show) {
        if (auto* control=scene->Find(name)) control->SetVisible(show);
    };
    auto label=[&](const char* name,const std::string& text) {
        if (auto* control=scene->Find(name)) {
            if (setText) setText(*control,text);
            else control->style.text=text;
        }
    };
    auto translate=[&](const LuaObject& value) {
        auto text=LOC(definitions.State(),Text(value).c_str());
        return translated?translated(std::move(text)):text;
    };
    if (pad) {
        visible("tip_bg_available",false);
        visible("tip_bg_locked",false);
        visible("tip_bg_purchased",false);
        if ((state->flags&3) || state->count) visible("tip_bg_purchased",true);
        else visible(panel.Unlocked(id)?"tip_bg_available":"tip_bg_locked",true);
    } else if (auto* bg=scene->Find("ttip_bg")) {
        auto r=button.rect;
        int w=bg->rect.x1-bg->rect.x0,h=bg->rect.y1-bg->rect.y0;
        int x=r.x0+(r.x1-r.x0)/2-w/2;
        bg->SetRect({x,r.y0-h,x+w,r.y0},true);
    }

    auto name=LuaRawField(entry,"NAME");
    auto info=LuaRawField(entry,"INFO");
    label(pad?"label_research_name":"ttip_title",LuaIsNil(name)?"INVALID":translate(name));
    label(pad?"label_tooltip":"ttip_descript",LuaIsNil(info)?"INVALID":tips.Expand(translate(info)));
    if (!pad) {
        auto affects=LuaRawField(entry,"tip_affects");
        auto type=LuaRawField(entry,"tip_type");
        label("ttip_affects",LuaIsNil(affects)?"":translate(affects));
        label("ttip_type",LuaIsNil(type)?"":"["+translate(type)+"]");
        auto usage=LuaRawField(entry,"tip_usage_cost");
        visible("g_usage_cost",!LuaIsNil(usage));
        if (!LuaIsNil(usage)) label("ttip_usage_val",std::to_string(panel.UsageCost(key)));

        visible("g_prereq",false);
        auto prerequisites=Text(LuaRawField(entry,"PREREQUISITES"));
        std::vector<std::string> terms;
        if (!prerequisites.empty()) gpg::STR_GetTokens(prerequisites.c_str(),",",&terms);
        auto word=[&](const char* id) {
            return caption?caption("research_tip",id):std::string(id);
        };
        std::string text;
        for (std::size_t i=0;i<terms.size();++i) {
            auto item=LuaRawField(definitions,terms[i].c_str());
            if (!LuaIsTable(item)) continue;
            if (i) text+=" "+word("prerequisite_or")+" ";
            text+=translate(LuaRawField(item,"NAME"));
        }
        if (!text.empty()) {
            visible("g_prereq",true);
            label("ttip_prerequisite",word(terms.size()==1?"prerequisite":"prerequisites")+" "+text);
        }
    }
    label(pad?"label_research_cost":"ttip_cost",state->count==Levels(entry)?"-":std::to_string(panel.Cost(id)));
}
} // namespace Moho::ui
