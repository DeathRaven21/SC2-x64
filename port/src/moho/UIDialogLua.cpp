#include "UIDialogLua.h"
#include "UIDialog.h"
#include "Localization.h"
#include "AniLuaInternal.h"

namespace Moho {
std::function<void()> UIDialogLua::Response(const std::string& name) const {
    if (name=="ExitGame") return exitGame;
    if (name=="RestartGame") return restartGame;
    if (name=="CampaignSummary") return campaignSummary;
    return {};
}

namespace {
int ShowDialog(lua_State* L) {                                                 // 0xc88cd0
    auto& context=*static_cast<UIDialogLua*>(LuaBindingContext(L));
    DialogRequest request;
    request.tutorial=LuaArgument(L,8).ToBoolean();
    request.pause=true;
    // LOC can be a Lua function with side effects. The last caption is
    // translated first and the dialog body is translated last.
    std::array<std::string,3> captions;
    for (int i=2;i>=0;--i) {
        const char* name=LuaArgument(L,3+2*i).ToString();
        if (name) request.callbacks[i]=context.Response(name);
        captions[i]=LOC(L,LuaArgument(L,2+2*i).ToString());
        request.labels[i]=captions[i].c_str();
    }
    const auto text=LOC(L,LuaArgument(L,1).ToString());
    request.text=text.c_str();
    context.dialog.Show(request);
    // No explicit push. The original returns the top argument.
    return 1;
}

int ShowMessage(lua_State* L) {                                               // 0xc89010, 0xc89080
    auto& context=*static_cast<UIDialogLua*>(LuaBindingContext(L));
    const auto text=LOC(L,LuaArgument(L,1).ToString());
    DialogRequest request;
    request.text=text.c_str();
    request.waiting=request.pause=true;
    context.dialog.Show(request);
    return 1;
}

int HideDialog(lua_State* L) {                                                // 0xc89150, 0xc891c0
    static_cast<UIDialogLua*>(LuaBindingContext(L))->dialog.SetVisible(false);
    return 1;
}

const LuaBinding message{"UIShowDialogMsg","UIShowDialogMsg - Allows you to pop-up a dialog from lua.",
                         ani_lua::Invoke<ShowMessage>};
const LuaBinding hide{"UIHideDialog","UIHideDialog - Allows you to pop-up a dialog from lua.",
                      ani_lua::Invoke<HideDialog>};
} // namespace

const LuaBinding UIDialogLua::binding{                                         // 0xc88c60, 0xc88c70
    "UIShowDialog","UIShowDialog - Allows you to pop-up a dialog from lua.",ani_lua::Invoke<ShowDialog>
};

UIDialogBindings::UIDialogBindings(LuaInitGroups& groups,UIDialogLua& context)
    : mShow(groups.user,UIDialogLua::binding,"<global>",nullptr,&context),
      mMessage(groups.user,message,"<global>",nullptr,&context),
      mHide(groups.user,hide,"<global>",nullptr,&context) {}

void UIDialogLua::Register(lua_State* L) {
    for (auto* form:{&binding,&message,&hide}) RegisterLuaBindings(L,form,1,this);
}
} // namespace Moho
