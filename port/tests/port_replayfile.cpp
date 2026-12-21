#include "../src/moho/ReplayFile.h"
#include "replayfile_fixture.h"

namespace replayfile {
using namespace Moho;
struct Buffer : gpg::Stream {
    char bytes[32768]{};
    Buffer() {
        mWriteStart=mWritePos=bytes;
        mWriteEnd=bytes+sizeof(bytes);
    }
    void Rewind(unsigned size) {
        mReadStart=mReadPos=bytes;
        mReadEnd=bytes+size;
    }
};
void Run(unsigned i) {
    Case test(i);
    LaunchInfoNew launch;
    launch.mScenarioMods=test.mods;
    launch.mScenarioInfo=test.scenario;
    launch.mRandomSeed=test.seed;
    launch.mUnknown88=test.cheats;
    for (U j=0;j<test.names.size();++j)
        launch.mCommandSources.push_back({99u+j,test.names[j],test.players[j]});
    launch.mTeamInfo=test.teams;
    for (auto& ids:test.controls) {
        auto& army=launch.mArmies.emplace_back();
        for (auto id:ids) army.mCommandSources.Add(id);
    }
    Buffer stream;
    Check(WriteReplayHeader(stream,test.name,launch));
    auto size=unsigned(stream.mWritePos-stream.bytes);
    ReplayHeader loaded;
    if (i<16) {
        for (unsigned k=0;k<size;++k) {
            stream.Rewind(k);
            Check(!ReadReplayHeader(stream,loaded));
        }
    }
    stream.Rewind(size+1);
    Check(ReadReplayHeader(stream,loaded) && loaded.mInfo && stream.mReadPos==stream.bytes+size);
    auto& v=*loaded.mInfo;
    Check(loaded.mName==test.name && v.mScenarioMods==test.mods && v.mScenarioInfo==test.scenario);
    Check(v.mRandomSeed==test.seed && v.mUnknown88==test.cheats && v.mUnknown68==-1);
    Check(v.mTeamInfo==test.teams && v.mArmies.size()==test.teams.size());
    Check(v.mCommandSources.size()==test.names.size() &&
          unsigned(loaded.mSources.Count())==test.names.size());
    for (U j=0;j<test.names.size();++j) {
        auto& source=v.mCommandSources[j];
        Check(loaded.mSources.Contains(j) && source.mName==test.names[j] &&
              source.mId==test.players[j] && source.mIndex==j);
    }
    for (U j=0;j<test.teams.size();++j) {
        auto& controls=v.mArmies[j].mCommandSources;
        Check(unsigned(controls.Count())==test.controls[j].size());
        for (auto id:test.controls[j]) Check(controls.Contains(id));
    }
    Show(i,stream.bytes,size);
}
} // namespace replayfile
int main(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) replayfile::Run(i);
}
