#include "SkirmishSetup.h"
#include "Disk.h"
#include "DoScript.h"
#include "Localization.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "UserLuaConsole.h"
#include "ScriptState.h"
#include "SharedRandom.h"
#include "SkirmishMapList.h"
#include "gpg/Str.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Map=SkirmishSetup::Map;
using Option=SkirmishSetup::Option;
using Choice=SkirmishSetup::Choice;

struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};

LuaObject Table(lua_State* L) {
    Stack stack{L};
    lua_newtable(L);
    return {L,-1};
}

void Read(lua_State* L,const LuaObject& env,const char* path) {
    Stack stack{L};
    lua_getglobal(L,"doscript");
    lua_pushstring(L,path);
    env.Push();
    if (lua_pcall(L,2,0,0)) {
        const char* reason=lua_tostring(L,-1);
        throw LuaRuntimeError(reason?reason:path);
    }
}

std::string Text(const LuaObject& value) {
    if (!value.State()) return {};
    Stack stack{value.State()};
    if (!value.Push()) return {};
    const char* text=lua_tostring(stack.L,-1);
    return text?text:"";
}
std::string Text(const LuaObject& t,const char* name) {
    return Text(LuaRawField(t,name));
}
int Number(const LuaObject& value) {
    if (!value.State()) return 0;
    Stack stack{value.State()};
    return value.Push()?int(lua_tointeger(stack.L,-1)):0;
}
LuaObject At(const LuaObject& value,int index) {
    if (!value.State()) return {};
    Stack stack{value.State()};
    if (!value.Push() || !lua_istable(stack.L,-1)) return {};
    lua_rawgeti(stack.L,-1,index);
    return {stack.L,-1};
}
int Length(const LuaObject& value) {
    if (!value.State()) return 0;
    Stack stack{value.State()};
    return value.Push() && lua_istable(stack.L,-1)?int(lua_objlen(stack.L,-1)):0;
}

LuaObject ReadAI(lua_State* L) {
    constexpr auto path="/lua/ui/lobby/aitypes.lua";
    Stack stack{L};
    auto env=Table(L);
    lua_getglobal(L,"doscript");
    if (lua_isfunction(L,-1)) {
        lua_pushstring(L,path);
        env.Push();
        if (lua_pcall(L,2,0,0)) return {};
    } else {
        env.Push();
        LuaReference ref(L,-1);
        if (!DoScript(L,path,&ref)) return {};
    }
    return LuaRawField(env,"aitypes");
}

int FindAI(lua_State* L,const std::string& key,std::string* label) {
    int index=0;
    for (LuaTableIterator it(ReadAI(L));it;++it,++index) {
        if (Text(it.Value(),"key")!=key) continue;
        if (label) *label=LOC(L,Text(it.Value(),"name").c_str());
        return index;
    }
    return -1;
}

std::vector<Choice> Choices(lua_State* L,const LuaObject& table,const char* label) {
    std::vector<Choice> result;
    int count=Length(table);
    for (int i=1;i<=count;++i) {
        auto item=At(table,i);
        result.push_back({Text(item,"key"),LOC(L,Text(item,label).c_str()),LOC(L,Text(item,"help").c_str())});
    }
    return result;
}

std::vector<Option> GameOptions(lua_State* L,const LuaObject& global) {
    std::vector<Option> result;
    int count=Length(global);
    for (int i=1;i<=count;++i) {
        auto item=At(global,i);
        int slot=Number(LuaRawField(item,"ui_index"));
        if (slot<=0) continue;
        Option option;
        option.key=Text(item,"key");
        option.label=Text(item,"label");
        option.help=Text(item,"help");
        option.pref=Text(item,"pref");
        option.index=unsigned(slot);
        option.values=Choices(L,LuaRawField(item,"values"),"text");
        int initial=Number(LuaRawField(item,"default"));
        if (initial<=0 || unsigned(initial)>option.values.size())
            throw LuaRuntimeError("Invalid lobby option default for "+option.key);
        option.initial=unsigned(initial-1);
        result.push_back(std::move(option));
    }
    std::stable_sort(result.begin(),result.end(),[](auto& a,auto& b){return a.index<b.index;});
    return result;
}

std::string ScenarioId(const std::string& path) {
    auto lower=gpg::STR_ToLower(path.c_str());
    constexpr char suffix[]="_scenario.lua";
    if (lower.compare(0,6,"/maps/")!=0 || lower.find("..")!=std::string::npos ||
        lower.find_first_of("\\:")!=std::string::npos || lower.find('\0')!=std::string::npos)
        return {};
    auto leaf=lower.rfind('/')+1;
    auto end=lower.rfind(suffix);
    return leaf>6 && end!=std::string::npos && end>leaf && end+sizeof(suffix)-1==path.size()?
        lower.substr(leaf,end-leaf):std::string();
}

Map ReadMap(lua_State* L,const std::string& path) {                            // 0xac1c80
    Map map;
    map.id=ScenarioId(path);
    if (map.id.empty()) return {};
    auto env=Table(L);
    Read(L,env,"/lua/dataInit.lua");
    Read(L,env,path.c_str());
    auto info=LuaRawField(env,"ScenarioInfo");
    if (Text(info,"type")!="skirmish") return {};
    auto folder=path.substr(0,path.rfind('/')+1);
    auto stem=path.substr(0,path.size()-13);
    map.name=LOC(L,Text(info,"name").c_str());
    map.scenario=path;
    map.map=Text(info,"map");
    map.save=folder+map.id+"_save.lua";
    map.script=Text(info,"script");
    map.mapshot=stem+"_PC_mapshot.dds";
    map.preview=stem+"_ui_mapimage.dds";
    map.minimap=stem+".minimap.dds";
    map.pack=Number(LuaRawField(info,"mappack"));
    auto size=LuaRawField(info,"size");
    map.width=Number(At(size,1));
    map.height=Number(At(size,2));
    auto teams=LuaRawField(LuaRawField(LuaRawField(info,"Configurations"),"standard"),"teams");
    for (int i=1,n=Length(teams);i<=n;++i) {
        auto team=At(teams,i);
        if (Text(team,"name")!="FFA") continue;
        auto armies=LuaRawField(team,"armies");
        for (int j=1,m=Length(armies);j<=m;++j)
            skirmish::AddStart(map,{Text(At(armies,j))});
    }
    auto positions=LuaRawField(info,"StartPositions");
    bool fromSave=!LuaIsTable(positions);
    if (fromSave) {
        auto fallback=Table(L);
        Read(L,fallback,"/lua/dataInit.lua");
        Read(L,fallback,map.save.c_str());
        auto master=LuaRawField(LuaRawField(fallback,"Scenario"),"MasterChain");
        positions=LuaRawField(LuaRawField(master,"_MASTERCHAIN_"),"Markers");
    }
    for (unsigned i=0;i<map.starts.size();++i) {
        auto name="ARMY_"+std::to_string(i+1);
        auto p=LuaRawField(positions,name.c_str());
        if (fromSave) p=LuaRawField(p,"position");
        map.starts[i].x=Number(At(p,1));
        map.starts[i].z=Number(At(p,3));
    }
    return map;
}
} // namespace

SkirmishSetup& SkirmishSetup::Get() {
    static SkirmishSetup setup;
    return setup;
}

void SkirmishSetup::Load() {
    ScriptState vm;
    RegisterDoScript(vm.Get());
    Load(vm.Get());
}

void SkirmishSetup::Load(lua_State* L) {
    LoadWithPacks(L,{});
}

void SkirmishSetup::LoadWithPacks(lua_State* L,const MapAccess& access) {
    auto* fs=DISK_GetFileSystem();
    if (!fs) throw LuaRuntimeError("No mounted filesystem for skirmish setup");
    LoadSources(L,fs->List("/maps","*_scenario.lua",true),access);
}

void SkirmishSetup::Load(lua_State* L,const std::vector<std::string>& paths) {
    LoadSources(L,paths,{});
}

void SkirmishSetup::LoadSources(lua_State* L,const std::vector<std::string>& paths,const MapAccess& access) {
    // The player's VM shares the snapshot used by the matching service.
    auto& player=UserLuaConsole::Current();
    if (player.Initialized() && player.Get()==L)
        return LoadCatalog(L,paths,PatchableMetadata::Get().maps,access);
    lua_getglobal(L,"import");
    bool imports=lua_isfunction(L,-1);
    lua_pop(L,1);
    if (imports) return LoadCatalog(L,paths,PatchableMetadata(L).maps,access);
    // A standalone map browser has doscript and the mounted VFS only.
    if (LuaResourceExists(PatchableMetadata::Path)) {
        auto module=Table(L);
        Read(L,module,PatchableMetadata::Path);
        return LoadCatalog(L,paths,PatchableMetadata(module).maps,access);
    }
    LoadCatalog(L,paths,MatchPools{},access);
}

void SkirmishSetup::Load(lua_State* L,const std::vector<std::string>& paths,const MatchPools& pools) {
    LoadCatalog(L,paths,pools,{});
}

void SkirmishSetup::LoadCatalog(lua_State* L,const std::vector<std::string>& paths,
                                const MatchPools& pools,const MapAccess& access) {
    auto lobby=Table(L),ai=Table(L);
    Read(L,lobby,"/lua/ui/lobby/lobbyOptions.lua");
    Read(L,ai,"/lua/ui/lobby/aitypes.lua");
    SkirmishSetup next;
    next.mAI=Choices(L,LuaRawField(ai,"aitypes"),"name");
    next.mOptions=GameOptions(L,LuaRawField(lobby,"globalOpts"));
    auto search=LuaRawField(lobby,"SearchOptions");
    for (int i=1,n=Length(search);i<=n;++i) {
        auto item=At(search,i);
        if (Text(item,"key")=="faction")
            next.mFactions=Choices(L,LuaRawField(item,"values"),"text");
    }
    const bool fourth=access && access(4),fifth=access && access(5);
    for (auto& path:paths) {
        auto item=ReadMap(L,path);
        if (item.id.empty()) continue;
        for (unsigned i=0;i<2;++i) item.inPool[i]=pools.ids[i].count(item.id)!=0;
        // 0xac16f0 keeps the base packs available independently of Steam.
        // Take a single snapshot per load so map indices stay consistent.
        if ((item.pack==4 && !fourth) || (item.pack==5 && !fifth)) continue;
        auto& list=item.pack>=0 && item.pack<=5?next.mMaps:next.mOther;
        skirmish::Insert(list,list.size(),std::move(item));
    }
    skirmish::Sort(next.mMaps,int(next.mMaps.size()));
    *this=std::move(next);
}

const SkirmishSetup::Map* SkirmishSetup::LastScenario(const std::string& savedId) const {
    if (mMaps.empty()) return nullptr;
    const Map* selected=&mMaps.front();
    // Unlike the launcher's explicit map lookup, the saved name comparison
    // is case-sensitive. The last matching entry wins among duplicate IDs.
    // Only available packs are admitted into this catalog by Load.
    if (!savedId.empty())
        for (auto& item:mMaps) if (item.id==savedId) selected=&item;
    return selected;
}

bool SkirmishSetup::RandomMap(unsigned pool,Map& result,SharedRandom& random) const {
    skirmish::Candidates choices;
    for (auto& item:mMaps) {
        if ((pool==1 || pool==2) && !item.inPool[pool-1]) continue;
        skirmish::InsertCandidate(choices,choices.size(),&item);
    }
    // A failed selection leaves both the destination and the stream intact.
    if (choices.empty()) return false;
    result=*choices[random.Integer(0,unsigned(choices.size()))];
    return true;
}

const SkirmishSetup::Map* SkirmishSetup::FindMap(const std::string& id) const {
    auto lower=gpg::STR_ToLower(id.c_str());
    for (auto& item:mMaps) if (item.id==lower) return &item;
    return nullptr;
}

int SkirmishSetup::AIIndex(const std::string& key) const {
    for (unsigned i=0;i<mAI.size();++i) if (mAI[i].key==key) return int(i);
    return -1;
}

std::string SkirmishSetup::AIKey(unsigned index) const {
    return index<mAI.size()?mAI[index].key:std::string{};
}

std::string SkirmishSetup::AIName(const std::string& key) const {
    int i=AIIndex(key);
    return i>=0?mAI[i].name:std::string{};
}

int SkirmishAITypes::Length() const {
    if (!lua) return catalog?int(catalog->AI().size()):0;
    Stack stack{lua};
    auto types=ReadAI(lua);
    // 0xc7afab distinguishes a script failure from an empty list.
    return types.Push()?int(LuaLength(lua,-1)):-1;
}

std::string SkirmishAITypes::Key(unsigned position) const {
    if (!lua) return catalog?catalog->AIKey(position):std::string{};
    for (LuaTableIterator it(ReadAI(lua));it;++it)
        if (position--==0) return Text(it.Value(),"key");
    return {};
}

std::string SkirmishAITypes::Name(const std::string& key) const {
    if (!lua) return catalog?catalog->AIName(key):std::string{};
    std::string label;
    FindAI(lua,key,&label);
    return label;
}

std::vector<std::string> SkirmishAITypes::Names() const {
    std::vector<std::string> names;
    if (lua) {
        for (LuaTableIterator it(ReadAI(lua));it;++it)
            names.push_back(LOC(lua,Text(it.Value(),"name").c_str()));
    } else if (catalog) {
        for (const auto& item:catalog->AI()) names.push_back(item.name);
    }
    return names;
}

int SkirmishAITypes::Index(const std::string& key) const {
    if (lua) return FindAI(lua,key,nullptr);
    return catalog?catalog->AIIndex(key):-1;
}

unsigned SkirmishAITypes::Count() const {
    if (!lua) return unsigned(Length());
    return LuaTableCount(ReadAI(lua));
}

SkirmishSetup::Settings SkirmishSetup::Defaults() const {
    Settings values;
    for (auto& option:mOptions) values.emplace(option.key,option.values[option.initial].key);
    return values;
}
} // namespace Moho
