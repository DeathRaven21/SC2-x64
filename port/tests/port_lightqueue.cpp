#include "lightqueue_fixture.h"
#include "../src/moho/SimFrame.h"
#include <stdexcept>

namespace lightqueue {
Moho::DynamicLight Convert(const Light& v) {
    return {v.handle,v.id,{v.x,v.y,v.z},{v.dx,v.dy,v.dz},v.radius,v.index,
            v.fadeIn,v.duration,v.fadeOut,{v.entity},v.bone};
}
struct Native {
    decltype(Moho::SimFrame::mNewLights) lists[2];
    void Copy(U sequence,U count) {
        std::vector<Moho::DynamicLight> src;
        src.reserve(11);
        for (U i=0;i<count;++i) src.push_back(Convert(Source(sequence,i)));
        auto dst=Moho::CopyDynamicLights(src);
        Check(dst.size()==count && dst.capacity()==count);
        for (auto& light:dst) Show(light);
        decltype(dst){}.swap(dst);
        Check(dst.empty() && !dst.capacity());
    }
    void Begin(U k,U room) { lists[k].reserve(room); }
    void Push(U k,Light v) { lists[k].push_back(Convert(v)); }
    void Assign(U to,U from) { Check(&(lists[to]=lists[from])==lists+to); }
    void Insert(U at,U source,Light v) {
        auto& list=lists[0];
        auto item=Convert(v);
        auto pos=list.insert(list.begin()+at,source==list.size()?item:list[source]);
        Check(pos==list.begin()+at);
        Out(pos->id);
    }
    void Clear(U k) {
        auto& list=lists[k];
        auto data=list.data();
        auto cap=list.capacity();
        list.clear();
        Check(list.data()==data && list.empty() && list.capacity()==cap);
    }
    void Dump(U k) {
        Out(U(lists[k].size()));
        for (auto& v:lists[k]) Show(v);
    }
};
} // namespace lightqueue
int main(int argc,char** argv) {
    decltype(Moho::SimFrame::mNewLights) v;
    try { v.reserve(v.max_size()+1);return 3; }
    catch (const std::length_error&) {}
    return lightqueue::Run<lightqueue::Native>(argc,argv);
}
