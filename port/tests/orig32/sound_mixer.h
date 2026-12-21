#pragma once
#include "bvser.h"
#include "classic_locale.h"
#include "console_args.h"
#include "../sound_trace.h"
#include <cstdarg>

namespace soundtest {
using bvser32::Word;
using Text=console32::TempText;
constexpr U manager=0x1936e20;
template<class T> U Method(T fn) { return P(reinterpret_cast<void*>(fn)); }
struct Category {
    U* table;
    int id;
    static U __stdcall Describe(Category* c,U* id,const char** out) {
        if (id) *id=c->id;
        if (out) *out=Description(c->id);
        return 0;
    }
    static U __stdcall Stop(Category* c) { std::printf(" H%d",c->id); return 0; }
    static U __stdcall Volume(Category* c,float* out) { return !ReadVolume(c->id,*out); }
    static U __stdcall Set(Category* c,float volume) { WriteVolume(c->id,volume); return 0; }
    // 0xe06c20 and 0xe46694 use only the low byte. Lua leaves the upper bytes live.
    static U __stdcall SetMute(Category* c,unsigned char mute) { Mute(c->id,mute!=0); return 0; }
};
struct System {
    U* table;
    U slots[40]{},cats[17]{},songs[16]{};
    U* music=songs;
    Category categories[5]{};
    struct Definition { U unused; int id; };
    static U __stdcall Find(System* self,const char* name,Category** out) {
        int i=CategoryId(name);
        if (i<0) return 6;
        *out=self->categories+i;
        return 0;
    }
    static U __stdcall Count(System*,U* out) { *out=5; return 0; }
    static U __stdcall Get(System* self,U i,Category** out) {
        if (i==3 && (attempt&1)) return 4;
        *out=self->categories+i;
        return 0;
    }
    static U __stdcall Music(System* self,U*** out) { *out=&self->music; return noMusic; }
    static U __stdcall Preset(System*,const char* name,void* out,U flags) {
        Check(!flags);
        return !Reverb(name,out);
    }
    static U __stdcall SetPreset(System*,const void* value) { Apply(value); return 0; }
    static U __stdcall LookupCue(U**,Definition** result,const char* name) {
        static Definition def{};
        def.id=Lookup(name,true);
        *result=def.id ? &def : nullptr;
        return *name=='?';
    }
    static U __stdcall LookupParam(U**,Definition** result,const char* name) {
        static Definition def{};
        def.id=Lookup(name,false);
        *result=def.id ? &def : nullptr;
        return *name=='?';
    }
    static U __stdcall SetParam(U**,int id,float value) { Param(id,value); return 0; }
    static U __stdcall NewPrompt(U**,int id,U*** result) {
        static U slots[]={0,Method(Begin),Method(End)};
        static U* prompt=slots;
        *result=&prompt;
        return !Prepare(id);
    }
    static U __stdcall Begin(U**) { std::printf(" B"); return 0; }
    static U __stdcall End(U**) { std::printf(" E"); return 0; }
    System() : table(slots) {
        slots[8]=Method(Music);
        slots[14]=Method(Find);
        slots[15]=Method(Get);
        slots[17]=Method(Count);
        slots[24]=Method(SetPreset);
        slots[26]=Method(Preset);
        for (int i=0;i<5;++i) categories[i]={cats,i};
        cats[0]=Method(Category::Describe);
        cats[6]=Method(Category::Stop);
        cats[7]=Method(Category::Set);
        cats[8]=Method(Category::Volume);
        cats[13]=Method(Category::SetMute);
        songs[9]=Method(NewPrompt);
        songs[11]=Method(SetParam);
        songs[12]=Method(LookupCue);
        songs[14]=Method(LookupParam);
    }
};
static U __cdecl Arg(const char* name,int) { return !std::strcmp(name,"/noreverb") && noReverb; }
static void __cdecl Log(const char* format,...) {
    char text[512];
    va_list args;
    va_start(args,format);
    std::vsnprintf(text,sizeof(text),format,args);
    va_end(args);
    Trace(text);
}
inline void Init(System& system) {
    bvser32::Redirect();
    HookJump(0x41f790,reinterpret_cast<void*>(Arg));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    Check(Call(0x50fd20)==manager);
    Word(manager)=P(&system);
}
inline void Finish() { Word(manager)=0; Call(0x109c120); }
} // namespace soundtest
