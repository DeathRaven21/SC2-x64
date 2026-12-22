#include "orig32.h"
#include "../movieframes_fixture.h"

namespace movieframes {
static U deviceTable[15],resourcesTable[21],textureTable[9],movieTable[3];
static U resources[1],sheets[6][2];
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static U __cdecl Device() { return 0x18f9760; }
static U __thiscall Resources(U p) { Check(p==Device()); return P(resources); }
static U* __thiscall Make(U p,U* out,U w,U h,U format,U usage,U alternate) {
    Check(p==P(resources) && created<6);
    auto& sheet=planes[created];
    sheet.Init(w,h,format,usage,alternate);
    out[0]=fail==sheet.index+1?0:P(sheets[sheet.index]);
    out[1]=0;
    return out;
}
static U* __thiscall Texture(U* self,U* out) {
    out[0]=planes[self[1]].Ready()?1:0;
    out[1]=0;
    return out;
}
static float* __thiscall Size(U* self,float* out) {
    auto& state=planes[self[1]];
    state.Size();
    out[0]=float(state.w);
    out[1]=float(state.h);
    out[2]=1;
    return out;
}
static bool __thiscall Lock(U* self,U* pitch,void** pixels) {
    return planes[self[1]].Lock(*pitch,*pixels);
}
static bool __thiscall Unlock(U* self) {
    planes[self[1]].Unlock();
    return true;
}
static void __thiscall Update(U p,U* src,U owner,U* dst,U other) {
    Check(p==P(resources) && !owner && !other);
    Transfer(src[1],dst[1]);
}
static void __thiscall Close(U* self) {
    std::memset(self+5,0,48);
}
static void __thiscall Frame(U codec,U* p,U* info,U error) {
    Check(codec==109 && error==0x1689270);
    for (unsigned i=0;i<16;++i) Check(!info[i]);
    for (U i=0;i<3;++i) {
        if (FailLock(i*2+1)) { Trace('F',i); continue; }
        Copy(i,reinterpret_cast<void*>(p[3*i]),p[3*i+1],p[3*i+2]);
    }
}
struct Original {
    U movie[0xcc/4]{};
    U p=P(movie);
    Original() {
        movie[0]=P(movieTable);
        movie[0x64/4]=Width();
        movie[0x68/4]=Height();
        movie[0xb8/4]=109;
    }
    bool Create() { return (Call(0xa71f50,{},{p})&255)!=0; }
    void Event(U type) { Call(0xa72fe0,{0,p+4},{P(&type)}); }
    void Lost() { Event(1); }
    void Reset() { Event(0); }
    void Upload() { Call(0xa72cc0,{p}); }
    bool Visible() { return movie[5]!=0; }
    void Query() {
        Trace('i',movie[0xb0/4]);Trace('r',movie[0xb4/4]);Trace('l',movie[0xac/4]);
        for (U i=0;i<3;++i) {
            U result[2]{};
            Check(Call(0xa72c10+i*0x30,{0,p},{P(result)})==P(result));
            Check(!result[1]);
            Trace('p',result[0]?Word(result[0]+4)+1:0);
        }
    }
};
static void Prepare() {
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0xf535a0,reinterpret_cast<void*>(Frame));
    Word(0x1937314)=1;
    Word(0x18f9760)=P(deviceTable);
    deviceTable[14]=U(Resources);
    resources[0]=P(resourcesTable);
    resourcesTable[19]=U(Make);
    resourcesTable[20]=U(Update);
    textureTable[1]=U(Size);
    textureTable[5]=U(Texture);
    textureTable[6]=U(Lock);
    textureTable[8]=U(Unlock);
    movieTable[2]=U(Close);
    for (U i=0;i<6;++i) {
        sheets[i][0]=P(textureTable);
        sheets[i][1]=i;
    }
}
} // namespace movieframes
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    movieframes::Prepare();
    return movieframes::Run<movieframes::Original>(argc,argv);
}
