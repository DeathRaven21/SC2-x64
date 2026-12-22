#include <process.h>
#include "gsmgame_native.h"
#include "../src/moho/GSMDataCopy.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/SavedGameFile.h"
#include "../src/moho/ScriptState.h"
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
        for (int pass=0;pass<2;++pass) {
            auto owned=placed.mPlayers;
            Check(owned.size()==Entries(1).size());
        }
        Verify(placed,1);
        destroy(ref.mObj);
        construct(&ref,nullptr);
        Check(!ref.mObj && ref.mType==type);
    }
    void Manager(GSMGameData& source,U i) {
        auto entries=Sorted(i);
        bool found=!entries.empty() && (i%3)!=1;
        auto pick=found?entries[i%entries.size()]:Players::value_type{0,0};
        U index=found?Bits(pick.second,0x10):0xabc123u;
        auto p=GameSessionManager::Create(source,index);
        Check(p->Active());
        bool campaign=source.mUnknownDD;
        Check(p->IsCampaign()==campaign);
        const auto& local=p->LocalPlayer();
        if (found) {
            auto item=local;
            gsmplayer::Transfer(item,pick.second,true);
        } else Check(local.mUnknown10==~0u);
        auto selected=p->FindPlayer(index);
        Check(selected==(found?&local:nullptr));
        Check(bool(GameSessionManager::FindPlayer(source,index))==found);
        GSMPlayerData key;
        key.mUnknown10=index;
        key.mUnknown28=pick.first;
        Check(p->FindPlayer(key)==selected);
        key.mUnknown28^=1;
        Check(!p->FindPlayer(key));
        GSMGameData copied;
        Player(copied,7,999);
        copied.mOptions.insert("stale");
        Check(p->ReadGame(copied));
        Verify(copied,i);
        Runtime(copied,true);
        auto ptr=p->CopyGame();
        Check(ptr && ptr.use_count()==1);
        auto other=ptr;
        Check(other==ptr && ptr.use_count()==2);
        auto extra=p->CopyGame();
        std::weak_ptr<GSMGameData> original=extra;
        auto assign=[](auto& dst,const auto& src) { Check(&(dst=src)==&dst); };
        assign(extra,extra);
        Check(extra!=ptr && extra.use_count()==1);
        assign(extra,other);
        Check(original.expired() && extra==ptr && ptr.use_count()==3);
        assign(extra,ptr);
        Check(ptr.use_count()==3);
        assign(extra,std::shared_ptr<GSMGameData>{});
        Check(!extra && ptr.use_count()==2);
        Verify(*ptr,i);
        Runtime(*ptr,true);
        other.reset();
        Check(ptr.use_count()==1);
        auto save=p->ForSave();
        Check(save.mPresent && save.mIndex==local.mUnknown10);
        Verify(save.mGame,i);
        std::printf("m %u %u %u\n",save.mIndex,U(campaign),unsigned(ptr->mPlayers.size()));
        if (i<40) {
            Moho::LuaInitGroups groups;
            const GameSessionManager* current=nullptr;
            Moho::SessionCampaignBinding binding(groups,[&]{ return current; });
            Moho::ScriptState state;
            auto* form=groups.user.First();
            Check(form && !std::strcmp(form->Name(),"SessionIsCampaign"));
            Check(!std::strcmp(form->Help(),"Return true if the active session is a campaign session."));
            groups.user.Apply(state.Get());
            Check(!state.Run("assert(SessionIsCampaign()==false and SessionIsCampaign(7)==false)","@none"));
            current=p.get();
            Check(!state.Run(campaign?"assert(SessionIsCampaign()==true)":"assert(SessionIsCampaign()==false)","@campaign"));
        }
        p.reset();
        Verify(*ptr,i);
        auto host=GameSessionManager::Create();
        Check(!host->Active() && host->LocalPlayer().mUnknown10==~0u);
        host->Host(source,key);
        Check(host->Active() && key.mUnknown2D && host->LocalPlayer().mUnknown10==index);
        Check(host->LocalPlayer().mUnknown2D);
        Check(host->ReadGame(copied) && copied.mPlayers.size()==1 && copied.mUnknown25==1);
    }
    void Assignments() {
        GSMGameData a,b;
        Fill(a,1);
        Fill(b,2);
        b.mPlayers=a.mPlayers;
        b.mOptions=a.mOptions;
        VerifyPlayers(b,Sorted(1));
        Check(b.mOptions==Options(1));
        auto set=[](float& slot,U bits){ std::memcpy(&slot,&bits,4); };
        auto word=[](float value){ U bits; std::memcpy(&bits,&value,4); return bits; };
        set(a.mUnknown1A8,0x7f812345);
        set(a.mUnknown1AC,0xff812345);
        set(a.mUnknown1B0,0x80000000);
        auto& player=a.mPlayers.begin()->second;
        set(player.mUnknown0C,0x7f812345);
        set(player.mUnknown38,0xff812345);
        auto copy=Moho::gsm::CopyGame(a);
        Check(word(copy.mUnknown1A8)==0x7fc12345 && word(copy.mUnknown1AC)==0xffc12345 &&
              word(copy.mUnknown1B0)==0x80000000);
        const auto& copied=copy.mPlayers.begin()->second;
        Check(&copied!=&player && word(copied.mUnknown0C)==0x7fc12345 &&
              word(copied.mUnknown38)==0xffc12345);
        Check(word(player.mUnknown0C)==0x7f812345 && word(player.mUnknown38)==0xff812345);
        GameSessionManager game(a,0);
        Check(game.ReadGame(b));
        Check(word(b.mUnknown1A8)==0x7fc12345 && word(b.mUnknown1AC)==0xffc12345 && word(b.mUnknown1B0)==0x80000000);
        auto& output=b.mPlayers.begin()->second;
        Check(word(output.mUnknown0C)==0x7fc12345 && word(output.mUnknown38)==0xffc12345);
    }
    void Save(FILE* f,U n) {
        Assignments();
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            GSMGameData v;
            Fill(v,i);
            Runtime(v,false);
            Manager(v,i);
            auto placed=Moho::gsm::CopyGame(v);
            Runtime(placed,true);
            Verify(placed,i);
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
    return anires::Run<gsmgame::Native>(argc>1 ? std::atoi(argv[1]):128,("gsmgame64-"+std::to_string(_getpid())+".tmp").c_str());
}
