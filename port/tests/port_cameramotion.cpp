#include "camerafocus_native.h"
#include "cameramotion_fixture.h"

namespace camfocus {
struct Motion : Driver {
    float now;
    Motion(const Trial& t,const HeightMap& map) : Driver(t,map),now(t.Time()) {
        c.tracking.clock=[this] { return now; };
        c.tracking.easing=t.n%3;
        c.tracking.pose=[](const UserEntity& entity,float fraction,int) {
            return draw::Pose{{1,0,0,0},entity.mPosition-delta+delta*fraction};
        };
    }
    void Frame(float time,float fraction,float elapsed) {
        now=time;
        c.Advance(terrain,fraction,elapsed);
        Report();
        Print(c.tracking.delay);Print(U(c.tracking.waiting));Print(U(c.resetting));
    }
};
} // namespace camfocus

int main(int argc,char** argv) {
    return camfocus::Run<Moho::HeightMap>(argc,argv,[](const auto& t,const auto& map) {
        camfocus::Motion d(t,map);
        camfocus::Frames(d,t);
    });
}
