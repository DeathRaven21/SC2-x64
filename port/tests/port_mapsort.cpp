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
