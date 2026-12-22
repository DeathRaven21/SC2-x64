#include "cameraentries_fixture.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/CameraVector.h"

namespace cameraentries {
using namespace Moho;
struct Native {
    CameraImpl a{1,1},b{2,2},c{3,3};
    CameraImpl* values[4]{nullptr,&a,&b,&c};
    std::vector<CameraImpl*> list;
    U Size() const { return U(list.size()); }
    U Capacity() const { return U(list.capacity()); }
    U Get(U pos) const {
        for (U i=0;i<4;++i) if (values[i]==list[pos]) return i;
        std::abort();
    }
    void Insert(U pos,U alias,U value) {
        InsertCameraEntry(list,pos,alias<Size() ? list[alias] : values[value]);
    }
    static void Limits() {
        Check(SimVectorAppendCapacity<4>(0x3ffffffe)==0x3fffffff);
        try { SimVectorAppendCapacity<4>(0x3fffffff);Check(false); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace cameraentries
int main(int argc,char** argv) { return cameraentries::Cases<cameraentries::Native>(argc,argv); }