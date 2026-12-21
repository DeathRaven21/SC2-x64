#include "constructionmaps_native.h"
#include "../src/moho/ArchiveFields.h"

namespace constructionmaps {
using namespace gpg;
struct Native : Maps {
    template<class A> void Fields(A& a,Utility& m) {
        archive_fields::Field(a,m.mBuildingIdToType);
        archive_fields::Field(a,m.mBuildingTypeToId);
        archive_fields::Field(a,m.mTemplates);
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        attrs.Bind(a);
        Utility m;
        for (U i=0;i<n;++i) {
            Fill(m,{i});
            Fields(a,m);
        }
        a.WriteUInt(4);
        for (U k=0;k<4;++k) {
            a.WriteString(Data::Key(k/2));
            a.WritePointer(REF_MakeDynamic(k==1 || k==2 ? &attrs.unit : nullptr),kTrackUnowned,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        attrs.Bind(a);
        Utility m;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Fields(a,m);
            Verify(m,{i});
        }
        names->mSerLoad(&a,&m.mTemplates,1,nullptr);
        Check(m.mTemplates.size()==2 && !m.mTemplates.at(Data::Key(0)) &&
              m.mTemplates.at(Data::Key(1))==&attrs.unit);
        std::printf("lookups %d\n",attrs.catalog.lookups);
    }
};
} // namespace constructionmaps
int main(int argc,char** argv) {
    return anires::Run<constructionmaps::Native>(argc>1?std::atoi(argv[1]):512,"constructionmaps64.tmp");
}
