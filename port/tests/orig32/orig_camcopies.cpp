#include "driver_camera.h"
#include "bvser.h"
#include "../camcopies_fixture.h"

namespace camcopies {
struct Original {
    using View=driverinput::Camera;
    U pointers[4]{},views[4]{};
    U values[20]{};
    ~Original() {
        Call(0x9c6690,{0,0,0,0,P(pointers)});
        Call(0x873490,{0,0,0,0,P(views)});
    }
    void Insert(View& v,U j,U at,U index) {
        values[j]=j+1;
        U value=P(values+j);
        U p=index==j ? P(&value) : pointers[1]+index*4;
        Call(0x9c7df0,{p},{P(pointers),pointers[1]+at*4});
        U it=0;
        U source=index==j ? P(&v) : views[1]+index*sizeof(View);
        Check(Call(0x9c6810,{0,0,0,0,0,P(views)},{P(&it),views[1]+at*sizeof(View),source})==P(&it));
        Check(it==views[1]+at*sizeof(View));
        Print(U((views[3]-views[1])/sizeof(View)));Print((pointers[3]-pointers[1])/4);
        Print(reinterpret_cast<View*>(it)->pose.position);
    }
    void Report(U n,U i) {
        Check((pointers[2]-pointers[1])==n*4 && (views[2]-views[1])==n*sizeof(View));
        U shadow[4]{};
        for (U copy:{0x9c6400,0x9c65d0}) {
            Check(Call(copy,{},{P(shadow),P(pointers)})==P(shadow));
            Check((shadow[2]-shadow[1])/4==n);
            Print((shadow[3]-shadow[1])/4);
            for (U j=0;j<n;++j) Print(bvser32::Word(bvser32::Word(shadow[1]+j*4)));
            U release=copy==0x9c6400?(i%2?0x9c64c0:0x9c6f10):(i%2?0x9c6690:0x9c70c0);
            Call(release,{0,0,0,0,P(shadow)});
            Check(!shadow[1] && !shadow[2] && !shadow[3]);
        }
        Check(Call(0x9c5b00,{},{P(shadow),P(views)})==P(shadow));
        Print(U((shadow[3]-shadow[1])/sizeof(View)));
        for (U j=0;j<n;++j) {
            const auto& a=reinterpret_cast<View*>(views[1])[j];
            auto& b=reinterpret_cast<View*>(shadow[1])[j];
            Check(a.local.planes.mStart!=b.local.planes.mStart);
            Check(a.world.equations.mStart!=b.world.equations.mStart);
            ShowCopy(b);
        }
        Call(0x873490,{0,0,0,0,P(shadow)});
    }
};
} // namespace camcopies

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return camcopies::Cases<camcopies::Original>(argc,argv);
}
