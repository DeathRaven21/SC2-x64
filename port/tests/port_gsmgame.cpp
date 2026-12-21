#include "gsmgame_native.h"
#include <iterator>

namespace gsmgame {
using namespace gpg;
struct Native {
    RType *type,*options;
    Native() {
        GSMGameData::RegisterReflection();
        GSMGameData::RegisterReflection();
        SER_RunHelpers();
        type=RTYPE_Of<GSMGameData>();
        options=RTYPE_Of<std::set<std::string>>();
        Check(type->mSize==sizeof(GSMGameData) && options->mSize==sizeof(std::set<std::string>));
        for (auto t:{type,options}) {
            for (U j=0;j<6;++j) Check(bool(t->mFuncs[j])==(t==type && j%3!=1));
            Check(t->mSerSave && t->mSerLoad && RTYPE_FindNamed(t->GetName())==t);
            std::printf("%s %d\n",t->GetName(),t->mVersion);
        }
        auto ref=type->NewRef();
        Check(ref.mObj && ref.mType==type);
        auto& v=*static_cast<GSMGameData*>(ref.mObj);
        Check(v.mVictory=="demoralization" && v.mSpawn=="fixed" && v.mUnitCap==500);
        Check(v.mUnknown100=="On" && v.mUnknown11C=="Off" && v.mUnknown138=="Off");
        Check(v.mUnknown154 && v.mUnknown158==2 && v.mUnknownC0==1 && v.mUnknownD8==1);
        ref.Delete();
        auto construct=reinterpret_cast<RRef* (*)(RRef*,void*)>(type->mFuncs[3]);
        auto destroy=reinterpret_cast<void (*)(void*)>(type->mFuncs[5]);
        alignas(GSMGameData) unsigned char storage[sizeof(GSMGameData)];
        construct(&ref,storage);
        Check(ref.mObj==storage && ref.mType==type);
        auto& placed=*static_cast<GSMGameData*>(ref.mObj);
        Fill(placed,1);
        auto players=placed.mPlayers;
        Check(players.size()==Entries(1).size());
        auto item=*players.begin();
        Check(item.first==Sorted(1).front().first);
        gsmplayer::Transfer(item.second,Sorted(1).front().second,true);
        players.clear();
        Verify(placed,1);
        destroy(ref.mObj);
        construct(&ref,nullptr);
        Check(!ref.mObj && ref.mType==type);
    }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            GSMGameData v;
            Fill(v,i);
            Runtime(v,false);
            auto copy=v;
            Runtime(copy,true);
            Verify(copy,i);
            if (i%3==2) type->mSerSave(&a,&copy,i%5,nullptr);
            else a.Write(type,&copy,nullptr);
            a.Write(options,&copy.mOptions,nullptr);
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            GSMGameData out;
            Player(out,255,60000+i);
            out.mOptions.insert("old");
            Runtime(out,false);
            if (i%3==2) type->mSerLoad(&a,&out,i%5,nullptr);
            else a.Read(type,&out,nullptr);
            Verify(out,i,true);
            Runtime(out,true);
            const auto s=options->GetLexical({&out.mOptions,options});
            const auto suffix=", size="+std::to_string(Options(i).size());
            Check(s.size()>=suffix.size() && s.substr(s.size()-suffix.size())==suffix);
            out.mOptions.insert("obsolete");
            a.Read(options,&out.mOptions,nullptr);
            Verify(out,i,true);
            auto entries=Sorted(i,true);
            while (entries.size()>1) {
                U offset=(5*entries.size()+i)%entries.size();
                auto lo=std::next(out.mPlayers.begin(),offset);
                auto hi=std::next(lo);
                Check(out.mPlayers.erase(lo,hi)==hi);
                entries.erase(entries.begin()+offset);
                VerifyPlayers(out,entries);
            }
        }
    }
};
} // namespace gsmgame

int main(int argc,char** argv) {
    return anires::Run<gsmgame::Native>(argc>1 ? std::atoi(argv[1]):128,"gsmgame64.tmp");
}
