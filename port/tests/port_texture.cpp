#include "texture_fixture.h"

static void Apply(const Rect2i& rect,U flags,U n,U stage,bool byRecord) {
    TextureContext ctx;
    ctx.type=1;
    ctx.levels=desc.MipLevels;
    TextureAccess9 a(ctx,&d9,&tex9);
    TextureAccess10 b(ctx,&d10,&tex10);
    floats::Print(a.GetContext().type);
    floats::Print(b.GetContext().levels);
    auto x=a.Lock(n,rect,flags);
    auto y=b.Lock(n,rect,flags);
    Print(x); Print(y); Print(b.LastLock(n));
    std::printf("%d,%u",a.Locked(),a.LockedLevel());
    bool u=byRecord ? a.Unlock(x) : a.Unlock(n);
    bool v=byRecord ? b.Unlock(y) : b.Unlock(n);
    std::printf("%d%d%d,%u",u,v,a.Locked(),a.LockedLevel());
    Print(b.LastLock(n));
    a.Bind(stage);
    b.Bind(stage);
}
#include "texture_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 100); }
