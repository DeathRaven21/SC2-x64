#include "launchsave_fixture.h"
#include "../src/moho/SavedGameLaunch.h"
#include "../src/moho/SavedGameWriter.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace launchsave {
using namespace gpg;
using namespace Moho;

struct Native {
    Native() {
        SESSION_RegisterSavedGame();
        SER_RunHelpers();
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
        U k=0;
        for (auto& [key,value]:data->mSelectionSets) {
            Check(key==expected[k].first && value==expected[k].second);
            ++k;
        }
        Check(info.mCommandSources.size()==1);
        auto& source=info.mCommandSources.front();
        Check(!source.mIndex && source.mId==~0u && source.mName==Player(i));
        Check(info.mArmies.size()==saveheader::Count(i));
        for (auto& army:info.mArmies)
            Check(army.mCommandSources.Contains(0) && !army.mCommandSources.Contains(1));
        Check(launch.mClients->ClientCount()==1);
        auto* client=launch.mClients->Client(0);
        Check(client && !client->mIndex && !client->mId && launch.mClients->LocalClient()==client);
        SSavedGameArmyInfo tail;
        archive->Read(RTYPE_Of<SSavedGameArmyInfo>(),&tail,nullptr);
        Output(i,launch.mName,client->mNickname,info.mScenarioInfo,tail.mName);
    }
};
} // namespace launchsave

int main(int argc,char** argv) {
    return launchsave::Run<launchsave::Native>(argc>1 ? std::atoi(argv[1]):128,"loadgame64-");
}
