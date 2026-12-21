#include "gsmplayer_native.h"

namespace gsmplayer {
using namespace gpg;
struct Native {
    RType* type;
    Native() {
        GSMPlayerData::RegisterReflection();
        GSMPlayerData::RegisterReflection();
        SER_RunHelpers();
        type=RTYPE_Of<GSMPlayerData>();
        Check(type->mSize==sizeof(GSMPlayerData) && type->mSerSave && type->mSerLoad);
        for (int j=0;j<6;++j) Check(bool(type->mFuncs[j])==(j%3!=1));
        std::printf("%s %d\n",type->GetName(),type->mVersion);
        auto ref=type->NewRef();
        Check(ref.mObj && ref.mType==type);
        auto& v=*static_cast<GSMPlayerData*>(ref.mObj);
        Check(v.mUnknown10==~0u && v.mUnknown14==-1 && v.mUnknown24==1);
        Check(v.mUnknown40=="Uninitialized" && v.mUnknown5C=="Uninitialized");
        Check(v.mDifficulty=="easy");
        ref.Delete();
        auto construct=reinterpret_cast<RRef* (*)(RRef*,void*)>(type->mFuncs[3]);
        auto destroy=reinterpret_cast<void (*)(void*)>(type->mFuncs[5]);
        alignas(GSMPlayerData) unsigned char storage[sizeof(GSMPlayerData)];
        construct(&ref,storage);
        Check(ref.mObj==storage && ref.mType==type);
        Transfer(*static_cast<GSMPlayerData*>(ref.mObj),1,false);
        destroy(ref.mObj);
        construct(&ref,nullptr);
        Check(!ref.mObj && ref.mType==type);
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            GSMPlayerData v;
            Transfer(v,i,false);
            Runtime(v,false);
            auto copy=v;
            Runtime(copy,true);
            Transfer(copy,i,true);
            if (i%3==2) type->mSerSave(&a,&copy,i%5,nullptr);
            else a.Write(type,&copy,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        GSMPlayerData out;
        Runtime(out,false);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            if (i%3==2) type->mSerLoad(&a,&out,i%5,nullptr);
            else a.Read(type,&out,nullptr);
            Transfer(out,i,true);
            Runtime(out,true);
        }
    }
};
} // namespace gsmplayer

int main(int argc,char** argv) {
    return anires::Run<gsmplayer::Native>(argc>1 ? std::atoi(argv[1]):128,"gsmplayer64.tmp");
}
