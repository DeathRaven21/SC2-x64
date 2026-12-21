#include "cursor_fixture.h"

struct Image final : Texture, std::enable_shared_from_this<Image> {
    Image() : Texture(TextureContext{}) {}
    TextureLock Lock(U n,const Rect2i& area,U flags) override {
        return LockSource(n,area,flags,weak_from_this().use_count());
    }
    bool Unlock(U level) override { return UnlockSource({2,level,rowPitch,source}); }
    void Bind(U) override { std::abort(); }
};
static void Apply(CursorContext::Point p,int i) {
    CursorContext c(p,std::make_shared<Image>());
    CursorD3D10 cursor({Set,Destroy,Show,Acquire,Drop,MakeDib,Mask,MakeCursor,Remove});
    cursor.Set(c);
    cursor.Apply();
    cursor.Show(i&1);
    if (i&2) {
        c.hotspot={p.y,p.x};
        cursor.Set(c);
    }
    if (i&4) cursor.Reset();
    cursor.Apply();
    cursor.Show(i&8);
    Check(c.texture.use_count()==1);
}
#include "cursor_script.inc"
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 10); }
