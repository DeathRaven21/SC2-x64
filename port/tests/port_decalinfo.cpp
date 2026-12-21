#include "decalinfo_native.h"
#include "blueprint_types.h"
#include "../src/moho/ArchiveFields.h"
#include <list>

namespace decalinfo {
using namespace gpg;
using List=std::list<SDecalInfo>;
struct Native {
    RType *info,*list;
    Native() {
        DECAL_RegisterInfoArchive();
        DECAL_RegisterInfoArchive();
        SER_RunHelpers();
        info=bptest::Describe<SDecalInfo>();
        list=bptest::Describe<List>();
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            Data d{i};
            auto value=Make(d,0);
            if (i%5<3) archive_fields::Field(a,value);
            else info->mSerSave(&a,&value,0,nullptr);
            List items;
            for (U j=0;j<d.Count();++j) items.push_back(Make(d,j+1));
            archive_fields::Field(a,items);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        List items;
        SDecalInfo value;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Data d{i};
            value.mSortOrder=~i;
            if (i%5<3) archive_fields::Field(a,value);
            else info->mSerLoad(&a,&value,0,nullptr);
            Verify(value,d,0);
            Check(value.mSortOrder==~i);
            archive_fields::Field(a,items);
            Check(items.size()==d.Count());
            bptest::Lexical(list,&items);
            U j=0;
            for (auto& item:items) {
                Verify(item,d,++j);
                Check(!item.mSortOrder);
            }
        }
    }
};
} // namespace decalinfo
int main(int argc,char** argv) {
    return anires::Run<decalinfo::Native>(argc>1?std::atoi(argv[1]):512,"decalinfo64.tmp");
}
