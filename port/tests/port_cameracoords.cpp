#include "camerafocus_native.h"
#include "cameracoords_fixture.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
#include "map_bdf.h"

namespace camfocus {
struct Coordinates64 : Driver {
    using Driver::Driver;
    void Start(const Trial& t) {
        // Install the optional higher pick plane through an in-memory map section.
        mapbdf::Reader reader;
        auto& data=mapbdf::payload;
        data.assign(64,0);
        std::memcpy(data.data(),"MFDB",4);
        Put(data,4,7);Put(data,28,1);
        Bytes raw(0xec,0);
        Put(raw,0x30,U(terrain.HasWater()));
        Put(raw,0xd8,floats::Bits(1.25f));
        Put(raw,0xe8,floats::Bits(t.point.y));
        AppendStoredBody(data,raw);
        gpg::Bdf file(reader);
        std::int64_t ticks=0;
        unsigned read=0;
        if (file.Load("entry.win.bdf",ticks,read)!=gpg::Bdf::Ok || !terrain.ReadWater(file)) std::abort();
        c.SetOrthographic(t.controller);
        Print(U(c.IsOrthographic()));
        std::printf("%s ",c.Name());
        c.tracking.name="test-world-camera-with-a-long-name";
        std::printf("%s ",c.Name());
        c.View().SetFPS(4.f/3.f);
        c.View().SetLookAt({71,43,89},{64,0,64},{0,1,0});
        c.lockFocus=true;
        c.lockFov=true;
        c.goal=t.point;
        c.AdvanceMouse(terrain,0);
        if (t.n%19==0) c.SetAngles(t.yaw,0);
        c.goal=t.point+Vector3{2,3,4};
        c.lockFocus=t.lockFocus;
    }
    void Mode(const char* name) {
        c.SetAccMode(name);
        Print(c.tracking.easing);
    }
    void Hit(float x,float y,bool elevated) {
        Print(c.ScreenToWorld({x,y},elevated));
    }
    void Absolute(bool value) {
        c.SetAbsoluteCoords(value);
        Print(U(c.lockFocus));
        Print(c.Focus());Print(c.Distance());Print(c.TargetDistance());
    }
    void Target() {
        Print(c.Target());Print(c.TargetBounds());
    }
};
} // namespace camfocus

int main(int argc,char** argv) {
    Moho::CameraImpl unbound(1,1);
    if (Moho::HasCoordinates(unbound.ScreenToWorld({},true))) std::abort();
    return camfocus::Run<Moho::HeightMap>(argc,argv,[](const auto& t,const auto& map) {
        camfocus::Coordinates64 d(t,map);
        camfocus::Coordinates(d,t);
    });
}
