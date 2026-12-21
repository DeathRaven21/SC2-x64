#include "massinfo_fixture.h"
#include "../src/moho/MassInfo.h"
#include "gpg/Archive.h"

namespace massinfo {
using namespace Moho;
using namespace gpg;
struct Native {
    static void Setup() {
        MASSINFO_RegisterReflection();
        SER_RunHelpers();
        auto* t=RTYPE_Of<SMassInfo>();
        Check(t && t->mSerSave && t->mSerLoad && t->mFields.empty());
        std::printf("%s %d %d\n",t->GetName(),t->mSize,t->mVersion);
        for (void* f:t->mFuncs) Check(!f);
    }
    static void Finish() {}
    static void Save(FILE* file,Data& input) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        auto* t=RTYPE_Of<SMassInfo>();
        SMassInfo v;
        std::memcpy(&v,input.data(),sizeof v);
        a.Write(t,&v,nullptr);
        t->mSerSave(&a,&v,0,nullptr);
        for (int i=0;i<2;++i) a.Write(RTYPE_Of<SCoordsVec2>(),&v.position,nullptr);
    }
    static void Load(FILE* file) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        auto* t=RTYPE_Of<SMassInfo>();
        SMassInfo v{};
        a.Read(t,&v,nullptr);
        floats::Print(v);
        v={};
        t->mSerLoad(&a,&v,0,nullptr);
        floats::Print(v);
        for (int i=0;i<2;++i) {
            v={};
            a.Read(RTYPE_Of<SCoordsVec2>(),&v.position,nullptr);
            floats::Print(v);
        }
    }
    MassList list;
    explicit Native(U capacity) { list.reserve(capacity); }
    void Add(U pos,const Data& item,bool push) {
        SMassInfo v;
        std::memcpy(&v,item.data(),sizeof v);
        if (pos==list.size() && push) list.push_back(v);
        else list.insert(list.begin()+pos,v);
        Check(!std::memcmp(&list[pos],item.data(),12));
    }
    void Sort(int budget) {
        if (budget==int(list.size())) SortMassInfo(list);
        else SortMassInfo(list,budget);
    }
    void Dump(U size) {
        Check(list.size()==size);
        for (auto& item:list) {
            floats::Print(item);
            std::putchar(item<list.front() ? '1' : '0');
        }
    }
};
}
int main(int argc,char** argv) {
    return massinfo::Run<massinfo::Native>(argc,argv,"massinfo64.tmp");
}
