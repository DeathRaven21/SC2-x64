#pragma once
#include "mousepick_fixture.h"
#include "../src/moho/MauiMouse.h"
#include "../src/moho/UIScene.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"

namespace mousepick {
using namespace Moho;
inline MauiMouseEvent Mouse(Sample s) {
    return {MauiMouseMessage(s.message),s.x,s.y,bool(s.flags&8),bool(s.flags&16),bool(s.flags&32),
            bool(s.flags&2),bool(s.flags&1),bool(s.flags&4),s.wheel,s.delta,s.skipped};
}
struct Layers {
    ui::Scene scenes[count];
    std::vector<ui::Scene*> stack;
    Layers() {
        for (auto& scene:scenes) {
            uiscene::Memory io;
            io.data=uiscene::Generate(perLayer);
            File f(io);
            std::int64_t start=0;
            unsigned bytes=0;
            Check(!f.Load("ui",start,bytes) && scene.Load(f));
            Check(scene.Layers().size()==perLayer);
        }
        Count(count);
    }
    void Count(U n) {
        stack.clear();
        for (U i=0;i<n;++i) stack.push_back(&scenes[i]);
    }
    ui::Element* Element(U i) { return scenes[i/perLayer].Layers()[i%perLayer]; }
    int Id(ui::Element* e) {
        if (!e) return -1;
        for (U i=0;i<count*perLayer;++i) if (Element(i)==e) return int(i);
        std::abort();
    }
    void SetLayer(U i,bool visible,bool active) { scenes[i].visible=visible;scenes[i].active=active; }
    void Set(U id,Box b) {
        auto* e=Element(id);
        e->rect={b.x0,b.y0,b.x1,b.y1};
        e->visible=b.visible;e->skipHit=b.skip;e->secondary=b.secondary;
    }
    int Pick(int x,int y,bool secondary) { return Id(ui::PickSceneControl(stack,x,y,secondary)); }
    void Classify(Sample sample) {
        auto m=Mouse(sample);
        Check(m.Modifiers()==sample.flags);
        std::printf("%d ",m.GetButton());
        for (int j=-2;j<=4;++j)
            std::printf("%d%d%d%d%d",m.ButtonDClick(j),m.ButtonDown(j),m.ButtonUp(j),m.Button(j),m.IsButtonDown(j));
    }
};
} // namespace mousepick
