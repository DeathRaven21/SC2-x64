#include "../src/moho/CommandStyles.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/D3DResources.h"
#include "commandstyles_fixture.h"
extern "C" {
#include <lua.h>
}

namespace commandstyles {
using namespace Moho;
struct Native {
    ScriptState state;
    CommandStyles styles;
    static inline U keys[128]{};
    template<class T> static std::shared_ptr<T> Handle(U id) {
        return id?std::shared_ptr<T>(reinterpret_cast<T*>(keys+id),[](T*){}):nullptr;
    }
    template<class T> static U Id(const std::shared_ptr<T>& ref) {
        return ref?U(reinterpret_cast<U*>(ref.get())-keys):0;
    }
    void Read(const std::string& script) {
        Check(!state.Run(script.c_str(),"@styles"));
        CommandTextures textures{
            [](const char* name) {return Handle<ID3DTextureSheet>(Load(name,false,1));},
            [](const char* name) {return Handle<CD3DBatchTexture>(Load(name,true,1));}
        };
        auto* L=state.Get();
        int top=lua_gettop(L);
        ReadCommandStyles(styles,L,textures);
        Check(lua_gettop(L)==top);
        for (const auto& s:styles) {
            U data[15]{floats::Bits(s.aspect),floats::Bits(s.rate)};
            std::memcpy(data+2,s.lineColor.data(),12);
            std::memcpy(data+5,s.glow.data(),12);
            std::memcpy(data+8,s.nodeColor.data(),12);
            std::memcpy(data+11,s.scale.data(),12);
            data[14]=floats::Bits(s.arrowOffset);
            Record(Id(s.line),Id(s.node),Id(s.arrow),data);
        }
    }
};
static void CheckParentCycle() {
    ScriptState state;
    const char* script=R"lua(
        function import(name) return {CommandGraphParams={
            default={waypoint_scale=3},
            UNITCOMMAND_Move={inherit_from='other',waypoint_selected_scale=7},
            other={inherit_from='UNITCOMMAND_Move',orderline_anim_rate=4}
        }} end
    )lua";
    Check(!state.Run(script,"@cycles"));
    CommandStyles styles;
    ReadCommandStyles(styles,state.Get(),{});
    auto& value=styles[UNITCOMMAND_Move];
    Check(value.scale[0]==3 && value.scale[1]==7 && value.rate==4 && !lua_gettop(state.Get()));
}
} // namespace commandstyles
int main(int argc,char** argv) {
    commandstyles::CheckParentCycle();
    return commandstyles::Run<commandstyles::Native>(argc,argv);
}
