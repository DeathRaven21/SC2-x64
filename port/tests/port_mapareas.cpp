#include "mapareas_fixture.h"
#include "../src/moho/SimMapArchive.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/SimFrame.h"
#include "../src/moho/STIMap.h"
#include "gpg/Archive.h"

namespace mapareas {
using namespace Moho;

struct Native {
    Sim sim;
    SimControlState& state=SIM_Control(sim);
    void Save(FILE* file,Input input) {
        STIMap map(128,64);
        if (!map.SetPlayableArea(input.Playable())) std::abort();
        for (unsigned i=0;i<input.Count();++i) state.mSavedRects.push_back(input.Area(i));
        state.mFrameRects.push_back(input.Area(-2));
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        WriteMapAreas(a,map,state);
    }
    void Load(FILE* file,Input input) {
        STIMap map(64,32);
        map.SetPlayableArea({3,4,55,21});
        state.mSavedRects.resize(input.Old());
        state.mFrameRects.resize(input.Pending(),input.Area(-1));
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        ReadMapAreas(a,map,state);
        Emit(map.PlayableArea());
        EntityDB entities;
        CCommandDB commands(&sim);
        CResearchCmdDB research(&sim);
        sim.mEntities=&entities;
        sim.mCommandManager=&commands;
        sim.mResearchCommands=&research;
        SimFramePublisher publisher(sim);
        auto frame=publisher.Publish();
        if (!state.mFrameRects.empty() || state.mSavedRects.size()!=input.Count() ||
            frame.mRects.size()!=(input.Count()?input.Count():input.Pending())) std::abort();
        for (auto area:state.mSavedRects) Emit(area);
        for (auto area:frame.mRects) Emit(area);
        if (!publisher.Publish().mRects.empty()) std::abort();
    }
};
} // namespace mapareas

int main(int argc,char** argv) {
    gpg::SER_RunHelpers();
    return mapareas::Run<mapareas::Native>(argc,argv);
}
