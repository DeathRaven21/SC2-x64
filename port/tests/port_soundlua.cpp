#include "sound_events.h"
#include "../src/moho/SoundLua.h"
#include "../src/moho/UserSound.h"
#include "../src/moho/ScriptState.h"
#include "soundlua_script.inc"
extern "C" {
#include <lua.h>
}
namespace soundtest {
struct SystemWithListener : EventSystem {
    void SetListener(int index,const gpg::Vector3* p,const gpg::Vector3* v,
                     const gpg::Vector3* f,const gpg::Vector3* u) override {
        Check(!index);
        Listener(p,v,f,u);
    }
};
static void Reflect() {
    auto* type=gpg::RTYPE_Of<SoundHandle>();
    Check(type->mSize==sizeof(SoundHandle));
    std::printf("%s\n",type->GetName());
    auto object=type->NewRef();
    auto* source=static_cast<SoundHandle*>(object.mObj);
    Check(!source->event && source->name.empty());
    source->name="a long event name that must be allocated";
    gpg::RRef ref,copy;
    reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,gpg::RRef*)>(type->mFuncs[1])(&copy,&object);
    Check(copy.mType==type && static_cast<SoundHandle*>(copy.mObj)->name==source->name);
    copy.Delete();
    alignas(SoundHandle) unsigned char storage[sizeof(SoundHandle)]{};
    reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*)>(type->mFuncs[3])(&ref,storage);
    Check(ref.mObj==storage && ref.mType==type);
    reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(storage);
    reinterpret_cast<gpg::RRef*(*)(gpg::RRef*,void*,gpg::RRef*)>(type->mFuncs[4])(&ref,storage,&object);
    auto duplicate=gpg::REF_MakeDynamic(source);
    Check(duplicate.mObj==object.mObj && duplicate.mType==object.mType);
    object.Delete();
    std::printf("%s\n",static_cast<SoundHandle*>(ref.mObj)->name.c_str());
    reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(storage);
}
static void Show(const LuaInitGroup& group) {
    for (auto* f=group.First();f;f=f->Next()) std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
}
static void Run(int count) {
    SystemWithListener system;
    InitEvents(system);
    LuaInitGroups groups;
    SoundLuaBindings bindings(groups);
    Reflect();
    Show(groups.core);
    Show(groups.user);
    auto& m=Manager();
    m.banksLoaded=true;
    for (int i=0;i<count;++i) {
        attempt=unsigned(i);
        std::printf("%d",i);
        m.system=i%11 ? &system : nullptr;
        m.settings.disabled=i%17==2;
        m.settings.verbose=!!(i&1);
        m.settings.eventDelay=!!(i&2);
        m.profileMemory=false;
        randomValue=unsigned(i)%100;
        for (auto& e:system.events) e.state=unsigned(1+(e.id+i)%3);
        gpg::Vector3 p{float(i),0,1},v{1,2,-3},f{0,0,1},u{0,1,0};
        m.SetListener(&p,&v,&f,&u);
        m.SetListener(nullptr,&p,nullptr,&f);
        ScriptState vm;
        auto* L=vm.Get();
        groups.core.Apply(L);
        Check(!vm.Run("assert(type(Sound)=='function' and PlaySound==nil)","@core"));
        groups.user.Apply(L);
        Check(lua_gettop(L)==1);
        lua_pop(L,1);
        lua_pushboolean(L,1);
        Check(SoundLuaBindings::entries[6].callback(L)==1 && lua_gettop(L)==1);
        Check(SoundLuaBindings::entries[13].callback(L)==1 && lua_gettop(L)==2);
        Check(lua_tonumber(L,-1)==float(m.lod));
        lua_pop(L,2);
        const auto& functions=SoundLuaBindings::entries;
        for (int j:{15,16,23,24,28}) Check(!functions[j].callback(L));
        Check(!functions[17].callback(L) && CUserSoundManagerImpl::Get().Locked());
        Check(!functions[18].callback(L) && !CUserSoundManagerImpl::Get().Locked());
        lua_pushnumber(L,float(i%10)-1.25f);
        Check(!functions[19].callback(L));
        Check(functions[20].callback(L)==1 && lua_tonumber(L,-1)==float(m.lod));
        Check(functions[13].callback(L)==1 && lua_tonumber(L,-1)==float(m.lod));
        Check(functions[27].callback(L)==1 && lua_gettop(L)==3);
        Check(functions[29].callback(L)==1 && lua_isboolean(L,-1) && !lua_toboolean(L,-1));
        std::printf(" level=%d",m.lod);
        lua_pop(L,4);
        if (vm.Run(Chunk(attempt),"@fixture")) {
            std::fprintf(stderr,"%s\n",lua_tostring(L,-1));
            std::abort();
        }
        Check(!lua_gettop(L));
        Check(CUserSoundManagerImpl::Get().Locked());
        Check(!vm.Run("UnlockSoundProcess()","@unlock") && !CUserSoundManagerImpl::Get().Locked());
        if (m.system) Check(!vm.Run("assert(not pcall(StopSound,{}))","@invalid"));
        std::printf(" [%s:%d:%d]\n",m.localizedFEV.c_str(),m.lod,m.profileMemory);
    }
    m.system=nullptr;
}
} // namespace soundtest
int main(int argc,char** argv) { soundtest::Run(argc>1 ? std::atoi(argv[1]) : 256); }
