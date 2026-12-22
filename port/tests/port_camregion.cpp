#include "camera_region_native.h"

int main(int argc,char** argv) {
    using namespace camregion;
    // The fifth level here is five cells wide. The next stored
    // grid has two columns even when the dirty region rounds to three.
    HeightMap uneven(160,128);
    for (int z=0;z<uneven.Height();++z)
        for (int x=0;x<uneven.Width();++x)
            uneven.Data()[z*uneven.Width()+x]=std::uint16_t(1+x+z);
    uneven.UpdateRanges({0,0,160,128});
    Check(uneven.GetLevel(5).width==5 && uneven.GetLevel(6).width==2);
    Check(uneven.Range(4,3,5).high==289 && uneven.Range(1,1,6).high==257);
    Check(uneven.Range(0,0,8).low==1 && uneven.Range(0,0,8).high==257);
    return Run<Native>(argc,argv);
}
