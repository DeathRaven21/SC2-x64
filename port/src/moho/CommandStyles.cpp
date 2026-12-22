#include "CommandStyles.h"
#include "BatchCache.h"
#include "D3DResources.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "ScriptColor.h"
#include <set>
#include <vector>
extern "C" {
#include <lua.h>
}

namespace Moho {
CommandTextures CommandTextures::From(ID3DDeviceResources& device,BatchTextureCache& cache) {
    return {[&device](const char* name) { return device.LoadTexture(name,nullptr,true); },
            [&cache](const char* name) { return cache.File(name,1); }};
}

namespace {
struct Reader {
    lua_State* L;
    const CommandTextures& textures;
    LuaObject table;

    std::string String(const LuaObject& value) const {
        if (!value.Push()) return {};
        auto* text=lua_tostring(L,-1);
        std::string result=text?text:"";
        lua_pop(L,1);
        return result;
    }
    void Apply(WaypointStyle& s,std::string name) const {                       // 0xa24b80
        // Apply parents first. Walk iteratively so a cyclic mod table cannot
        // exhaust the native stack.
        std::set<std::string> active;
        std::vector<LuaObject> chain;
        while (active.insert(name).second) {
            auto row=LuaRawField(table,name.c_str());
            if (!LuaIsTable(row)) break;
            chain.push_back(row);
            auto parent=LuaRawField(row,"inherit_from");
            if (LuaIsNil(parent)) break;
            name=String(parent);
        }
        for (auto it=chain.rbegin();it!=chain.rend();++it) Read(s,*it);
    }
    void Read(WaypointStyle& s,const LuaObject& row) const {
        auto number=[&](const char* key,float& dst) {
            auto value=LuaRawField(row,key);
            if (LuaIsNil(value) || !value.Push()) return;
            dst=float(lua_tonumber(L,-1));
            lua_pop(L,1);
        };
        auto color=[&](const char* key,unsigned& dst) {
            auto value=LuaRawField(row,key);
            if (!LuaIsNil(value)) dst=SCR_Color(value);
        };
        auto line=LuaRawField(row,"orderline_texture");
        if (!LuaIsNil(line) && textures.line) s.line=textures.line(String(line).c_str());
        number("orderline_uv_aspect_ratio",s.aspect);
        number("orderline_anim_rate",s.rate);
        color("orderline_color",s.lineColor[0]);
        color("orderline_selected_color",s.lineColor[1]);
        color("orderline_highlight_color",s.lineColor[2]);
        number("orderline_glow",s.glow[0]);
        number("orderline_selected_glow",s.glow[1]);
        number("orderline_highlight_glow",s.glow[2]);
        auto node=LuaRawField(row,"waypoint_texture");
        if (!LuaIsNil(node) && textures.icon) s.node=textures.icon(String(node).c_str());
        color("waypoint_color",s.nodeColor[0]);
        color("waypoint_selected_color",s.nodeColor[1]);
        color("waypoint_highlight_color",s.nodeColor[2]);
        number("waypoint_scale",s.scale[0]);
        number("waypoint_selected_scale",s.scale[1]);
        number("waypoint_highlight_scale",s.scale[2]);
        number("arrowhead_cap_offset",s.arrowOffset);
        auto arrow=LuaRawField(row,"arrowhead_texture");
        if (!LuaIsNil(arrow) && textures.icon) s.arrow=textures.icon(String(arrow).c_str());
    }
};
} // namespace

void ReadCommandStyles(CommandStyles& styles,lua_State* L,const CommandTextures& textures) {
    if (!L) return;
    auto module=LuaImport(L,"/lua/ui/game/commandgraphparams.lua");
    if (!module.Push()) return;
    LuaObject root(L,-1);
    lua_pop(L,1);
    Reader input{L,textures,LuaRawField(root,"CommandGraphParams")};
    if (!LuaIsTable(input.table)) return;
    WaypointStyle base;
    input.Apply(base,"default");
    for (unsigned i=0;i<styles.size();++i) {
        styles[i]=base;                                                         // 0xa24640
        auto* name=UnitCommandName(EUnitCommandType(i));
        input.Apply(styles[i],std::string("UNITCOMMAND_")+name);
    }
}
} // namespace Moho
