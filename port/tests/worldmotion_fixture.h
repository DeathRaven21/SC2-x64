#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace worldmotion {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"worldmotion line %d\n",line);std::abort(); }
}
inline U Bits(float value) {
    U bits;std::memcpy(&bits,&value,4);return bits;
}
inline void Show(U value) { std::printf(" %x",value); }
inline void ShowPair(char tag,float x,float y) {
    std::printf(" %c",tag);Show(Bits(x));Show(Bits(y));
}
inline void ShowValue(char tag,float value) {
    std::printf(" %c",tag);Show(Bits(value));
}
constexpr const char* script=R"lua(
result=""
world={HandleEvent=function(self,e) return e.Modifiers.Shift end}
function import(path)
    assert(path=="/lua/ui/uimain.lua")
    return {StopCursorText=function() result="stop" end}
end
)lua";

struct Sample {
    bool controller,space,slow,alternate,blocked,rotateAllowed,allowFar,inside,turning;
    bool reset,cameraMode,invert,waitLeft,waitRight,proportional,rotate,allowRotate;
    bool leftTrigger,rightTrigger;
    float distance;
    U type,axis,modifiers;
    int rotation;
    std::int16_t x,y,a,b;
    Sample(U i) {
        static constexpr std::int16_t values[]={0,-32768,32767,500,501,-500,-501,
            3276,3277,20000,20001,-20000,-20001,22936,22937,-22937};
        constexpr U count=sizeof(values)/sizeof(*values);
        U state=i*0x9e3779b9u+0x541870d9u;
        state^=state>>16;
        auto bit=[&]() { bool v=(state&1)!=0;state>>=1;return v; };
        controller=bit();space=bit();slow=bit();alternate=bit();blocked=bit() && bit();
        rotateAllowed=bit() || bit();allowFar=bit();inside=bit();turning=bit();reset=bit();
        cameraMode=bit();invert=bit();waitLeft=bit() && bit();waitRight=bit() && bit();
        proportional=bit();rotate=bit();allowRotate=bit();leftTrigger=bit();rightTrigger=bit();
        distance=100.f+25.f*(i%3);
        rotation=int(i%9)*63-225;
        modifiers=((i%13==0)?1:0)|((i/5%4)<<8);
        static constexpr U types[]={1,1,1,1,2,4,8,8,12,12,12,12,12,12,12,12};
        type=types[i%16];axis=type==12?(i%8)/2+1:0;
        U j=i/16;
        x=values[j%count];y=values[(j*5+(j/count)%count)%count];
        a=values[(j*3+2)%count];b=values[(j/3+1)%count];
        if (j%17==0) x=y=0;
        if (j==31) x=y=-32768;
    }
};
} // namespace worldmotion
