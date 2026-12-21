#include "unitailinks_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiSkirmishTypes.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/Unit.h"

namespace unitailinks {
using namespace gpg;
using namespace Moho;
template<class T> struct Objects {
    alignas(T) unsigned char storage[sizeof(T)]{};
    RRef refs[3]{};
    void Init() {
        auto* t=bptest::Describe<T>();
        using Place=RRef*(*)(RRef*,void*);
        refs[1]=t->NewRef();
        reinterpret_cast<Place>(t->mFuncs[3])(refs+2,storage);
        Check(refs[2].mObj==storage && refs[1].mObj);
        for (U j=1;j<=2;++j) {
            Check(refs[j].mType==t);
            auto ref=REF_MakeDynamic(Get(j));
            Check(ref.mObj==refs[j].mObj && ref.mType==t);
        }
    }
    T* Get(U j) { return static_cast<T*>(refs[j].mObj); }
    ~Objects() {
        using Destroy=void(*)(void*);
        reinterpret_cast<Destroy>(refs[2].mType->mFuncs[5])(refs[2].mObj);
        refs[1].Delete();
    }
};
struct Native {
    Objects<AiSkirmishBase> bases;
    Objects<AiSkirmishItem> items;
    CPlatoon platoons[2];
    Unit unit;
    Native() {
        UNIT_RegisterAiLinks();
        UNIT_RegisterAiLinks();
        SER_RunHelpers();
        bases.Init();
        items.Init();
        for (U j=1;j<=2;++j) {
            auto* item=items.Get(j);
            Check(!item->mBrain && !item->mShared && item->mValid && !item->mCount);
            bptest::CheckObject(bases.Get(j),bases.refs[j].mType);
        }
    }
    CPlatoon* Platoon(U j) { return j?platoons+j-1:nullptr; }
    template<class Fn> void Register(Fn f) {
        for (U j=0;j<3;++j) for (U k=1;k<=2;++k) {
            auto ref=j==0?bases.refs[k]:j==1?items.refs[k]:REF_MakeDynamic(Platoon(k));
            f(ref);
            Check(REF_UpcastStatic(ref,RTYPE_Of<AiSkirmishBase>()).mObj==(j==0?ref.mObj:nullptr));
            Check(REF_UpcastStatic(ref,RTYPE_Of<AiSkirmishItem>()).mObj==(j==1?ref.mObj:nullptr));
        }
    }
    void Save(FILE* file,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Register([&](RRef ref){a.PreRegisterOwned(ref);});
        unit.mSkirmishBase=bases.Get(Index(i,0));
        unit.mSkirmishItem=items.Get(Index(i,1));
        unit.mPlatoon=Platoon(Index(i,2));
        UNIT_TransferAiLinks(a,unit);
    }
    void Load(FILE* file,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Register([&](RRef ref){a.PreRegister(ref);});
        unit.mSkirmishBase=bases.Get(1);
        unit.mSkirmishItem=items.Get(1);
        unit.mPlatoon=Platoon(1);
        UNIT_TransferAiLinks(a,unit);
        Check(unit.mSkirmishBase==bases.Get(Index(i,0)) && unit.mSkirmishItem==items.Get(Index(i,1)));
        Check(unit.mPlatoon==Platoon(Index(i,2)));
    }
};
} // namespace unitailinks
int main(int argc,char** argv) {
    return entityser::Run<unitailinks::Native>(argc>1?std::atoi(argv[1]):270);
}
