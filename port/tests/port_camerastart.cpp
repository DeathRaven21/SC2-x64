#include "../src/moho/CameraStartup.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "camerastart_fixture.h"

namespace camfocus {
using namespace Moho;
struct Initial {
    STIMap map;
    CameraImpl camera;
    Initial(const InitialView& t,const HeightMap& heights) : map(heights),camera(t.size,t.size) {
        if (t.partial) map.SetPlayableArea({12,10,t.size-28,t.size-36});
        map.SetWater(t.wet,5.f);
    }
    void Check(const InitialView& t) {
        ConfigureWorldCamera(camera,map,{t.x,t.y},{t.width,t.height},
                             t.range>0 ? &t.focus : nullptr,t.range);
        const auto& eye=camera.View();
        Print(camera.Distance());Print(camera.Fov());Print(camera.Pitch());Print(camera.Yaw());
        Print(camera.Focus());Print(camera.goal);Print(camera.EyeRange());
        Print(eye.pose);Print(eye.origin);Print(eye.size);
        Print(eye.matrices.projection);Print(eye.matrices.viewProjection);
        Print(eye.Project(t.focus));
    }
};
} // namespace camfocus

int main(int argc,char** argv) {
    return camfocus::Start<Moho::HeightMap>(argc,argv,[](const auto& t,const auto& map) {
        camfocus::Initial d(t,map);
        d.Check(t);
    });
}
