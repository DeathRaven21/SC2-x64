#include "saveheader_fixture.h"
#include "../src/moho/SavedGameHeader.h"
#include "../src/moho/LaunchInfo.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/RVectorType.h"

namespace saveheader {
using namespace gpg;
using namespace Moho;

static void Verify(const SSavedGameHeader& h,U i) {
    Check(U(h.mFileVersion)==FileVersion(i) && U(h.mFocusArmy)==Focus(i));
    Check(h.mSessionName==Name(i,21) && h.mScenarioInfo==Name(i,22));
    Check(h.mArmies.size()==Count(i));
    for (U j=0;j<Count(i);++j) Check(h.mArmies[j].mName==Name(i,j));
    Check(bool(h.mLaunch)==HasOriginal(i));
    if (h.mLaunch) {
        auto launch=h.mLaunch->AsNew();
        Check(launch && launch->mRandomSeed==Seed(i));
        Check(launch->mScenarioMods==Name(i,24) && launch->mScenarioInfo==Name(i,25));
    }
}

struct Native {
    RType *army,*header,*armies;
    Native() {
        SESSION_RegisterSavedGameHeader();
        SESSION_RegisterSavedGameHeader();
        SER_RunHelpers();
        army=RTYPE_Of<SSavedGameArmyInfo>();
        header=RTYPE_Of<SSavedGameHeader>();
        armies=RTYPE_Of<std::vector<SSavedGameArmyInfo>>();
        Check(army->mSize==sizeof(SSavedGameArmyInfo) && header->mSize==sizeof(SSavedGameHeader));
        Check(armies->mSize==sizeof(std::vector<SSavedGameArmyInfo>));
        for (auto type:{army,header,armies}) {
            for (U j=0;j<6;++j) Check(!type->mFuncs[j]);
            Check(type->mSerSave && type->mSerLoad && RTYPE_FindNamed(type->GetName())==type);
            std::printf("%s %d\n",type->GetName(),type->mVersion);
        }
    }
    void CopyArmies(const std::vector<SSavedGameArmyInfo>& v,U i) {
        auto copy=v;
        auto n=Count(i);
        auto verify=[&](const auto& list) {
            Check(list.size()==n);
            for (U j=0;j<n;++j) Check(list[j].mName==Name(i,j));
        };
        verify(copy);
        Check(!n || copy.data()!=v.data());
        SSavedGameArmyInfo item(n?copy.front():SSavedGameArmyInfo{});
        auto ref=REF_MakeDynamic(&item);
        Check(ref.mObj==&item && ref.mType==army);
        Check(item.mName==(n?Name(i,0):std::string{}));
        auto capacity=i%3==0 ? n+7:i%3==1 ? n+2:n/2;
        auto size=i%3==0 ? n+5:n/2;
        std::vector<SSavedGameArmyInfo> out;
        out.reserve(capacity);
        out.resize(size);
        for (U j=0;j<size;++j) {
            Check(out[j].mName.empty());
            out[j].mName=Name(i,17+j);
        }
        out=copy;
        auto* self=&out;
        out=*self;
        verify(out);
        Check(out.capacity()==(n>capacity?n:capacity));
        auto* first=out.data();
        auto* second=copy.data();
        out.swap(*self);
        out.swap(copy);
        Check(out.data()==second && copy.data()==first);
        copy.swap(out);
        Check(out.data()==first && copy.data()==second);
        if (n) {
            out.front().mName="change";
            verify(copy);
        }
    }
    void Save(FILE* f,U n) {
        std::vector<SSavedGameHeader> records(n);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        auto idx=armies->IsIndexed();
        Check(idx);
        using Descriptor=RVectorType<SSavedGameArmyInfo>;
        Check(Descriptor::CheckCount(0x9249249u)==0x9249249u);
        for (U count:{0x924924au,~0u}) {
            bool caught=false;
            std::vector<SSavedGameArmyInfo> original{{"unchanged"}};
            try { idx->SetCount(&original,count); }
            catch (const std::length_error& e) { caught=std::string(e.what())=="vector<T> too long"; }
            Check(caught && original.size()==1 && original[0].mName=="unchanged");
        }
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            auto& h=records[i];
            Check(h.mFileVersion==22 && h.mFocusArmy==-1 && !h.mLaunch);
            h.mFileVersion=int(FileVersion(i));
            h.mFocusArmy=int(Focus(i));
            h.mSessionName=Name(i,21);
            h.mScenarioInfo=Name(i,22);
            if (HasOriginal(i)) {
                auto launch=std::make_shared<LaunchInfoNew>();
                launch->mScenarioMods=Name(i,24);
                launch->mScenarioInfo=Name(i,25);
                launch->mRandomSeed=Seed(i);
                h.mLaunch=std::move(launch);
            }
            for (U count:{Count(i)/2,Count(i)+3,Count(i)}) {
                idx->SetCount(&h.mArmies,count);
                Check(U(idx->GetCount(&h.mArmies))==count);
            }
            for (U j=0;j<Count(i);++j) {
                auto ref=idx->SubscriptIndex(&h.mArmies,j);
                Check(ref.mObj==&h.mArmies[j] && ref.mType==army);
                h.mArmies[j].mName=Name(i,j);
            }
            Verify(h,i);
            CopyArmies(h.mArmies,i);
            RRef owner{};
            if (i%3==0) a.Write(header,&h,&owner);
            else header->mSerSave(&a,&h,i%6,nullptr);
            a.Write(header,&h,nullptr);
            a.Write(armies,&h.mArmies,nullptr);
            if (Count(i)) a.Write(army,&h.mArmies.front(),nullptr);
            SER_WriteShared(a,h.mLaunch);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        SSavedGameHeader first,second;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            RRef owner{};
            if (i%3==0) a.Read(header,&first,&owner);
            else header->mSerLoad(&a,&first,i%6,nullptr);
            Verify(first,i);
            a.Read(header,&second,nullptr);
            Verify(second,i);
            Check(first.mLaunch==second.mLaunch && !first.mLaunch.owner_before(second.mLaunch)
                  && !second.mLaunch.owner_before(first.mLaunch));
            CheckLexical(armies->GetLexical({&second.mArmies,armies}),Count(i));
            a.Read(armies,&second.mArmies,nullptr);
            Verify(second,i);
            if (Count(i)) {
                SSavedGameArmyInfo item;
                a.Read(army,&item,nullptr);
                Check(item.mName==Name(i,0));
            }
            std::shared_ptr<LaunchInfoBase> alias;
            SER_ReadShared(a,alias);
            Check(alias==first.mLaunch && !alias.owner_before(first.mLaunch)
                  && !first.mLaunch.owner_before(alias));
            auto& v=second.mArmies;
            const SSavedGameArmyInfo extra{Name(i,26)};
            U count=1+i%5,pos=i%(Count(i)+1);
            v.push_back(extra);
            v.reserve(v.size()+count);
            v.insert(v.begin()+pos,count,extra);
            Check(v.size()==Count(i)+count+1 && v.back().mName==extra.mName);
            for (U j=0;j<v.size()-1;++j) {
                const auto expected=j<pos ? Name(i,j) : j<pos+count ? extra.mName : Name(i,j-count);
                Check(v[j].mName==expected);
            }
            v.erase(v.begin()+pos,v.begin()+pos+count);
            v.pop_back();
            Verify(second,i);
        }
    }
};
} // namespace saveheader

int main(int argc,char** argv) {
    return anires::Run<saveheader::Native>(argc>1 ? std::atoi(argv[1]):128,"saveheader64.tmp");
}
