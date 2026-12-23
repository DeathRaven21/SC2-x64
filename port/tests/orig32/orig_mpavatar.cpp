#include "frontend_scene.h"
#include "../mpavatar_fixture.h"

namespace mpavatar {
using frontend32::Word;
using frontend32::Byte;
static U friends[9]{},utils[7]{},connection=P(friends),images=P(utils);
static U ops[15]{},methods[18]{},pool=P(methods),vt[9]{},sheet=P(vt),refs[]{0,1,1};
static U __cdecl Friends() { return P(&connection); }
static U __cdecl Utils() { return P(&images); }
static int __thiscall Image(U,Id user,int mode) { return Avatar(user,mode); }
static bool __thiscall Bounds(U,int index,U* w,U* h) { return Size(index,*w,*h); }
static bool __thiscall Pixels(U,int index,char* out,int bytes) { return Fill(index,out,bytes); }
static U __cdecl Device() { return 0x18f9760; }
static U __thiscall Resources(U) { return P(&pool); }
static U* __thiscall LoadTexture(U,U* out,const char*,U watcher,U fallback) {
    Verify(!watcher && !fallback);
    out[0]=out[1]=0;
    return out;
}
static U* __thiscall CreateTexture(U,U* out,U w,U h,U format) {
    Create(w,h,format);
    out[0]=P(&sheet);
    out[1]=P(refs);
    ++refs[1];
    return out;
}
static bool __thiscall Begin(U,U* pitch,void** out) { return Lock(*pitch,*out); }
static bool __thiscall End(U) { return Unlock(); }
static void Prepare() {
    bvser32::Redirect();
    SetImport(0x10c5b20,reinterpret_cast<void*>(Friends));
    SetImport(0x10c5b4c,reinterpret_cast<void*>(Utils));
    friends[8]=P(reinterpret_cast<void*>(Image));
    utils[5]=P(reinterpret_cast<void*>(Bounds));
    utils[6]=P(reinterpret_cast<void*>(Pixels));
    Word(0x18f9760)=P(ops);
    ops[14]=P(reinterpret_cast<void*>(Resources));
    methods[10]=P(reinterpret_cast<void*>(LoadTexture));
    methods[17]=P(reinterpret_cast<void*>(CreateTexture));
    vt[6]=P(reinterpret_cast<void*>(Begin));
    vt[8]=P(reinterpret_cast<void*>(End));
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    Call(0xb25990,{0});
}
struct Original {
    void Apply() {
        unsigned char owner[0x370]{};
        Word(0x18f207c)=P(owner);
        owner[0x359]=Active();
        frontend32::Control image;
        image.Flag(0x78)=Visible();
        auto& path=*reinterpret_cast<stats32::Text*>(image.Address()+0x84);
        stats32::Init(path,"prior");
        U player[41]{};
        Call(0xa99820,{},{P(player)});
        player[0]=U(User());
        player[1]=U(User()>>32);
        Byte(P(player)+0x29)=Faction();
        Byte(P(player)+0x2a)=Custom();
        Regs regs{0,Provided()?image.Address():0};
        call_orig(0xca6b30,&regs,player,41);
        Result(image.Flag(0x78),path.c_str());
        if (image.data[0xa0/4]) {
            Verify(image.data[0xa4/4]==P(refs) && refs[1]==2);
            --refs[1];
        }
        Verify(refs[1]==1);
        stats32::Take(path);
        Word(0x18f207c)=0;
    }
};
} // namespace mpavatar
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    mpavatar::Prepare();
    return mpavatar::Run<mpavatar::Original>(argc,argv);
}
