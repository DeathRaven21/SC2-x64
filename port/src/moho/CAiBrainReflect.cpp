#include "CAiBrain.h"
extern "C" {
#include <lauxlib.h>
}

namespace Moho {
namespace {
struct CAiBrainTypeInfo final : gpg::RType {
    CAiBrainTypeInfo() {                                                       // 0x62b390
        gpg::RTYPE_Register(&typeid(CAiBrain),this,".?AVCAiBrain@Moho@@");
    }
    void Init() override {                                                    // 0x62b3f0, 0x637ea0
        mSize=sizeof(CAiBrain);
        auto* base=gpg::RTYPE_Of<CScriptObject>();
        AddBase({base->GetName(),base,0});
        mVersion=2;
        Finish();
    }
    const char* GetName() const override { return "CAiBrain"; }
};
}

void CAiBrain::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static CAiBrainTypeInfo type;
}

gpg::RType* CAiBrain::GetClass() const { return gpg::RTYPE_Of<CAiBrain>(); }
gpg::RRef CAiBrain::GetDerivedObjectRef() { return {this,GetClass()}; }
CAiBrain* CAiBrain::FromRef(gpg::RRef ref) {
    return static_cast<CAiBrain*>(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<CAiBrain>()).mObj);
}

CAiBrain* CAiBrain::Require(lua_State* L,int index) {
    bool found=false;
    auto* object=CScriptObject::Find(L,index,&found);
    if (!found) luaL_error(L,"Expected a game object. (Did you call with '.' instead of ':'?)");
    if (!object) luaL_error(L,"Game object has been destroyed");
    auto* brain=FromRef(gpg::REF_MakeDynamic(object));
    if (!brain) luaL_error(L,"Incorrect type of game object.  (Did you call with '.' instead of ':'?)");
    return brain;
}
} // namespace Moho
