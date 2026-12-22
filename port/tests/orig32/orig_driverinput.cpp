#include "driver_orders.h"
#include "frustum.h"
#include "bvser.h"
#include "../driverinput_fixture.h"

namespace driverinput {
using clients::W;
struct Camera {
    planes32::Pose pose{};
    struct { gpg::Matrix4 projection,view,viewProjection; } matrices{};
    gpg::Matrix4 inverse[3]{};
    U spare=0;
    planes32::Frustum local,world;
    float lod=1;
    gpg::Vector4 width{},scaled{},pixel{};
    struct Point { float x,y; } origin{},size{};
    U tail=0;
};
static_assert(sizeof(Camera)==0x568);
struct Original {
    local32::Driver driver{0,123};
    U p=driver.Address(),input=p+0xc8,snapshot[16]{},published[16]{};
    static int __stdcall Signal(U event) { Check(event==123);++signals;return 1; }
    Original() {
        SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
        for (U a:{input,P(snapshot),P(published)}) Call(0x873510,{a});
    }
    ~Original() {
        for (U a:{input,P(snapshot),P(published)}) Call(0x8696d0,{0,0,0,0,a});
    }
    void Begin(const Sample& s) {
        signals=0;
        clients::ticks=s.now;
        driver.Set(s.trial,s.epoch,s.trial%7 ? 0:0x76543210);
        Call(0x869000,{0,p},{s.flag});
        Call(0x868f60,{0,p},{U(s.focus)});
        U ids[10]{},pos[2]{};
        Call(0x402ec0,{0,P(ids+2)});
        for (U i=0;i<s.trial%5;++i) Call(0x404650,{0,0,0,0,2+191*i,P(pos)},{P(ids+2)});
        Regs regs{};
        regs.ecx=p;
        call_orig(0x869210,&regs,ids,10); // consumes the by-value selection
    }
    void Update(const Sample& s,U step) {
        if (step>0 && step!=2) driver.Set(s.trial,s.epoch,0);
        Camera cameras[4];
        for (U i=0;i<s.count;++i) Configure(cameras[i],i,s,step);
        U list[]{0,P(cameras),P(cameras+s.count),P(cameras+4)};
        Call(0x869070,{0,p},{P(list)});
        Check(!W(p+0x30));
        std::printf(" %u/",signals);
        floats::Print(driver.Pending());
    }
    void Capture() {
        Check(Call(0x86c5d0,{input,0,0,0,P(snapshot)})==P(snapshot));
        Check(Call(0x86c5d0,{P(snapshot),0,0,0,P(published)})==P(published));
        Check(Call(0x86e2e0,{P(snapshot)+4},{P(snapshot)+4})==P(snapshot)+4);
        U size=(published[3]-published[2])/sizeof(Camera);
        std::printf("%d/%u/%u/%u/%u ",int(published[0]),published[5]&255,size,
                    (published[4]-published[2])/sizeof(Camera),Call(0x4012e0,{},{P(published+8)}));
        for (U i=0;i<size;++i) Show(reinterpret_cast<Camera*>(published[2])[i]);
        U temp[4]{};
        Call(0x873340,{P(temp)});
        Call(0x86e2e0,{P(temp)},{P(published)+4});
        if (size) {
            for (U copy:{0x870950,0x870ad0}) {
                alignas(Camera) unsigned char storage[sizeof(Camera)]{};
                Call(copy,{0,temp[1]},{P(storage)});
                const auto& camera=*reinterpret_cast<const Camera*>(storage);
                auto& source=*reinterpret_cast<const Camera*>(temp[1]);
                Check(camera.local.planes.mStart!=source.local.planes.mStart);
                Check(camera.world.planes.mStart!=source.world.planes.mStart);
                Show(camera);
                Call(0x873370,{0,0,0,0,0,P(storage)});
                Call(copy,{0,temp[1]},{0});
            }
            U row=Call(0x873590,{2},{temp[1]+0x9c});
            Check(row==temp[1]+0xbc && (Call(0x873540,{0,row,row})&255));
            Call(0x873370,{0,0,0,0,0,temp[1]});
            Call(0x8733d0,{0,0,0,0,0,temp[1]});
        }
        Call(size%2 ? 0x873490:0x8734d0,{0,0,0,0,P(temp)});
        Check(!temp[1] && !temp[2] && !temp[3]);
    }
};
} // namespace driverinput
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    clients::Init();
    return driverinput::Cases<driverinput::Original>(argc,argv);
}
