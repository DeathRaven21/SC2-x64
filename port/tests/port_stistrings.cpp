#include "stistrings_fixture.h"
#include "../src/moho/STIStringMap.h"
#include "gpg/Archive.h"

namespace stistr {
using namespace Moho;
struct Native {
    gpg::RType* type;
    Native() {
        STI_RegisterStringMap();
        type=gpg::RTYPE_Of<STIStringMap>();
        Check(type && type->mSize==sizeof(STIStringMap) && type->mSerSave && type->mSerLoad);
        for (auto p:type->mFuncs) Check(!p);
        PrintType();
        STI_EnableStringMapLifetime();
        STI_EnableStringMapLifetime();
        PrintType();
        auto ref=type->NewRef();
        Check(ref.mObj && ref.mType==type);
        Check(gpg::REF_UpcastStatic(ref,type).mObj==ref.mObj);
        *static_cast<STIStringMap*>(ref.mObj)=Expected(13);
        ref.Delete();
        alignas(STIStringMap) unsigned char storage[sizeof(STIStringMap)];
        auto construct=reinterpret_cast<gpg::RRef* (*)(gpg::RRef*,void*)>(type->mFuncs[3]);
        auto destroy=reinterpret_cast<void (*)(void*)>(type->mFuncs[5]);
        Check(construct(&ref,storage)==&ref && ref.mObj==storage && ref.mType==type);
        *static_cast<STIStringMap*>(ref.mObj)=Expected(9);
        destroy(ref.mObj);
        Check(construct(&ref,nullptr)==&ref && !ref.mObj && ref.mType==type);
    }
    void PrintType() {
        Check(gpg::RTYPE_FindNamed(type->GetName())==type && !type->IsIndexed());
        std::printf("%s %u ",type->GetName(),unsigned(type->mVersion));
        for (auto p:type->mFuncs) std::printf("%u",unsigned(bool(p)));
        std::puts("");
    }
    void Erase(STIStringMap& m,U i) {
        auto expected=Expected(i);
        while (!expected.empty()) {
            U n=U(expected.size()),k=(7*i+3)%n,span=1+(i+n)%(n-k);
            auto first=std::next(m.begin(),k),last=std::next(first,span);
            Check(m.erase(first,last)==last);
            auto begin=std::next(expected.begin(),k);
            expected.erase(begin,std::next(begin,span));
            Check(m==expected);
        }
    }
    void Save(FILE* f,U n) {
        std::vector<STISharedStrings> maps(n);
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            auto& m=maps[i];
            m=std::make_shared<STIStringMap>(Expected(i));
            if (i&1) type->mSerSave(&a,m.get(),1,nullptr);
            else a.Write(type,m.get(),nullptr);
            Raw(f,i);
            for (U j=0;j<3;++j) {
                gpg::RRef owner{};
                Check(&WriteSTIStrings(a,j==2 ? nullptr:m,&owner)==&a);
            }
        }
        for (U i=0;i<n;++i) Erase(*maps[i],i);
    }
    void Load(FILE* f,U n) {
        STIStringMap m=Expected(4);
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        STISharedStrings previous;
        for (U i=0;i<n;++i) {
            if (i&1) type->mSerLoad(&a,&m,1,nullptr);
            else a.Read(type,&m,nullptr);
            Check(m==Expected(i));
            Print(type->GetLexical({&m,type}),U(m.size()));
            type->mSerLoad(&a,&m,1,nullptr);
            Check(m==Expected(i));
            gpg::RRef owner{};
            STISharedStrings one,two;
            Check(&ReadSTIStrings(a,one,&owner)==&a);
            Check(&ReadSTIStrings(a,two,&owner)==&a);
            Check(one && one==two && !one.owner_before(two) && !two.owner_before(one));
            Check(*one==Expected(i));
            auto copy=one;
            previous.swap(copy);
            Check(&ReadSTIStrings(a,two,&owner)==&a && !two);
        }
    }
};
} // namespace stistr

int main(int argc,char** argv) {
    return anires::Run<stistr::Native>(argc>1 ? std::atoi(argv[1]) : 256,"stistrings64.tmp");
}
