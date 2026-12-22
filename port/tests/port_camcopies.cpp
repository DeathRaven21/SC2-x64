#include "../src/moho/CameraVector.h"
#include "camcopies_fixture.h"

namespace camcopies {
using namespace Moho;
struct Native {
    using View=draw::Camera;
    std::vector<U*> pointers;
    std::vector<View> views;
    U values[20]{};
    void Insert(View& v,U j,U at,U index) {
        values[j]=j+1;
        InsertCameraEntry(pointers,at,index==j?values+j:pointers[index]);
        auto& item=InsertCameraView(views,at,index==j?v:views[index]);
        Check(&item==&views[at]);
        Print(U(views.capacity()));Print(U(pointers.capacity()));
        Print(item.pose.position);
    }
    void Report(U n,U) {
        Check(views.size()==n && pointers.size()==n);
        for (int pass=0;pass<2;++pass) {
            auto shadow=pointers;
            Print(U(shadow.capacity()));
            for (auto* p:shadow) Print(*p);
        }
        std::vector<View> shadow;
        CopyCameraViews(shadow,views);
        Print(U(shadow.capacity()));
        for (U j=0;j<n;++j) {
            Check(views[j].local.planes.mStart!=shadow[j].local.planes.mStart);
            Check(views[j].world.equations.mStart!=shadow[j].world.equations.mStart);
            ShowCopy(shadow[j]);
        }
    }
};
template<unsigned bytes> void Limit() {
    constexpr auto max=0xffffffffU/bytes;
    Check(SimVectorAppendCapacity<bytes>(max-1)==max);
    bool failed=false;
    try { SimVectorAppendCapacity<bytes>(max); }
    catch (const std::length_error&) { failed=true; }
    Check(failed);
}
} // namespace camcopies

int main(int argc,char** argv) {
    camcopies::Limit<4>();camcopies::Limit<0x568>();
    return camcopies::Cases<camcopies::Native>(argc,argv);
}
