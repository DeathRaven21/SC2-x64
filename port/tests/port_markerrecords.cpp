#include "markerrecords_native.h"
#include "../src/moho/SimVectorCount.h"

namespace markerrecords {
struct Native : Records {
    Native() {
        AiMarker item{};
        for (auto* p:{&item,static_cast<AiMarker*>(nullptr)}) {
            auto ref=REF_MakeDynamic(p);
            Check(ref.mObj==p && ref.mType==marker);
        }
        List values(1);
        values[0].mName="preserve the old marker";
        try { indexed->SetCount(&values,0xffffffffu/40+1);Check(false); }
        catch (const std::length_error&) {}
        Check(values.size()==1 && values[0].mName=="preserve the old marker");
        try { SimVectorAppendCapacity<4>(0xffffffffu/4);Check(false); }
        catch (const std::length_error&) {}
    }
    template<class A> void Fields(A& a,Categories& m) {
        using archive_fields::Field;
        Field(a,m);
        for (auto& slot:m) {
            Field(a,slot.second);
            if (!slot.second.empty()) Field(a,slot.second.front());
        }
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Categories m;
        for (U i=0;i<n;++i) {
            Fill(m,{i});
            Fields(a,m);
        }
        a.WriteUInt(4);
        for (U k=0;k<4;++k) {
            a.WriteInt(int(k/2)-1);
            List values(k);
            archive_fields::Field(a,values);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Categories m;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Fields(a,m);
            Verify(m,{i});
        }
        categories->mSerLoad(&a,&m,1,nullptr);
        Check(m.size()==2 && m.at(-1).empty() && m.at(0).size()==2);
    }
};
} // namespace markerrecords

int main(int argc,char** argv) {
    return anires::Run<markerrecords::Native>(argc>1?std::atoi(argv[1]):512,"markerrecords64.tmp");
}
