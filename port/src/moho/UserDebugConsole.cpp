#include "UserDebugConsole.h"
#include "AppWindow.h"
#include "EntityBlueprint.h"
#include "Localization.h"
#include "LuaBinder.h"
#include "RotationMath.h"
#include "UserFrame.h"
#include "UserWorldInput.h"
#include "gpg/Str.h"
#include "LuaObject.h"
#include "LuaUtility.h"
#include "SimConsoleCommands.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
// The UI methods are module fields. Neither receives an implicit self.
void CallPanel(lua_State* L,const char* module,const char* method,
               const SimConsoleContext* point=nullptr) {
    const int top=lua_gettop(L);
    auto table=LuaImport(L,module);
    if (table.Push() && lua_istable(L,-1)) {
        lua_pushstring(L,method);
        lua_rawget(L,-2);
        if (point) {                                                           // 0x9cd7f0
            lua_pushnumber(L,point->pointerX);
            lua_pushnumber(L,point->pointerY);
        }
        lua_pcall(L,point?2:0,0,0);
    }
    lua_settop(L,top);
}
} // namespace

UserDebugConsole::UserDebugConsole(Console& console,SimConsoleContext& view)
    : mView(view),
      mPath(console,"PathDebug","Debug the path finder",
            [this](const ConsoleArgs&) { TogglePathDebugger(); }),
      mMenu(console,"PopupCreateUnitMenu","Popup the create unit menu.",
            [this](const ConsoleArgs&) { CreateMenu(); }),
      mCopy(console,"CopySelectedUnitsToClipboard","Copy all the selected units to the clipboard.",
            [this](const ConsoleArgs&) { CopySelection(); }),
      mPaste(console,"ExecutePasteBuffer","Execute paste buffer in clipboard.",
             [this](const ConsoleArgs&) { ExecutePaste(); }) {}

void UserDebugConsole::TogglePathDebugger() {                                 // 0x9cdd70
    if (!mView.lua) return;
    CallPanel(mView.lua,"/lua/system/debug/pathdebugger.lua",
              mPathOpen?"DestroyUI":"CreateUI");
    mPathOpen=!mPathOpen;
}

void UserDebugConsole::CreateMenu() {                                         // 0x9cd600
    if (!mView.session) {
        ConsolePrint("%s",LOC(mView.lua,"<LOC _No_session>").c_str());
        return;
    }
    if (mView.lua) CallPanel(mView.lua,"/lua/ui/dialogs/createunit.lua","CreateDialog",&mView);
}
void UserDebugConsole::CopySelection() {                                      // 0x9cd150
    if (!mView.session || !mView.windows) return;
    auto& selected=mView.selected;
    float x=0,z=0;
    for (auto it=selected.begin();it!=selected.end();) {
        if (auto* e=it->second.Get()) {
            x+=e->mPosition.x;
            z+=e->mPosition.z;
            ++it;
        } else it=selected.erase(it);
    }
    if (selected.empty()) return;
    // The origin includes non-unit entries, even though only units emit lines.
    // The reciprocal stays in the x87 register until both center
    // coordinates have been rounded to single precision (0x9cd246).
    const double scale=1.0/double(selected.size());
    x=float(double(x)*scale);
    z=float(double(z)*scale);
    std::string text;
    for (const auto& entry:selected) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit || !unit->mBlueprint) continue;
        Quaternionf q{1,0,0,0};
        if (mView.frames) {
            const auto& records=mView.frames->Entries();
            auto it=records.find(unit->mId.value);
            if (it!=records.end() && it->second.object.get()==unit)
                q=it->second.data.mTransform28.rotation;
        }
        const float angle=float(draw::Atan2(2.f*(q.w*q.y+q.z*q.x),1.f-2.f*(q.y*q.y+q.x*q.x)));
        const auto p=unit->mPosition;
        text+=gpg::STR_Printf("   CreateUnitAtMouse('%s', %d, %7.2f, %7.2f, %8.5f)\n",
            unit->mBlueprint->mBlueprintId.c_str(),int((unit->mId.value>>20)&255u),
            double(p.x-x),double(p.z-z),double(angle));
    }
    mView.windows->SetClipboardText(gpg::STR_Utf8ToWide(text.c_str()).c_str());
}

void UserDebugConsole::ExecutePaste() {                                       // 0x9cd4a0
    if (!mView.lua || !mView.windows) return;
    if (mView.session && !(mView.world && mView.world->selection.debugAllowed)) return;
    TryLuaChunk(mView.lua,mView.windows->ClipboardText().c_str());
}
} // namespace Moho
