#pragma once
#include "float_fixture.h"
#include <string>

namespace soundtest {
using U=uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
static const char* const labels[]={"Master","SoundFX","VO","category with long name","SoundFX/ducking"};
static float volumes[]={0.8f,0.625f,1,0.375f,0.25f};
static bool noReverb=false,noMusic=false;
static unsigned attempt=0;
static void Trace(const char* text) { std::printf(" [%s]",text); }
static unsigned Hash(const void* p,size_t size) {
    unsigned result=0;
    for (size_t i=0;i<size;++i) result=33*result+static_cast<const unsigned char*>(p)[i];
    return result;
}
static int CategoryId(const char* name) {
    std::printf(" C%s",name);
    for (unsigned i=0;i<5;++i) if (!std::strcmp(labels[i],name)) return int(i);
    return std::strcmp(name,"master") ? -1 : 0;
}
static const char* Description(int category) {
    std::printf(" D%d",category);
    return labels[category];
}
static bool ReadVolume(int category,float& value) {
    std::printf(" G%d",category);
    if (!(attempt%11) && category==3) return false;
    value=volumes[category];
    return true;
}
static void WriteVolume(int category,float value) {
    std::printf(" V%d:%08x",category,Bits(value));
    volumes[category]=value;
}
static void Mute(int category,bool muted) { std::printf(" M%d:%d",category,muted); }
static bool Reverb(const char* name,void* out) {
    std::printf(" R%s",name);
    if (!*name) return false;
    std::memset(out,int(*name),124);
    return true;
}
static void Apply(const void* preset) { std::printf(" A%08x",Hash(preset,124)); }
static int Lookup(const char* name,bool cue) {
    std::printf(" %c%s",cue?'Q':'P',name);
    return *name && *name!='?' ? int(*name) : 0;
}
static void Param(int id,float value) { std::printf(" p%d:%08x",id,Bits(value)); }
static bool Prepare(int id) { std::printf(" c%d",id); return id!='X'; }
} // namespace soundtest
