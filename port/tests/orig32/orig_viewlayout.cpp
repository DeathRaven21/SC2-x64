#include "orig32.h"
#include "../viewlayout_fixture.h"

namespace mauitest {
struct Original {
    static inline U storage[0x900/4],camera[1],world[0x540/4],viewTable[12],cameraTable[34];
    static inline U view=P(storage)+0x100;
    static inline float values[4],current[4],distance;
    static inline bool reset;
    static U& Word(U address) { return *reinterpret_cast<U*>(address); }
    static unsigned char& Byte(U address) { return *reinterpret_cast<unsigned char*>(address); }
    static float __stdcall Get(U address) {
        constexpr U keys[]{0xe8,0xc0,0x98,0x84};
        for (U i=0;i<4;++i) if (address==view-keys[i]) return values[i];
        std::abort();
    }
    static U __thiscall Current(U self) { Check(self==view);return P(camera); }
    static void __thiscall SetViewport(U self,const float* start,const float* size) {
        Check(self==P(camera));
        std::memcpy(current,start,8);
        std::memcpy(current+2,size,8);
    }
    static void __thiscall GetViewport(U self,float* start,float* size) {
        Check(self==P(camera));
        std::memcpy(start,current,8);
        std::memcpy(size,current+2,8);
    }
    static float __thiscall Distance(U self) { Check(self==P(camera));return distance; }
    static void __thiscall Reset(U self) { Check(self==P(camera));reset=true; }
    static void __cdecl Log(const char* fmt,double x,double y) {
        Check(!std::strcmp(fmt,"Resize: Reticle now at (%f,%f)"));
        std::printf(fmt,x,y);
    }
    Original() {
        Word(view)=P(viewTable);
        Word(view+4)=P(camera);
        Word(view+0x678)=P(world);
        camera[0]=P(cameraTable);
        viewTable[4]=P((void*)Current);
        cameraTable[3]=P((void*)SetViewport);
        cameraTable[4]=P((void*)GetViewport);
        cameraTable[20]=P((void*)Distance);
        cameraTable[33]=P((void*)Reset);
        HookJump(0x980340,(void*)Get);
        HookJump(0xb7d2b0,(void*)Log);
    }
    void Begin(bool pending) {
        Byte(view+0x70e)=pending;
        reset=false;
        world[0x528/4]=Bits(-3.5f);
        world[0x52c/4]=Bits(7.25f);
        Check(!(Call(0xc1d040,{0,view})&255));
    }
    void Apply(const Geometry& t) {
        values[0]=t.x;values[1]=t.y;values[2]=t.width;values[3]=t.height;
        Byte(0x18ca540)=t.joystick;
        Byte(view+0x708)=t.update;
        Byte(0x18cad41)=t.free;
        Word(0x151de3c)=Bits(t.threshold);
        distance=t.distance;
        Call(0xc20740,{0,view});
        for (U k=0;k<4;++k) Check(Word(view+8+k*4)==Bits(current[k]));
        View(current[0],current[1],current[2],current[3],
             Float(world[0x528/4]),Float(world[0x52c/4]),Byte(view+0x70e),reset);
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return mauitest::LayoutCases<mauitest::Original>(argc,argv);
}
