#include "launchsave_fixture.h"
#include "SavedGameSession.h"
#include "../src/moho/SavedGameLaunch.h"
#include "../src/moho/SavedGameWriter.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace launchsave {
using namespace gpg;
using namespace Moho;

static void LoadCallbacks(const std::string& path,U i) {
    SessionPhase phase;
    SessionLaunchQueue queue(phase);
    SavedGameSession session(queue);
    LuaInitGroups groups;
    LoadSavedGameBinding binding(groups,session);
    ScriptState state;
    auto* form=groups.user.First();
    Check(form && !std::strcmp(form->Name(),"LoadSavedGame") && !std::strcmp(form->Help(),"bool LoadSavedGame(filename)"));
    groups.user.Apply(state.Get());
    std::string error,detail;
    for (bool named:{true,false}) {
        session.load=[=](const std::string&,lua_State*) -> SavedGameLaunch {
            if (named) throw SaveLoadError("LocalizedFailureName","save load failure");
            throw std::runtime_error("save load failure");
        };
        Check(!state.Run(named?"local ok,c,d=LoadSavedGame('test'); assert(ok==false and c=='LocalizedFailureName' and d==nil)"
                              :"local ok,c,d=LoadSavedGame('test'); assert(ok==false and c=='InternalError' and d=='save load failure')",
                              "@failure"));
        Check(!session.Launch("fake",state.Get(),error,detail));
        Check(error=="LocalizedFailureName" && detail==(named?"":"save load failure"));
    }
    error.clear();
    detail.clear();
    session.load={};
    U calls=0;
    bool expectLoaded=true;
    session.scenario=[&](const char* kind,const char* file,GameSessionManager* manager,bool useManager) {
        Check(bool(manager)==expectLoaded && !std::strcmp(kind,"scenario") && path==file);
        Check(useManager==(expectLoaded && !(i&1)));
        ++calls;
    };
    auto current=GameSessionManager::Create();
    auto verify=[&](GameSessionManager* fallback=nullptr) {
        auto launch=queue.Take();
        Check(phase.phase==1 && launch && !queue.Pending() && !launch->mLocalIndex);
        Check(expectLoaded?bool(launch->mManager):launch->mManager.get()==fallback);
        Check(!launch->mFlag24 && !launch->mReplay && !launch->mFlag26);
        if (expectLoaded) Check(launch->mManager->Active());
        auto* info=launch->mInfo->AsLoad();
        Check(info && info->mUnknown68==Focus(i) && launch->mName==saveheader::Name(i,21));
        SSavedGameArmyInfo tail;
        info->mArchive->Read(RTYPE_Of<SSavedGameArmyInfo>(),&tail,nullptr);
        Check(tail.mName==saveheader::Name(i,35));
    };
    phase.phase=9;
    auto code="assert(LoadSavedGame('"+path+"'))";
    Check(!state.Run(code.c_str(),"@load") && !calls && !lua_gettop(state.Get()));
    verify();
    session.load=[&](const std::string& file,lua_State* L) {
        SavedGameReader reader(file);
        Check(reader.Open());
        auto loaded=PrepareSavedGameLaunch(reader,L);
        Check(loaded.mManager.has_value());
        loaded.mManager->mGame.mUnknownDD=(i&1)!=0;
        if (!expectLoaded) loaded.mManager.reset();
        return loaded;
    };
    phase.phase=9;
    Check(session.Launch(path,state.Get(),error,detail));
    Check(calls==1 && error.empty() && detail.empty());
    verify();
    expectLoaded=false;
    for (bool enabled:{true,false}) {
        phase.phase=9;
        session.currentManager=[&]{ return enabled?current:nullptr; };
        Check(session.Launch(path,state.Get(),error,detail));
        verify(enabled?current.get():nullptr);
    }
    session.currentManager={};
    phase.phase=9;
    session.load={};
    Check(!session.Launch(path+".absent",state.Get(),error,detail));
    Check(error=="InvalidFormat" && detail.empty() && !queue.Pending() && phase.phase==9 && calls==3);
    std::printf("load %u %u\n",i,calls);
}

struct Native {
    Native() {
        SESSION_RegisterSavedGame();
        SER_RunHelpers();
        std::unique_ptr<LaunchInfoBase> incomplete;
        incomplete.reset();
        auto record=std::make_shared<SSessionSaveData>();
        auto* load=new LaunchInfoLoad;
        load->mUnknownA0=record;
        incomplete.reset(load);
        Check(record.use_count()==2);
        incomplete.reset();
        Check(record.use_count()==1);
    }
    static void Write(const std::string& path,U i) {
        SSavedGameHeader h;
        h.mSessionName=saveheader::Name(i,21);
        h.mFocusArmy=Focus(i);
        h.mScenarioInfo=saveheader::Name(i,22);
        for (U j=0;j<saveheader::Count(i);++j) h.mArmies.push_back({saveheader::Name(i,j)});
        if (saveheader::HasOriginal(i)) {
            auto original=std::make_shared<LaunchInfoNew>();
            original->mScenarioMods=Mods(i);
            original->mRandomSeed=saveheader::Seed(i);
            h.mLaunch=original;
        }
        auto data=std::make_shared<SSessionSaveData>();
        for (auto& entry:sessionser::Inputs(i)) data->mSelectionSets.emplace(entry);
        SavedGameWriter writer(path,"");
        Check(writer.Begin(std::move(h)));
        writer.WriteSession(data,{});
        SSavedGameArmyInfo tail{saveheader::Name(i,35)};
        writer.Writer().Write(RTYPE_Of<SSavedGameArmyInfo>(),&tail,nullptr);
        writer.Complete({true,{}});
    }
    static void Load(const std::string& path,U i) {
        ScriptState state;
        Check(!state.Run("__active_mods='old'","@setup"));
        SavedGameLaunch launch;
        ReadArchive* archive;
        LaunchInfoBase* original;
        {
            SavedGameReader reader(path);
            Check(reader.Open());
            archive=reader.mArchive.get();
            original=reader.mHeader.mLaunch.get();
            launch=PrepareSavedGameLaunch(reader,state.Get());
            Check(!reader.mArchive);
        }
        auto& info=*launch.mInfo;
        Check(archive && info.mArchive.get()==archive && info.mOriginal.get()==original);
        Check(info.Restart().get()==original);
        Check(!launch.mLocalIndex && launch.mManager.has_value() && !launch.mManager->mPresent);
        Check(!launch.mFlag24 && !launch.mFlag25 && !launch.mFlag26);
        Check(!info.mUnknown88 && info.mUnknown68==Focus(i) && info.mScenarioMods==Mods(i));
        Check(!lua_gettop(state.Get()) && !state.Run(VerifyMods(i),"@mods"));
        auto expected=sessionser::Expected(i);
        auto data=launch.Session();
        Check(data && data.use_count()==2 && data->mSelectionSets.size()==expected.size());
        {
            auto copy=data;
            { auto copied=copy; Check(copied==data && data.use_count()==4); }
            std::shared_ptr<SSessionSaveData> alias;
            alias=copy;
            alias=copy;
            Check(alias.get()==data.get() && data.use_count()==4);
            alias.reset();
            Check(data.use_count()==3);
        }
        Check(data.use_count()==2);
        U k=0;
        for (auto& [key,value]:data->mSelectionSets) {
            Check(key==expected[k].first && value==expected[k].second);
            ++k;
        }
        Check(info.mCommandSources.size()==1);
        auto& source=info.mCommandSources.front();
        Check(!source.mIndex && source.mId==~0u && source.mName==Player(i));
        Check(info.mArmies.size()==saveheader::Count(i));
        U id=96;
        for (auto& army:info.mArmies) {
            Check(army.mCommandSources.Contains(0) && !army.mCommandSources.Contains(1));
            auto copy=army;
            copy.mCommandSources.Add(id);
            Check(copy.mCommandSources.Contains(0) && copy.mCommandSources.Contains(id));
            Check(!army.mCommandSources.Contains(id++));
        }
        Check(launch.mClients->ClientCount()==1);
        auto* client=launch.mClients->Client(0);
        Check(client && !client->mIndex && !client->mId && launch.mClients->LocalClient()==client);
        SSavedGameArmyInfo tail;
        archive->Read(RTYPE_Of<SSavedGameArmyInfo>(),&tail,nullptr);
        Output(i,launch.mName,client->mNickname,info.mScenarioInfo,tail.mName);
        if (i<42 || i%16==0) LoadCallbacks(path,i);
    }
};

// Optional private comparison using a supplied PC skirmish. The byte stream
// includes seat data. Keep the output local and compare it as binary.
static void Describe(const char* stage,const SessionLaunch& pending,const LaunchInfoNew& fresh) {
    const auto& loaded=*pending.mInfo;
    const unsigned count=unsigned(fresh.mTeamInfo.size());
    Check(count>=2 && count<=8 && count==loaded.mArmies.size());
    Check(!pending.mLocalIndex && pending.mClients && pending.mClients->ClientCount()==1);
    std::printf("%s map %s seats %u local %u\n",stage,pending.mName.c_str(),count,pending.mLocalIndex);
    for (unsigned i=0;i<count;++i) {
        const auto& block=fresh.mTeamInfo[i];
        const auto& sources=loaded.mArmies[i].mCommandSources;
        Check(sources.Contains(0) && sources.GetNext(0)==sources.Max());
        std::printf("seat %u source 0 bytes %u\n",i,unsigned(block.size()));
        std::fwrite(block.data(),1,block.size(),stdout);
        std::putchar('\n');
    }
}
int ReadSlot(const std::string& path) {
    SESSION_RegisterSavedGame();
    SER_RunHelpers();
    SessionPhase phase;
    SessionLaunchQueue queue(phase);
    SavedGameSession session(queue);
    ScriptState state;
    std::string error,detail;
    if (!session.Launch(path,state.Get(),error,detail)) {
        std::fprintf(stderr,"native menu rejected save\n");
        return 3;
    }
    auto loaded=queue.Take();
    Check(loaded && loaded->mInfo);
    auto* saved=loaded->mInfo->AsLoad();
    Check(saved && saved->mOriginal);
    Describe("load",*loaded,*saved->mOriginal);
    SessionRestartData restart;
    restart.Capture(*loaded);
    Check(restart.Begin(queue));
    auto next=queue.Take();
    Check(next && next->mInfo && next->mInfo->AsNew());
    Describe("restart",*next,*next->mInfo->AsNew());
    return 0;
}
} // namespace launchsave

int main(int argc,char** argv) {
    if (argc==3 && !std::strcmp(argv[1],"--slot")) return launchsave::ReadSlot(argv[2]);
    return launchsave::Run<launchsave::Native>(argc>1 ? std::atoi(argv[1]):128,"loadgame64-");
}
