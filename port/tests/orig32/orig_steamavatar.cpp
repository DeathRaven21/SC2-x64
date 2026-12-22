#include "bvser.h"
#include "../steamavatar_fixture.h"

namespace steamavatar {
static U friends[9]{},utils[7]{},connection=P(friends),images=P(utils);
static U __cdecl Friends() { return P(&connection); }
static U __cdecl Utils() { return P(&images); }
static int __thiscall Image(U,Id user,int mode) { return Avatar(user,mode); }
static bool __thiscall Bounds(U,int index,U* w,U* h) { return Size(index,*w,*h); }
static bool __thiscall Pixels(U,int index,char* out,int bytes) { return Fill(index,out,bytes); }
static void Prepare() {
    SetImport(0x10c5b20,(void*)Friends);
    SetImport(0x10c5b4c,(void*)Utils);
    friends[8]=P((void*)Image);
    utils[5]=P((void*)Bounds);
    utils[6]=P((void*)Pixels);
}
struct Original {
    void Load() {
        unsigned char owner[0x370]{};
        owner[0x359]=t.Active();
        U buffer[4]{},w=3,h=5;
        Call(0xb5abb0,{0,3},{P(buffer),P("abc")});
        Id id=t.User();
        bool ok=Call(0xb06390,{0,P(&h),P(&w)},{P(owner),P(buffer),U(id),U(id>>32)})&255;
        Result(ok,w,h,reinterpret_cast<char*>(buffer[2]),buffer[3]-buffer[2]);
        Call(0x42fcf0,{P(buffer)});
    }
};
} // namespace steamavatar
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    steamavatar::Prepare();
    return steamavatar::Run<steamavatar::Original>(argc,argv);
}
