#include "../src/moho/ShadowCamera.h"
#include "shadowcamera_fixture.h"

namespace camera_case {
using namespace Moho::draw;
struct Native {
    void Apply(const Sample& test) {
        Camera camera;
        Configure(camera,test);
        shadow::LightView view;
        view.Set(camera,test.sun);
        auto& volume=view.Volume();
        Print(U(volume.planes.size()));
        for (const auto& p:volume.planes) Print(p);
        std::vector<shadow::Caster> casters;
        for (auto& o:test.items)
            casters.push_back({{o.center,{o.axis[0],o.axis[1],o.axis[2]},o.extent},o.radius});
        shadow::Projection out;
        shadow::Settings settings;
        settings.quality=shadow::Quality::Select(test.fidelity);
        settings.clip=test.clip;
        settings.fitPercent=test.fit;
        settings.depthOverride=test.span;
        bool result=view.Fit(camera,test.depth,test.distance,test.maximum,settings,casters,out);
        for (auto i:out.indices) Print(i);
        Print(U(result));
        Print(out.render);
        Print(out.sample);
        Print(out.ortho);
        Print(out.compare);
    }
};
}
int main(int argc,char** argv) {
    return camera_case::Exercise<camera_case::Native>(argc>1 ? std::atoi(argv[1]) : 256);
}
