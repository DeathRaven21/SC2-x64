#include "statvalues.h"
#include "display_fixture.h"
#include "../gameapplication_fixture.h"

namespace gameapp {
static U& At(U a) { return *reinterpret_cast<U*>(a); }
static auto& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
static stats32::Text& Text(U a) { return *reinterpret_cast<stats32::Text*>(a); }
static unsigned char window[0x17c]{};
static display32::Head32 heads[2]{};
static display32::Context32 mode{};
static U table[3]{},renderer=P(table);
static display32::Context32* __thiscall Current(U self) {
    Check(self==P(&renderer));
    ++contexts;
    return &mode;
}
static void VerifyNames(U object,bool derived) {
    U slots=At(object);
    Check(slots==(derived?0x13b6100u:0x13b6120u));
    const bool fallback=Call(At(slots+4),{0,object},{1,2})&255;
    bool blocked=false;
    if (!derived) blocked=Call(At(slots+24),{0,object})&255;
    Names(Text(object+4).c_str(),Text(object+0x20).c_str(),At(object+0x3c),fallback,blocked);
}

struct Original {
    U app=0,ring=0,storage[0x98/4]{};
    bool heap=false;
    Original() {
        HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
        table[2]=P(reinterpret_cast<void*>(Current));
        mode.heads.first=heads;
        mode.heads.last=mode.heads.cap=heads+2;
    }
    void Base(std::string a,std::string b,bool owning) {
        heap=owning;
        U base=heap?Call(0xefe00e,{},{0x40}):P(storage);
        std::memset(reinterpret_cast<void*>(base),0xcc,0x40);
        Check(Call(0xca5040,{},{base,P(a.c_str()),P(b.c_str())})==base);
        a.clear();b.clear();
        VerifyNames(base,false);
        if (heap || clocks&2) Check(Call(At(At(base)),{0,base},{heap})==base);
        else Call(0xca4f70,{0,base});
        if (!heap) Check(!Text(base+4).size && !Text(base+0x20).size);
    }
    void Begin() {
        stats32::Init(Text(0x152b00c),"old");
        stats32::Init(Text(0x152b044),"prior-game-directory");
        stats32::Init(Text(0x152b060),"prev");
        std::memset(reinterpret_cast<void*>(0x18ca658),0,16);
        app=heap?Call(0xefe00e,{},{sizeof(storage)}):P(storage);
        std::memset(reinterpret_cast<void*>(app),0xcc,sizeof(storage));
        Check(Call(0xc9a1b0,{},{app})==app);
        VerifyNames(app,true);
        std::int64_t ticks;
        std::memcpy(&ticks,reinterpret_cast<void*>(app+0x58),sizeof(ticks));
        State(At(app+0x44),Byte(app+0x48),Byte(app+0x49),At(app+0x4c),At(app+0x50),
              Byte(app+0x54),ticks,At(app+0x94),reinterpret_cast<unsigned char*>(0x18ca658));
        Directories(stats32::Take(Text(0x152b00c)),stats32::Take(Text(0x152b044)),
                    stats32::Take(Text(0x152b060)));
        ring=app+0x60;
        Check(!At(ring+0x28) && !At(ring+0x2c));
    }
    void Activate(bool graphics,bool fullscreen,bool present,bool active) {
        At(0x18f3238)=graphics?P(&renderer):0;
        heads[0].fullscreen=fullscreen;
        heads[1].fullscreen=!fullscreen;
        At(app+0x4c)=present?P(window):0;
        window[0x17b]=active;
        Keys(Call(At(At(app)+24),{0,app})&255);
    }
    void Push(float f) {
        Regs args{0,ring};
        args.xmm0=floats::Bits(f);
        Call(0xca29a0,args);
        U size=(At(ring+0x2c)+10-At(ring+0x28))%10;
        Check(size);
        Sample(size,CallSSE(0xca29e0,{0,ring}));
    }
    void End(unsigned i) {
        if (i&2) {
            if (i&4) Call(0xc9e950,{},{ring});
            else Call((i&8)?0xca2a50:0xca2da0,{0,ring});
            Check(!At(ring+0x28) && !At(ring+0x2c));
            if (i&4) Check(Call(0xc9e910,{},{ring})==ring);
            Push(.25f);
        }
        if (heap || i&16) Check(Call(At(At(app)),{0,app},{heap})==app);
        else Call(0xc9e9c0,{},{app});
        if (!heap) Check(!At(ring+0x28) && !At(ring+0x2c) && !Text(app+4).size && !Text(app+0x20).size);
    }
};
} // namespace gameapp

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return gameapp::Run<gameapp::Original>(argc,argv);
}
