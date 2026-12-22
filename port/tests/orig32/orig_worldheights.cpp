#include "model_sight.h"
#include "bvser.h"
#include "height_map.h"
#include "frustum.h"
#include "../worldheights_fixture.h"

namespace worldheights {
using bvser32::Word;
struct Original : modelsight::Original {
    terrain32::Map source{side,side},target{side,side};
    U map[0x1578/4]{P(&target)},self=Call(0xa970c0),registry=Call(0x9c12a0);
    U previous[3]{},oldPlayer=Word(0x18ca63c);
    struct View { U prefix[0x360/4]{};planes32::Frustum world; } view;
    U slots[21]{},camera[3]{P(slots),P(&view),0},entry=P(camera);
    static const char* __thiscall Name(U*) { return "WorldCamera"; }
    static U __thiscall Eye(U* camera) { return camera[1]; }
    static float __thiscall Distance(U* camera) { return floats::FromBits(camera[2]); }
    explicit Original(const modelsight::Sample& sample):modelsight::Original(sample) {
        std::fill_n(target.Data(),(side+1)*(side+1),0);
        target.UpdateRanges({0,0,side,side});
        Call(0x49e170,{0,0,0,0,P(&target)},{0,0,side,side});
        Word(self+4)=P(map);
        slots[1]=P(reinterpret_cast<void*>(Name));
        slots[2]=P(reinterpret_cast<void*>(Eye));
        slots[20]=P(reinterpret_cast<void*>(Distance));
        Word(0x18ca63c)=P(player);
        std::memcpy(previous,reinterpret_cast<void*>(registry+4),sizeof previous);
    }
    ~Original() {
        std::memcpy(reinterpret_cast<void*>(registry+4),previous,sizeof previous);
        Word(0x18ca63c)=oldPlayer;
        Word(self+4)=0;
        Call(0xa96f00,{0,self},{1});
    }
    bool Visible(U which,Rect area) {
        return Call(0xaa2cf0,{P(&area)},{list[which]})&255;
    }
    void Queue(Rect r) { Call(0xa96150,{0,self},{P(&r)}); }
    void Limit(float distance) { Word(0x15265a4)=floats::Bits(distance); }
    void Apply(bool active,float distance,gpg::Plane* planes,U count,bool observer) {
        auto& f=view.world;
        f.Reset();
        if (count) f.planes.InsertRange(f.planes.mStart,planes,planes+count);
        f.Rebuild();
        camera[2]=floats::Bits(distance);
        Word(registry+4)=P(&entry);
        Word(registry+8)=Word(registry+12)=P(&entry)+4*U(active);
        if (observer) player[0x4c0/4]=~0u;
        Call(0xa96190,{0,self},{P(&source)});
    }
    void Trace() {
        worldheights::Trace(target);
        U head=Word(self+0x1f0);
        Print(Word(self+0x1f4));
        for (U p=Word(head);p!=head;p=Word(p)) Print(*reinterpret_cast<Rect*>(p+8));
    }
};
} // namespace worldheights

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0}) Call(f);
    return worldheights::Run<worldheights::Original>(argc,argv);
}
