#include "../src/moho/BatchCache.h"
#include "../src/moho/StrategicIcons.h"
#include "../src/moho/SimVectorCount.h"
#include "icontextures_fixture.h"
#include <algorithm>
#include <vector>

namespace icontextures {
using namespace Moho;
using namespace Moho::draw;

// The game resizes the generic palette to eight slots before any lookup.
// Exercise the original grow and shrink paths with the same texture owners,
// then check the prefix visible through the native fixed-size set.
struct Host {
    BatchTextureCache cache;
    IconTexture textures[5];
    std::vector<IconTexture> list;
    explicit Host(U n) {
        for (U i=1;i<=4;++i) textures[i]=cache.Solid(i);
        list.reserve(n);
    }
    U Size() const { return U(list.size()); }
    void Erase(U first,U last) { list.erase(list.begin()+first,list.begin()+last); }
    void Insert(U at,U count,U value) {
        auto need=SimVectorCount<8>(list.size()+count);
        auto cap=list.capacity();
        if (need>cap) list.reserve(std::max(need,cap+cap/2));
        list.insert(list.begin()+at,count,textures[value]);
    }
    void Generic() {
        StrategicIconSet set;
        auto n=std::min(list.size(),set.generic.size());
        std::copy_n(list.begin(),n,set.generic.begin());
        if (list.size()>set.generic.size()) Erase(U(set.generic.size()),Size());
        else Insert(Size(),U(set.generic.size())-Size(),0);
        Check(std::equal(list.begin(),list.end(),set.generic.begin(),set.generic.end()));
    }
    void Trace() {
        Print(U(list.capacity()));Print(Size());
        for (auto& texture:list)
            Print(texture ? static_cast<const CD3DSolidBatchTexture&>(*texture).Color():0u);
        for (U i=1;i<=4;++i) Print(U(textures[i].use_count()));
    }
    void Release() {
        std::vector<IconTexture>{}.swap(list);
        for (U i=1;i<=4;++i) Check(textures[i].use_count()==1);
    }
};
} // namespace icontextures
int main(int argc,char** argv) {
    try { Moho::SimVectorCount<8>(0x20000000u);std::abort(); }
    catch (const std::length_error& e) { icontextures::Check(!std::strcmp(e.what(),"vector<T> too long")); }
    return icontextures::Run<icontextures::Host>(argc,argv);
}
