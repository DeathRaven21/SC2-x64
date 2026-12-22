#include "navidle_fixture.h"
#include "../src/moho/NavigationWave.h"
#include "../src/moho/NavigationPathSlots.h"

namespace navidle {
using namespace Moho;
struct Native {
    NavigationWave waves[types];
    std::vector<NavigationWave*> idle;
    explicit Native(U capacity) {
        for (U i=0;i<types;++i) waves[i].mId=i+1;
        idle.reserve(capacity);
    }
    void Add(U at,U token,bool) { detail::InsertIdleWave(idle,at,token?waves+token-1:nullptr); }
    void Erase(U first,U last) { idle.erase(idle.begin()+first,idle.begin()+last); }
    void Pop() { if (!idle.empty()) idle.pop_back(); }
    void Clear() { idle.clear(); }
    void Dump() const {
        Out(idle.size());Out(idle.capacity());Out(idle.empty());
        for (auto* wave:idle) Out(wave?wave->mId:0);
    }
    static void Limits() {
        Check(SimVectorCount<4>(0x3fffffff)==0x3fffffff);
        try { (void)SimVectorAppendCapacity<4>(0x3fffffff);std::abort(); }
        catch (const std::length_error&) {}
    }
};
} // namespace navidle
int main(int argc,char** argv) { return navidle::Cases<navidle::Native>(argc,argv); }
