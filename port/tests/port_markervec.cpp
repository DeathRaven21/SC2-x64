#include "markervec_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/SimVectorCount.h"
#include <algorithm>

namespace markervec {
using namespace Moho;
struct Native {
    AiMarkerUtility utility;
    AiMarkerUtility::List& a=utility.mMarkers.at(0);
    AiMarkerUtility::List b;
    STreeNode nodes[24];
    std::vector<const STreeNode*> open;
    void Work(Digest& out,U pos,U id) {
        if (open.size()==open.capacity()) open.reserve(SimVectorAppendCapacity<4>(open.size()));
        open.insert(open.begin()+pos,&nodes[id]);
        out.Word(U(open.capacity()));
        for (auto* p:open) out.Word(U(p-nodes));
    }
    void Add(Digest& out,float x,float y,float z,const char* name) {
        utility.Add(MARKERTYPE_BaseMarker,{x,y,z},name);
        out.Word(U(a.capacity()));
    }
    void Assign(U count) {
        b.resize(count);
        if (count) b.reserve(count+U(a.size()));
        b=a;
        auto& alias=b;
        b=alias;
    }
    void Reserve(U n) { a.reserve(n); }
    void Insert(U pos,U count,U from) {
        a.insert(a.begin()+pos,count,a[from]);
    }
    void Erase(U pos,U n) {
        Check(a.erase(a.begin()+pos,a.begin()+pos+n)==a.begin()+pos);
    }
    void Swap() { a.swap(b); }
    void Cleanup() {
        b.clear();
        a.clear();
        std::vector<const STreeNode*> scratch;
        open.swap(scratch);
    }
    void Snapshot(Digest& out) {
        for (auto* v:{&a,&b}) {
            out.Word(U(v->size()));
            for (auto& m:*v) out.Value(m.mPosition.x,m.mPosition.y,m.mPosition.z,m.mName.c_str());
        }
    }
};
} // namespace markervec
int main(int argc,char** argv) { return markervec::Run<markervec::Native>(argc,argv); }
