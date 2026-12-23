#include "UIKeyMap.h"
#include "CommandLine.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "MauiControl.h"
#include "MauiFrameInput.h"
#include "gpg/Str.h"
#include "gpg/managed_fastvector.h"
#include <cstring>

namespace Moho {
namespace {
constexpr unsigned Shift=0x80000000,Control=0x40000000,Alt=0x20000000;
unsigned Chord(const MauiKeyEvent& e) {
    unsigned code=e.rawKeyCode;
    if (e.shift) code|=Shift;
    if (e.control) code|=Control;
    if (e.alt) code|=Alt;
    return code;
}
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};
std::string Text(const LuaObject& object) {
    if (!object.Push()) return {};
    auto* L=object.State();
    const char* value=lua_tostring(L,-1);
    std::string result=value?value:"";
    lua_pop(L,1);
    return result;
}
UIKeyMap& Keys(lua_State* L) { return *static_cast<UIKeyMap*>(LuaBindingContext(L)); }
int AddKeys(lua_State* L) { Keys(L).Add(LuaObject(L,1));return 0; }
int RemoveKeys(lua_State* L) { Keys(L).Remove(LuaObject(L,1));return 0; }
int ClearKeys(lua_State* L) { Keys(L).Clear();return 0; }
} // namespace

const LuaBinding UIKeyMap::bindings[3]={
    {"IN_AddKeyMapTable","IN_AddKeyMapTable(keyMapTable) - add a set of key mappings",AddKeys},
    {"IN_RemoveKeyMapTable","IN_RemoveKeyMapTable(keyMapTable) - removes the keys from the key map",RemoveKeys},
    {"IN_ClearKeyMap","IN_ClearKeyMap() - clears all key mappings",ClearKeys}
};

UIKeyMapBindings::UIKeyMapBindings(LuaInitGroups& groups,UIKeyMap& keys)
    : mAdd(groups.user,UIKeyMap::bindings[0],"<global>",nullptr,&keys),
      mRemove(groups.user,UIKeyMap::bindings[1],"<global>",nullptr,&keys),
      mClear(groups.user,UIKeyMap::bindings[2],"<global>",nullptr,&keys) {}

void UIKeyMap::Register(lua_State* L) { RegisterLuaBindings(L,bindings,3,this); }

UIKeyMap::UIKeyMap(Console& registry)
    : mConsole(registry),
      mBind(registry,"IN_BindKey","Specify a key combo and a console command, binds console command to key",
            [this](const ConsoleArgs& args){BindKey(args);}),
      mDumpBindings(registry,"IN_DumpKeyBindings","Shows all the key bindings",
            [this](const ConsoleArgs&){DumpBindings();}),
      mSetName(registry,"IN_SetKeyName","Set a key name to map to a key code",
            [this](const ConsoleArgs& args){SetKeyName(args);}),
      mDumpNames(registry,"IN_DumpKeyNames","Shows all the key names",
            [this](const ConsoleArgs&){DumpNames();}) {}

bool UIKeyMap::Initialize(lua_State* L) {
    for (unsigned i=0;i<mNames.size();++i) mNames[i]=gpg::STR_Printf("Unknown%02X",i);
    Load(L);
    return true;
}

void UIKeyMap::Load(lua_State* L) {
    if (!L) return;
    RestoreTop stack{L};
    auto names=LuaImport(L,"/lua/keymap/keyNames.lua");
    if (!names.Push() || !lua_istable(L,-1)) return;
    SetNames(LuaRawField(LuaObject(L,-1),"keyNames"));
    auto mapper=LuaImport(L,"/lua/keymap/keymapper.lua");
    if (!mapper.Push() || !lua_istable(L,-1)) return;
    auto get=LuaRawField(LuaObject(L,-1),"GetKeyMappings");
    if (get.Push() && !LuaCallback(L,0,1,"GetKeyMappings")) Add(LuaObject(L,-1));
}

void UIKeyMap::SetNames(const LuaObject& table) {
    if (!LuaIsTable(table)) return;
    for (LuaTableIterator it(table);it;++it) {
        unsigned code=gpg::STR_Xtoi(Text(it.Key()).c_str());
        if (code<mNames.size()) mNames[code]=Text(it.Value());
    }
}

void UIKeyMap::Add(const LuaObject& table) {
    if (!LuaIsTable(table)) return;
    for (LuaTableIterator it(table);it;++it) {
        unsigned code=Parse(Text(it.Key()));
        mActions[code]=Text(LuaRawField(it.Value(),"action"));
        // A later bind with a false or absent flag leaves an existing repeat entry intact.
        auto repeat=LuaRawField(it.Value(),"keyRepeat");
        if (!LuaIsNil(repeat) && repeat.Push()) {
            if (lua_toboolean(repeat.State(),-1)) mRepeat[code]=true;
            lua_pop(repeat.State(),1);
        }
    }
}

void UIKeyMap::Remove(const LuaObject& table) {
    if (!LuaIsTable(table)) return;
    for (LuaTableIterator it(table);it;++it) {
        unsigned code=Parse(Text(it.Key()));
        mActions.erase(code);
        mRepeat.erase(code);
    }
}

void UIKeyMap::Clear() {
    mActions.clear();
    mRepeat.clear();
}

void UIKeyMap::SetName(unsigned code,const std::string& name) {
    if (code<mNames.size()) mNames[code]=name;
}
std::string UIKeyMap::Name(unsigned code) const {
    return code<mNames.size()?mNames[code]:std::string{};
}
unsigned UIKeyMap::Find(const std::string& name) const {
    for (unsigned i=0;i<mNames.size();++i)
        if (!_stricmp(name.c_str(),mNames[i].c_str())) return i;
    return ~0u;
}

std::string UIKeyMap::Format(unsigned code) const {
    std::string key;
    if (code&Control) key+="Ctrl-";
    if (code&Alt) key+="Alt-";
    if (code&Shift) key+="Shift-";
    return key+Name(code&0x1fffffff);
}

unsigned UIKeyMap::Parse(const std::string& name) const {
    const char* cursor=name.c_str();
    gpg::managed_fastvector_n<std::string,4> parts;
    std::string token;
    while (gpg::STR_GetToken(&cursor,"-",&token))
        parts.InsertRange(parts.begin(),&token,&token+1);
    if (parts.empty()) return 0;
    unsigned code=Find(parts[0]);
    for (std::size_t i=1;i<parts.size();++i) {
        auto* part=parts[i].c_str();
        if (!_stricmp(part,mNames[16].c_str())) code|=Shift;
        else if (!_stricmp(part,mNames[17].c_str())) code|=Control;
        else if (!_stricmp(part,mNames[18].c_str())) code|=Alt;
    }
    return code;
}

bool UIKeyMap::HasAction(const MauiKeyEvent& e) const {
    return e.type==MET_Char && mActions.count(Chord(e));
}

bool UIKeyMap::MatchesAction(const MauiKeyEvent& e,const char* action) const {
    if (e.type!=MET_Char || !action || !*action) return false;
    auto it=mActions.find(Chord(e));
    if (it==mActions.end()) return false;
    // IN_BindKey leaves a trailing space. Match only the whole action.
    const auto& text=it->second;
    auto last=text.find_last_not_of(" \t");
    return last!=std::string::npos && last+1==std::strlen(action) &&
           !_strnicmp(text.c_str(),action,last+1);
}

void UIKeyMap::HandleKey(MauiKeyEvent& e,unsigned rawFlags) {
    if (e.type==MET_KeyDown) { e.skipped=true;return; }
    if (e.type!=MET_Char) return;
    if (MAUI_KeyboardFocus() || MAUI_SceneKeyboardFocus()) { e.skipped=true;return; }
    unsigned code=Chord(e);
    if (!mRepeat.count(code) && (rawFlags&0x40000000)) { e.skipped=true;return; }
    auto action=mActions.find(code);
    if (action!=mActions.end()) mConsole.Execute(action->second.c_str());
    else if (e.keyCode==13) {
        if (onReturn) onReturn(e.shift,e.control,e.alt);
        return;
    } else if (e.keyCode==126 && !(options && options->Find("/disableconsole"))) return;
    e.skipped=true;
}

void UIKeyMap::BindKey(const ConsoleArgs& args) {
    if (args.size()<3) { ConsolePrint("Syntax: IN_BindKey [key sequence] [console command]");return; }
    unsigned code=Parse(args[1]);
    // The x86 varargs call supplied a string object here. Supply its text
    // explicitly so the diagnostic does not dereference the MSVC proxy.
    if (!code) { ConsolePrint("Unrecognized key sequence: %s",args[1].c_str());return; }
    std::string action;
    for (std::size_t i=2;i<args.size();++i) action+=args[i]+" ";
    mActions[code]=action;
}

void UIKeyMap::SetKeyName(const ConsoleArgs& args) {
    if (args.size()<3) { ConsolePrint("Syntax: IN_SetKeyName keyCodeHex nameString");return; }
    unsigned code=gpg::STR_Xtoi(args[1].c_str());
    if (code>=mNames.size()) ConsolePrint("Invalid key code %02X, must be between 0x00 and 0xFF",code);
    else if (Find(args[2])!=~0u) ConsolePrint("Key name must be unique, %s already used",args[2].c_str());
    else {
        SetName(code,args[2]);
        ConsolePrint("Key code %02X name is %s",code,args[2].c_str());
    }
}

void UIKeyMap::DumpBindings() const {
    for (auto& [code,action]:mActions)
        ConsolePrint("%s :: %s :: repeat = %s",Format(code).c_str(),action.c_str(),mRepeat.count(code)?"true":"false");
}

void UIKeyMap::DumpNames() const {
    for (unsigned i=0;i<mNames.size();++i) ConsolePrint("%04d = %s",i,mNames[i].c_str());
}

} // namespace Moho
