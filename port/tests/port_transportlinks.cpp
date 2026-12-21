#include "transportlinks_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/Unit.h"
#include <algorithm>
#include <iterator>

namespace transportlinks {
using namespace Moho;
using Record=CAiTransportImpl::Attachment;
using Slots=std::vector<Record>;

struct Native {
    WeakLink* heads[4]{};
    Record value;
    static void Setup() {
        Slots a;
        bool caught=false;
        try { InsertWeakRecords<0x0fffffff>(a,0,0x10000000,Record{}); }
        catch (const std::length_error& e) { caught=std::string(e.what())=="vector<T> too long"; }
        Check(caught && a.empty());
    }
    void Init(Record& dst,const Sample& d,U j) {
        dst.index=int(d.id+j);
        dst.childBone=0x6040+j;
        U key=d.Owner(j);
        dst.unit.WeakLink::Set(key<4 ? heads+key:nullptr);
    }
    void Dump(const Slots& a,const Slots& b={}) const {
        for (auto* entries:{&a,&b})
            for (auto& entry:*entries) Pair(entry.index,entry.childBone);
        for (auto& head:heads) {
            std::putchar('/');
            U count=0;
            for (auto* link=head;link;link=link->mNext) {
                Check(link->mOwner==&head && ++count<=27);
                U i=0;
                while (i<a.size()+b.size() && link!=&(i<a.size() ? a[i]:b[i-a.size()]).unit) ++i;
                if (link==&value.unit) i=31;
                Check(i==31 || i<a.size()+b.size());
                Member(i);
            }
        }
    }
    void Exercise(const Sample& d) {
        Slots a;
        a.reserve(d.capacity);
        a.resize(d.size);
        for (U j=0;j<d.size;++j) Init(a[j],d,j);
        Init(value,d,11);
        InsertWeakRecords<0x0fffffff>(a,d.at,d.n,d.index!=~0u ? a[d.index]:value);
        Check(a.size()==d.size+d.n);
        Dump(a);
        Slots b=a;
        Dump(a,b);
        if (!b.empty()) {
            b.front()=value;
            b.back()=a.back();
        }
        if (d.id&2) std::copy(a.begin(),a.end(),b.begin());
        a.swap(b);
        Dump(a,b);
        Slots{}.swap(b);
        a.reserve(37);
        b.reserve(a.size());
        std::copy(a.begin(),a.end(),std::back_inserter(b));
        Dump(a,b);
        Slots{}.swap(b);
        Slots{}.swap(a);
        value.unit.Set(nullptr);
        for (auto* head:heads) Check(!head);
    }
};
} // namespace transportlinks
int main(int argc,char** argv) { return transportlinks::Run<transportlinks::Native>(argc,argv); }