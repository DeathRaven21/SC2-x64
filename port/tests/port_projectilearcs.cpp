#include "projectileview_native.h"
#include "projectilearcs_fixture.h"

namespace projectileview {
struct Host : Scene {
    draw::ProjectileTrails arcs;
    void Step(const View& v) {
        Apply(v);
        draw::ProjectileIndicatorSettings s;
        s.trails=v.enabled;
        s.trailColor=int(v.color);
        s.halfWidth=v.halfWidth;
        s.sampleInterval=v.interval;
        arcs.Draw(target,*frame,camera,v.fraction,s);
        Print(U(arcs.Items().size()));
        for (const auto& [id,track]:arcs.Items()) {
            Check(!track.active);
            Record(id,U(track.counter),track.visible,U(track.samples.size()),
                   U(track.samples.capacity()),track.samples.begin());
        }
    }
};
} // namespace projectileview

int main(int argc,char** argv) { return projectileview::Run<projectileview::Host>(argc,argv); }
