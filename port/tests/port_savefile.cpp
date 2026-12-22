#include "savefile_fixture.h"
#include "gsmgame_native.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/SavedGameFile.h"

namespace savefile {
using namespace gpg;
using namespace Moho;

struct Native {
    Native() {
        SESSION_RegisterSavedGame();
        SER_RunHelpers();
        std::shared_ptr<FILE> shared(nullptr,SFileStarCloser{});
        Check(!shared && shared.use_count()==1);
        Check(std::get_deleter<SFileStarCloser>(shared)!=nullptr);
        Check(std::get_deleter<GSMGameData>(shared)==nullptr);
    }
    static void Write(FILE* f,U i) {
        SSavedGameHeader h;
        h.mFileVersion=int(FileVersion(i));
        h.mSessionName=saveheader::Name(i,21);
        h.mScenarioInfo=saveheader::Name(i,22);
        h.mFocusArmy=int(saveheader::Focus(i));
        for (U j=0;j<saveheader::Count(i);++j) h.mArmies.push_back({saveheader::Name(i,j)});
        if (saveheader::HasOriginal(i)) {
            auto launch=std::make_shared<LaunchInfoNew>();
            launch->mScenarioMods=saveheader::Name(i,24);
            launch->mScenarioInfo=saveheader::Name(i,25);
            launch->mRandomSeed=saveheader::Seed(i);
            h.mLaunch=std::move(launch);
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        RRef owner{};
        a.Write(RTYPE_Of<SSavedGameHeader>(),&h,&owner);
        a.Reset(false);
        auto session=std::make_shared<SSessionSaveData>();
        for (auto& entry:sessionser::Inputs(i)) session->mSelectionSets.emplace(entry);
        WriteSessionSaveData(a,session,&owner);
        a.Reset(false);
        a.WriteBool(Manager(i));
        if (Manager(i)) {
            GSMGameData game;
            gsmgame::Fill(game,i);
            a.Write(RTYPE_Of<GSMGameData>(),&game,&owner);
            a.WriteUInt(Index(i));
        }
        a.Reset(false);
        SSavedGameArmyInfo tail{saveheader::Name(i,35)};
        a.Write(RTYPE_Of<SSavedGameArmyInfo>(),&tail,nullptr);
    }

    static void Read(const char* path,U i) {
        Check(IsSavedGame(path)==HasBlock(i));
        U loads=0;
        {
            SavedGameReader reader(path);
            Check(reader.mPath==path && !reader.mArchive);
            for (int pass=0;pass<(Valid(i) ? 2:1);++pass) {
                Check(reader.Open()==Valid(i));
                if (!HasBlock(i)) break;
                auto& h=reader.mHeader;
                Check(reader.mArchive && U(h.mFileVersion)==FileVersion(i));
                if (!Valid(i)) break;
                Check(h.mSessionName==saveheader::Name(i,21) && h.mScenarioInfo==saveheader::Name(i,22));
                Check(U(h.mFocusArmy)==saveheader::Focus(i));
                Check(h.mArmies.size()==saveheader::Count(i));
                for (U j=0;j<saveheader::Count(i);++j) Check(h.mArmies[j].mName==saveheader::Name(i,j));
                Check(bool(h.mLaunch)==saveheader::HasOriginal(i));
                if (h.mLaunch) Check(h.mLaunch->AsNew()->mRandomSeed==saveheader::Seed(i));
                auto session=reader.ReadSession();
                Check(session && session->mVersion2);
                auto expected=sessionser::Expected(i);
                Check(session->mSelectionSets.size()==expected.size());
                U j=0;
                for (auto& [key,value]:session->mSelectionSets) {
                    Check(key==expected[j].first && value==expected[j].second);
                    ++j;
                }
                auto manager=reader.ReadManager();
                ++loads;
                Check(manager.mPresent==Manager(i));
                if (Manager(i)) {
                    Check(manager.mIndex==Index(i));
                    gsmgame::Verify(manager.mGame,i);
                } else {
                    Check(!manager.mIndex && manager.mGame.mPlayers.empty() && manager.mGame.mOptions.empty());
                    Check(manager.mGame.mUnitCap==500 && manager.mGame.mVictory=="demoralization");
                }
                SSavedGameArmyInfo tail;
                reader.mArchive->Read(RTYPE_Of<SSavedGameArmyInfo>(),&tail,nullptr);
                Check(tail.mName==saveheader::Name(i,35));
                Check(reader.mArchive->mTypes.size()==1 && reader.mArchive->mPointers.empty());
            }
        }
        std::printf("file %u %u\n",loads,Valid(i));
    }
};
} // namespace savefile

int main(int argc,char** argv) {
    return savefile::Run<savefile::Native>(argc>1 ? std::atoi(argv[1]):128,"savefile64-header.tmp");
}
