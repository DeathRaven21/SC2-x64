#include "UIMapPreview.h"
#include "D3DDevice.h"
#include "MauiChildLua.h"
#include "PrimBatcher.h"

namespace Moho {
void CUIMapPreview::RegisterReflection() {
    maui_lua::RegisterChildType<CUIMapPreview>("CUIMapPreview",".?AVCUIMapPreview@Moho@@");
}
gpg::RType* CUIMapPreview::GetClass() const { return gpg::RTYPE_Of<CUIMapPreview>(); }
gpg::RRef CUIMapPreview::GetDerivedObjectRef() { return {this,GetClass()}; }
CUIMapPreview::CUIMapPreview(const LuaObject& value,CMauiControl* parent)
    : CMauiControl(value,parent,"mappreview") {
    RegisterReflection();
}
CUIMapPreview::~CUIMapPreview()=default;

bool CUIMapPreview::SetTexture(const char* path,ID3DDeviceResources* resources) {
    ClearTexture();
    if (!path || !*path) return false;
    if (!resources) resources=CD3DDevice::Get().GetResources();
    if (resources) mSheet=resources->LoadTexture(path,nullptr,true);
    return bool(mSheet);
}
bool CUIMapPreview::SetTextureFromMap(const char*) {
    // The PC method only clears the texture and tests the resulting pointer.
    ClearTexture();
    return bool(mSheet);
}

void CUIMapPreview::Draw(PrimitiveBatch& batch,unsigned) {
    if (!mSheet) return;
    float left=mLeft.Get(),top=mTop.Get(),right=mRight.Get(),bottom=mBottom.Get();
    const auto size=mSheet->GetSize();
    const float width=right-left,height=bottom-top;
    const float x=width/size.x,y=height/size.y;
    if (y>x) {
        const float margin=(height-size.y*x)*.5f;
        top+=margin;
        bottom-=margin;
    } else {
        const float margin=(width-size.x*y)*.5f;
        left+=margin;
        right-=margin;
    }
    if (auto* render=dynamic_cast<PrimBatcher*>(&batch)) render->SetSheet(mSheet);
    batch.DrawQuad({{left,top,0},~0u,{0,0}},{{right,top,0},~0u,{1,0}},
                   {{right,bottom,0},~0u,{1,1}},{{left,bottom,0},~0u,{0,1}});
}

namespace {
CUIMapPreview& Preview(lua_State* L) { return *ani_lua::Require<CUIMapPreview>(L); }
int SetTexture(lua_State* L) {                                               // 0xa50d70
    auto& preview=Preview(L);
    auto* resources=static_cast<ID3DDeviceResources*>(LuaBindingContext(L));
    lua_pushboolean(L,preview.SetTexture(LuaArgument(L,2).ToString(),resources));
    return 1;
}
int SetTextureFromMap(lua_State* L) {                                        // 0xa50ed0
    auto& preview=Preview(L);
    lua_pushboolean(L,preview.SetTextureFromMap(LuaArgument(L,2).ToString()));
    return 1;
}
int ClearTexture(lua_State* L) {                                             // 0xa51040
    Preview(L).ClearTexture();
    return 0;
}

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateMapPreview","InternalCreateMapPreview(luaobj,parent)",
                        Invoke<maui_lua::CreateChild<CUIMapPreview>>};
const LuaBinding methods[]{
    {"SetTexture","CUIMapPreview:SetTexture(texture_name)",Invoke<SetTexture>},
    {"SetTextureFromMap","CUIMapPreview:SetTextureFromMap(map_name)",Invoke<SetTextureFromMap>},
    {"ClearTexture","CUIMapPreview::ClearTexture()",Invoke<ClearTexture>},
};
} // namespace

void MAUI_RegisterMapPreviewMethods(lua_State* L,ID3DDeviceResources* resources) {
    CUIMapPreview::RegisterReflection();
    static LuaMetatableFactory factory;                                       // 0x1577ebc
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.ui_map_preview_methods",factory,"CUIMapPreview");
    CScrLuaBaseClassSpec base(groups.user,factory,MauiControlLua::Factory(),
                              "CUIMapPreview","derived from CMauiControl");
    CScrLuaBinder ctor(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& entry:methods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,entry,"CUIMapPreview",&factory,resources));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho