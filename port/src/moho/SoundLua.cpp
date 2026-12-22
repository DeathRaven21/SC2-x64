#include "SoundLua.h"
#include "SoundManager.h"
#include "UserSound.h"
#include "ScriptAccess.h"
#include "gpg/Str.h"
#include <cstdlib>
#include <new>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {

SoundHandle& Cast(const gpg::RRef& ref) {                                    // 0x517b20
    auto cast=gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<SoundHandle>());
    if (!cast.mObj) throw LuaRuntimeError("expected SoundHandle");
    return *static_cast<SoundHandle*>(cast.mObj);
}

struct SoundHandleTypeInfo final : gpg::RType {
    SoundHandleTypeInfo() {                                                   // 0x512b00
        gpg::RTYPE_Register(&typeid(SoundHandle),this,".?AVSoundHandle@Moho@@");
    }
    const char* GetName() const override { return "SoundHandle"; }            // 0x512ba0
    void Init() override {                                                    // 0x512b60
        mSize=sizeof(SoundHandle);
        mFuncs[0]=reinterpret_cast<void*>(New);
        mFuncs[1]=reinterpret_cast<void*>(Copy);
        mFuncs[2]=reinterpret_cast<void*>(Delete);
        mFuncs[3]=reinterpret_cast<void*>(Construct);
        mFuncs[4]=reinterpret_cast<void*>(CopyConstruct);
        mFuncs[5]=reinterpret_cast<void*>(Destroy);
        Finish();
    }
    static gpg::RRef* New(gpg::RRef* out) {                                   // 0x516460
        *out=gpg::REF_MakeDynamic(new SoundHandle);
        return out;
    }
    static gpg::RRef* Copy(gpg::RRef* out,gpg::RRef* source) {                // 0x5164b0
        *out=gpg::REF_MakeDynamic(new SoundHandle(Cast(*source)));
        return out;
    }
    static void Delete(void* p) { delete static_cast<SoundHandle*>(p); }       // 0x516560
    static gpg::RRef* Construct(gpg::RRef* out,void* p) {                      // 0x5165a0
        *out=gpg::REF_MakeDynamic(p ? new(p) SoundHandle : nullptr);
        return out;
    }
    static gpg::RRef* CopyConstruct(gpg::RRef* out,void* p,gpg::RRef* source) { // 0x5165f0
        *out=gpg::REF_MakeDynamic(p ? new(p) SoundHandle(Cast(*source)) : nullptr);
        return out;
    }
    static void Destroy(void* p) { static_cast<SoundHandle*>(p)->~SoundHandle(); }
};

LuaMetatableFactory& Factory() {                                             // 0x1066e10
    static LuaMetatableFactory factory;
    return factory;
}

void Push(lua_State* L,SoundHandle& handle) {                                // 0x516d90
    auto meta=Factory().Get(L);
    LuaPushCopy(L,gpg::REF_MakeDynamic(&handle));
    if (meta.PushArgument(L).Type()!=LUA_TTABLE)
        throw LuaRuntimeError("invalid SoundHandle metatable");
    lua_setmetatable(L,-2);
}

SoundHandle Read(lua_State* L) {                                             // 0x516e80
    int index=1;
    if (lua_istable(L,index)) {
        lua_pushliteral(L,"_c_object");
        lua_rawget(L,index);                                                 // 0x518180
        index=lua_gettop(L);
    }
    auto* type=gpg::RTYPE_Of<SoundHandle>();
    if (lua_type(L,index)!=LUA_TUSERDATA || lua_objlen(L,index)!=sizeof(type)+sizeof(SoundHandle))
        throw LuaRuntimeError("expected SoundHandle");
    auto** header=static_cast<gpg::RType**>(lua_touserdata(L,index));
    if (*header!=type) throw LuaRuntimeError("expected SoundHandle");
    SoundHandle handle=Cast({header+1,type});
    if (index!=1) lua_pop(L,1);
    return handle;
}

const char* String(lua_State* L,int index) {
    auto* value=LuaArgument(L,index).ToString();
    if (!value) throw LuaRuntimeError("expected string");
    return value;
}

// Several callbacks return one result without pushing a value. With no
// arguments the original VM takes the closure directly below the frame.
int ReturnTop(lua_State* L) {
    if (!lua_gettop(L)) {
        lua_Debug frame{};
        if (!lua_getstack(L,0,&frame) || !lua_getinfo(L,"f",&frame)) lua_pushnil(L);
    }
    return 1;
}

int Sound(lua_State* L) {                                                    // 0x512a10
    if (!lua_istable(L,1)) throw LuaRuntimeError("expected a sound table");
    lua_pushliteral(L,"Cue");
    lua_rawget(L,1);                                                        // 0x5181b0
    const char* cue=LuaArgument(L,-1).ToString();
    lua_pushliteral(L,"Bank");
    lua_rawget(L,1);
    const char* bank=LuaArgument(L,-1).ToString();
    auto name=gpg::STR_Printf("SC2/%s/%s",bank ? bank : "(null)",cue ? cue : "(null)");
    lua_pushstring(L,name.c_str());
    return 1;
}

int PlayEvent(lua_State* L,bool skipEmpty) {
    if (!LuaStringCompatible(L,1)) return 0;
    const char* path=String(L,1);
    if (skipEmpty && !*path) return 0;
    SoundHandle handle;
    if (SoundManager::Get().GetEvent(path,handle)) {
        handle.Start();
        Push(L,handle);
    } else lua_pushnil(L);
    return 1;
}

int PlaySound(lua_State* L) { return PlayEvent(L,true); }                     // 0x512cf0
int PlayVoice(lua_State* L) { return PlayEvent(L,false); }                    // 0xa9f5a0, 0xa9f720

int SetLocalizedFEV(lua_State* L) {                                          // 0x512e90
    SoundManager::Get().localizedFEV=String(L,1);
    return ReturnTop(L);
}

int StopSound(lua_State* L) {                                                // 0x512fb0
    if (!lua_isnoneornil(L,1) && SoundManager::Get().system) {
        auto handle=Read(L);
        handle.Stop(lua_gettop(L)>=2 && LuaArgument(L,2).ToBoolean());
    }
    return 0;
}

int SetAmbientReverb(lua_State* L) {                                         // 0x513170
    SoundManager::Get().SetAmbientReverb(String(L,1));
    return ReturnTop(L);
}
int ActivateMusicCue(lua_State* L) {                                         // 0x513290
    auto& m=SoundManager::Get();
    const char* name=String(L,1);
    if (m.settings.verbose) m.log(gpg::STR_Printf("MUSIC : Activating cue [%s]",name).c_str());
    m.ActivateMusicCue(name);
    return ReturnTop(L);
}
int EnableReverb(lua_State* L) {                                             // 0x513360
    SoundManager::Get().EnableReverb(LuaArgument(L,1).ToBoolean());
    return ReturnTop(L);
}
int SetCategoryMute(lua_State* L) {                                          // 0x513530
    SoundManager::Get().SetCategoryMute(String(L,1),LuaArgument(L,2).ToBoolean());
    return ReturnTop(L);
}
int SetSoundEventParameter(lua_State* L) {                                   // 0x513660
    if (!lua_isnoneornil(L,1) && SoundManager::Get().system) {
        auto handle=Read(L);
        handle.SetParameter(String(L,2),LuaArgument(L,3).ToNumber());
    }
    return 0;
}
int SetSoundEventVolume(lua_State* L) {                                      // 0x513810
    if (!lua_isnoneornil(L,1) && SoundManager::Get().system) {
        auto handle=Read(L);
        if (handle.event) handle.event->SetVolume(LuaArgument(L,2).ToNumber());
    }
    return 0;
}
int SetAudioParameter(lua_State* L) {                                        // 0x513980
    SoundManager::Get().SetAudioParameter(String(L,1),LuaArgument(L,2).ToNumber());
    return ReturnTop(L);
}
int SetAudioLOD(lua_State* L) {                                              // 0x513ad0
    LuaArgument arg(L,1);
    int level=arg.IsNumber() ? arg.ToInteger() : 0;
    if (LuaStringCompatible(L,1)) level=int(std::strtol(String(L,1),nullptr,10));
    SoundManager::Get().SetLOD(level);
    return 0;
}
int GetAudioLOD(lua_State* L) {                                              // 0x513b80
    lua_pushnumber(L,float(SoundManager::Get().lod));
    return 1;
}
int SndEnableMemProfile(lua_State*) {                                         // 0x513c60
    SoundManager::Get().profileMemory=true;
    return 0;
}

// These User commands are registered after the first audio binders. Both
// LOD pairs are present. The later setter uses Lua's numeric coercion.
int SetUserAudioLOD(lua_State* L) {                                          // 0xa9f090
    SoundManager::Get().SetLOD(LuaArgument(L,1).ToInteger());
    return 0;
}
int SetVolume(lua_State* L) {                                                // 0xa9f240
    const char* category=String(L,1);
    CUserSoundManagerImpl::Get().SetVolume(category,LuaArgument(L,2).ToNumber());
    return 0;
}
int GetVolume(lua_State* L) {                                                // 0xa9f390
    lua_pushnumber(L,CUserSoundManagerImpl::Get().GetVolume(String(L,1)));
    return 1;
}
int LockSoundProcess(lua_State*) {                                           // 0xa9eee0
    auto& m=SoundManager::Get();
    if (m.settings.verbose) m.log("Sounds process locked");
    CUserSoundManagerImpl::Get().Lock();
    return 0;
}
int UnlockSoundProcess(lua_State*) {                                         // 0xa9ef80
    auto& m=SoundManager::Get();
    if (m.settings.verbose) m.log("Sounds process unlocked");
    CUserSoundManagerImpl::Get().Unlock();
    return 0;
}
int HasLocalizedVO(lua_State* L) {                                           // 0xa9f930
    lua_pushboolean(L,0);
    return 1;
}
int Ignore(lua_State*) { return 0; }

template<int (*Function)(lua_State*)> int Bind(lua_State* state) {
    try { return Function(state); }
    catch (const std::exception& error) { lua_pushstring(state,error.what()); }
    catch (...) { lua_pushliteral(state,"sound callback failed"); }
    return lua_error(state);
}
} // namespace

void RegisterSoundHandleType() { static SoundHandleTypeInfo type; }

const std::array<LuaBinding,30> SoundLuaBindings::entries{{
    {"Sound","Sound( {cue,bank} ) - Make a sound parameters object",Bind<Sound>},
    {"PlaySound","handle = PlaySound(eventname)",Bind<PlaySound>},
    {"SetLocalizedFEV","SetLocalizedFEV(fevname)",Bind<SetLocalizedFEV>},
    {"StopSound","StopSound(handle,[immediate=false])",Bind<StopSound>},
    {"SetAmbientReverb","SetAmbientReverb(reverbName)",Bind<SetAmbientReverb>},
    {"ActivateMusicCue","ActivateMusicCue(cueName)",Bind<ActivateMusicCue>},
    {"EnableReverb","EnableReverb(enable)",Bind<EnableReverb>},
    {"StopAllSounds","StopAllSounds()",ReturnTop},                            // 0x513440, no mixer call
    {"SetCategoryMute","SetCategoryMute(category, mute)",Bind<SetCategoryMute>},
    {"SetSoundEventParameter","SetSoundEventParameter(handle, paramName, paramValue)",Bind<SetSoundEventParameter>},
    {"SetSoundEventVolume","SetSoundEventVolume(handle, volumeValue)",Bind<SetSoundEventVolume>},
    {"SetAudioParameter","SetAudioParameter(paramName, value)",Bind<SetAudioParameter>},
    {"SetAudioLOD","SetAudioLOD(integer)",Bind<SetAudioLOD>},
    {"GetAudioLOD","GetAudioLOD()",Bind<GetAudioLOD>},
    {"SndEnableMemProfile","SndEnableMemProfile",Bind<SndEnableMemProfile>},
    {"PauseSound","PauseSound(categoryString,bPause)",Ignore},
    {"PauseVoice","PauseVoice(categoryString,bPause)",Ignore},
    {"LockSoundProcess","LockSoundProcess()",Bind<LockSoundProcess>},
    {"UnlockSoundProcess","UnlockSoundProcess()",Bind<UnlockSoundProcess>},
    {"SetAudioLOD","SetAudioLOD(integer)",Bind<SetUserAudioLOD>},
    {"GetAudioLOD","GetAudioLOD()",Bind<GetAudioLOD>},
    {"SetVolume","SetVolume(category, volume)",Bind<SetVolume>},
    {"GetVolume","float GetVolume(category)",Bind<GetVolume>},
    {"DisableWorldSounds","DisableWorldSounds",Ignore},
    {"EnableWorldSounds","EnableWorldSounds",Ignore},
    {"PlayTutorialVO","PlayTutorialVO(params)",Bind<PlayVoice>},
    {"PlayVoice","PlayVoice(params,duck)",Bind<PlayVoice>},
    {"SoundIsPrepared","SoundIsPrepared()",ReturnTop},
    {"AudioSetLanguage","AudioSetLanguage(name()",Ignore},
    {"HasLocalizedVO","HasLocalizedVO(languageCode)",HasLocalizedVO}
}};

SoundLuaBindings::SoundLuaBindings(LuaInitGroups& groups)
    : mClass(groups.user,"moho.SoundHandle",Factory(),"SoundHandle") {
    RegisterSoundHandleType();
    for (unsigned i=0;i<entries.size();++i)
        mFunctions[i].emplace(i==0 || i==2 ? groups.core : groups.user,entries[i]);
}

} // namespace Moho
