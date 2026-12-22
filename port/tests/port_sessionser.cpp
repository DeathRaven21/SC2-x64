#include "sessionser_fixture.h"
#include "../src/moho/SessionSave.h"
#include "gpg/Archive.h"
#include <iterator>

namespace sessionser {
using namespace Moho;
using namespace gpg;
using Data=SSessionSaveData;
using Shared=std::shared_ptr<Data>;

static void Verify(const Data& data,const Values& expected) {
    auto reverse=data.mSelectionSets.rbegin();
    for (auto entry=expected.rbegin();entry!=expected.rend();++entry) {
        Check(reverse!=data.mSelectionSets.rend());
        Check(reverse->first==entry->first && reverse->second==entry->second);
        ++reverse;
    }
    Check(reverse==data.mSelectionSets.rend());
    auto it=data.mSelectionSets.begin();
    Check(data.mSelectionSets.size()==expected.size());
    for (const auto& [id,text]:expected) {
        Check(it->first==id && it->second==text);
        ++it;
    }
}

struct Native {
    RType* type;
    RType* sets;
    Native() {
        SESSION_RegisterSaveData();
        SESSION_RegisterSaveData();
        SER_RunHelpers();
        type=RTYPE_Of<Data>();
        sets=RTYPE_Of<SavedSelectionSets>();
        Check(type->mVersion==2 && sets->mVersion==1);
        Check(type->mSize==sizeof(Data) && sets->mSize==sizeof(SavedSelectionSets));
        for (int j=0;j<6;++j) Check(bool(type->mFuncs[j])==(j%3!=1) && !sets->mFuncs[j]);
        std::printf("%s %s\n",type->GetName(),sets->GetName());
        Check(RTYPE_FindNamed(type->GetName())==type && RTYPE_FindNamed(sets->GetName())==sets);
        auto ref=type->NewRef();
        Check(ref.mObj && REF_UpcastStatic(ref,type).mObj==ref.mObj);
        ref.Delete();
        alignas(Data) unsigned char storage[sizeof(Data)];
        auto construct=reinterpret_cast<RRef* (*)(RRef*,void*)>(type->mFuncs[3]);
        auto destroy=reinterpret_cast<void (*)(void*)>(type->mFuncs[5]);
        construct(&ref,storage);
        Check(ref.mObj==storage && ref.mType==type);
        static_cast<Data*>(ref.mObj)->mSelectionSets.emplace(9,"group");
        destroy(ref.mObj);
        construct(&ref,nullptr);
        Check(!ref.mObj && ref.mType==type);
        auto owned=std::make_unique<SavedSelectionSets>();
        owned->emplace(7,"a long saved group name");
        owned.reset();
    }

    void Save(FILE* f,U n) {
        std::vector<Shared> entries(n);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            auto& saved=entries[i];
            saved=std::make_shared<Data>();
            for (auto& entry:Inputs(i)) saved->mSelectionSets.emplace(entry.first,entry.second);
            Verify(*saved,Expected(i));
            saved->mVersion2=Version(i)<2;
            if (i%8==7) a.Write(type,saved.get(),nullptr);
            else type->mSerSave(&a,saved.get(),Version(i),nullptr);
            Check(saved->mVersion2==(Version(i)>=2));
            a.Write(sets,&saved->mSelectionSets,nullptr);
            for (U j=0;j<3;++j) {
                RRef owner{};
                Check(&WriteSessionSaveData(a,j==2 ? nullptr:saved,&owner)==&a);
            }
            Check(saved->mVersion2);
        }
    }

    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Data data;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            auto expected=Expected(i);
            data.mVersion2=Version(i)<2;
            if (i%8==7) a.Read(type,&data,nullptr);
            else type->mSerLoad(&a,&data,Version(i),nullptr);
            Check(data.mVersion2==(Version(i)>=2));
            Verify(data,expected);
            Lexical(sets->GetLexical({&data.mSelectionSets,sets}),U(expected.size()));
            data.mSelectionSets.emplace(3,"obsolete");
            a.Read(sets,&data.mSelectionSets,nullptr);
            Verify(data,expected);
            Shared one,two;
            for (U j=0;j<3;++j) {
                RRef owner{};
                Check(&ReadSessionSaveData(a,j ? two:one,&owner)==&a);
                if (j==1) Check(one && one==two && !one.owner_before(two) && !two.owner_before(one));
            }
            Check(one && !two && one->mVersion2);
            Verify(*one,expected);
            while (!expected.empty()) {
                U start=(i*13+7)%expected.size();
                U length=1+i%(expected.size()-start);
                auto first=std::next(data.mSelectionSets.begin(),start);
                data.mSelectionSets.erase(first,std::next(first,length));
                expected.erase(expected.begin()+start,expected.begin()+start+length);
                Verify(data,expected);
            }
        }
    }
};
} // namespace sessionser

int main(int argc,char** argv) {
    return anires::Run<sessionser::Native>(argc>1?std::atoi(argv[1]):128,"sessionser64.tmp");
}
