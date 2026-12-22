#include "ObjectivePanel.h"
#include "CameraList.h"
#include "HeightMap.h"
#include "STIMap.h"
#include "LuaTable.h"
#include <algorithm>
#include <cmath>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
bool Present(const ObjectiveTarget& t) {
    int type=t.value.Type();
    return type!=LUA_TNIL && type!=LUA_TNONE;
}

ObjectiveTarget* Next(Objective& item) {
    auto& targets=item.targets;
    auto current=targets.find(item.index);                                     // 0xbf40f0
    if (current==targets.end() || !Present(current->second)) item.index=-1;
    auto next=targets.end();
    for (auto it=targets.begin();it!=targets.end();++it) {
        auto& t=it->second;
        if (t.active && Present(t) && (item.index<0 || item.index<t.tag)) {
            next=it;
            break;
        }
    }
    if (next==targets.end() && targets.size()>1)
        next=std::find_if(targets.begin(),targets.end(),[](auto& p) {
            return p.second.active && Present(p.second);
        });
    if (next!=targets.end()) item.index=next->second.tag;
    return item.index<0?nullptr:&item.Target(item.index);
}

// The objective script truncates coordinates to integer before the
// camera rounds the half-cell offset and sign-extends its low 16 bits.
int Cell(const LuaArgument& arg,double margin) {
    double offset=double(arg.ToNumber())+margin;
    int value=offset>=-0x1p31 && offset<0x1p31?int(offset):0;
    float n=std::nearbyint(float(value)-.5f);
    return n>=-0x1p31f && n<0x1p31f?std::int16_t(int(n)):0;
}

int Number(const LuaObject& table,const char* name,double margin) {
    auto field=LuaRawField(table,name);
    if (!field.Push()) return 0;
    auto* L=field.State();
    int result=Cell({L,-1},margin);
    lua_pop(L,1);
    return result;
}
int Number(const LuaObject& table,int key,double margin) {
    if (!table.Push()) return 0;
    auto* L=table.State();
    int top=lua_gettop(L);
    int result=Cell(LuaArgument(L,top).RawGetI(key),margin);
    lua_settop(L,top-1);
    return result;
}
} // namespace

void ObjectivePanel::MoveTo(Objective* item) {
    if (!item || item->targets.empty()) return;
    auto& first=item->targets.begin()->second;
    if (first.type=="Invalid") return;
    if (first.type=="Research") {
        if (!hud.controller) HidePopup();
        if (host.openResearch) host.openResearch();
        return;
    }
    auto* target=Next(*item);
    if (!target || !LuaIsTable(target->value)) return;
    auto* camera=host.worldCamera;
    if (!camera && host.cameras) camera=host.cameras->Find("WorldCamera");
    if (!camera || !camera->tracking.terrain) return;
    auto heights=camera->tracking.terrain->Heights().View();
    auto sample=[&](float x,float z) { return float(heights.Sample(x,z)); };
    auto corner=[&](int x,int z) { return gpg::Vector3{x+.5f,sample(x+.5f,z+.5f),z+.5f}; };
    auto& v=target->value;
    if (target->type=="Position") {
        auto a=corner(Number(v,1,-20),Number(v,3,-20));
        auto b=corner(Number(v,1,20),Number(v,3,20));
        camera->FocusBounds({a,b},1.f);
    } else if (target->type=="Area") {
        int x0=Number(v,"x0",-20),z0=Number(v,"y0",-20);
        int x1=Number(v,"x1",20),z1=Number(v,"y1",20);
        auto a=corner(x0,z0),b=corner(x1,z1);
        float h=sample(float((x0+x1)/2),float((z0+z1)/2));
        h=std::max(h,sample(float(x0),float(z1)));
        h=std::max(h,std::max(a.y,b.y));
        a.y=b.y=std::max(h,sample(float(x1),float(z0)));
        camera->FocusBounds({a,b},1.f);
    }
}

void ObjectivePanel::MoveToSelected() {
    if (selected>=0 && selected<int(slots.size())) MoveTo(slots[selected]);
}

bool ObjectivePanel::RequestMoveTo(Element* source,int button) {
    if (button==1 && (!source || source->enabled)) MoveToSelected();
    return true;
}
} // namespace Moho::ui