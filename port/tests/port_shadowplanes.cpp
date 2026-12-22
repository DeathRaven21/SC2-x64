#include "../src/moho/ShadowPlanes.h"
#include "shadowplanes_fixture.h"

namespace volumes {
using namespace Moho::draw;
struct Native {
    shadow::Planes planes;
    shadow::Casters<U> list;
    U records[17]{};
    explicit Native(U reserve) { planes.reserve(reserve); }
    U Capacity() const { return U(planes.capacity()); }
    void Add(U i,const gpg::Plane& plane,bool,bool alias) {
        shadow::InsertPlane(planes,i,alias ? planes.back():plane);
    }
    void DumpVolume() const {
        Frustum volume;
        shadow::SetVolume(volume,planes);
        Volume(volume);
    }
    void Range(U i,const U* a,const U* b) {
        const U* input[20]{};
        for (auto j=a;j!=b;++j) input[j-a]=records+*j;
        list.InsertRange(list.begin()+i,input,input+(b-a));
    }
    void Reserve(U size) { list.reserve(size); }
    void Append(U value) { shadow::AppendCaster(list,records+value); }
    void Dump() const {
        Print(U(list.empty()));
        Print(U(list.size()));
        Print(U(list.capacity()));
        for (auto* record:list) Print(U(record-records));
    }
    void Reset() { list.ResetStorage(); }
    static void Limits() {
        std::allocator<gpg::Plane> allocator;
        auto* block=allocator.allocate(16);
        allocator.deallocate(block,16);
        try { Moho::SimVectorAppendCapacity<16>(0x0fffffffu); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long"));
            return;
        }
        Check(false);
    }
};
} // namespace volumes
int main(int argc,char** argv) { return volumes::Run<volumes::Native>(argc,argv); }
