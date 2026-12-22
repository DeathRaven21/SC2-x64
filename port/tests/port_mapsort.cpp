#include "mapsort_fixture.h"
#include "../src/moho/SkirmishMapList.h"

namespace mapsort {
using namespace Moho;
struct Native {
    skirmish::Catalog list;
    void Add(U at,U i,const std::string& name,U num) {
        SkirmishSetup::Map m;
        m.width=int(i);
        m.name=name;
        m.pack=int(i%4);
        m.inPool[0]=i&1;
        m.inPool[1]=i&2;
        for (U j=0;j<num;++j)
            skirmish::AddStart(m,{"ARMY_"+std::to_string(j),int(i*10+j),int(i)-int(j)});
        auto pos=skirmish::Insert(list,at,m);
        Check(pos==list.begin()+at && pos->width==int(i));
        std::printf(" %zu",list.capacity());
    }
    void StartsAndChoices(U n,U count) {
        SkirmishSetup::Map map;
        skirmish::Candidates picks;
        for (U i=0;i<count;++i) {
            U at=n%4==0?i:n%4==1?0:(71u*n+i*23u)%(i+1);
            int id=list[i].width;
            skirmish::InsertStart(map,at,{std::to_string(id),id,-int(i)});
            skirmish::InsertCandidate(picks,at,&list[i]);
            Check(map.starts.size()==i+1 && picks.size()==i+1);
            std::printf("/%zu,%zu",map.starts.capacity(),picks.capacity());
        }
        for (U i=0;i<count;++i) {
            auto& start=map.starts[i];
            Check(start.army==std::to_string(picks[i]->width));
            std::printf(" %d,%d,%d",start.x,start.z,picks[i]->width);
        }
        if (count) {
            auto copy=list.back();
            Check(copy.name==list.back().name && copy.starts.size()==list.back().starts.size());
            if (!copy.starts.empty()) Check(copy.starts.data()!=list.back().starts.data());
        }
    }
    void PopEqualHeap(U count) {
        auto less=[](const auto& x,const auto& y) { return x.name<y.name; };
        detail::GameSorter<skirmish::Catalog::iterator,decltype(less)>{less}
            .PopHeap(list.begin(),list.begin()+count);
    }
    void Shift(U count) {
        auto it=std::copy_backward(list.begin(),list.begin()+count-1,list.end());
        Check(it==list.begin()+1);
    }
    template<U Width> static void Limit() {
        constexpr U max=~0u/Width;
        Check(SimVectorAppendCapacity<Width>(max-1)==max);
        try { (void)SimVectorAppendCapacity<Width>(max); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long");
            return;
        }
        std::abort();
    }
    static void Limits() { Limit<4>();Limit<16>();Limit<28>();Limit<0x114>(); }
    void Sort(int budget) { skirmish::Sort(list,budget); }
    void Show() {
        for (auto& m:list) {
            Row(m.width,m.name.c_str(),m.pack,m.inPool[0],m.inPool[1],U(m.starts.size()));
            for (auto& p:m.starts) Point(p.army.c_str(),p.x,p.z);
        }
        std::putchar(';');
    }
    void Erase(U first,U end) {
        auto next=list.erase(list.begin()+first,list.begin()+end);
        Check(next==list.begin()+first);
    }
};
}
int main(int argc,char** argv) { return mapsort::Run<mapsort::Native>(argc,argv); }
