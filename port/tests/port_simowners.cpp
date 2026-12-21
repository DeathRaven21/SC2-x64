#include "simowners_fixture.h"
#include "../src/moho/SimOwnerArchive.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDBReflect.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityDBArchive.h"
#include "../src/moho/ResearchDB.h"
#include "../src/moho/ResearchArchive.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimResources.h"
#include <cstring>

namespace simowners {
using namespace Moho;
using namespace gpg;

struct Native {
    Sim sim;
    Native() {
        COMMANDDB_RegisterReflection();
        RESEARCH_RegisterArchive();
        ENTITYDB_RegisterArchive();
        RANDOM_RegisterReflection();
        SIMRESOURCES_RegisterReflection();
        SER_RunHelpers();
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record r{i};
            CRandomStream rng(r.Seed());
            U spare=0x3f800000u+i;
            std::memcpy(&rng.mSpare,&spare,sizeof spare);
            rng.mHasSpare=bool((i>>5)&1);
            CSimResources resources;
            for (U j=0;j<r.Count();++j) {
                int x=r.Edge(j);
                resources.Add(EResourceType(1+((i+j)&1)),{x,-x,7+x,14-x});
            }
            CCommandDB commands(&sim);
            CResearchCmdDB research(&sim);
            EntityDB entities;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegisterOwned(REF_MakeDynamic(&sim));
            sim_archive::WriteOwned(a,r.Present(0)?&rng:nullptr);
            for (int j=0;j<2;++j) sim_archive::WriteResources(a,r.Present(1)?&resources:nullptr);
            sim_archive::WriteOwned(a,r.Present(2)?&commands:nullptr);
            sim_archive::WriteOwned(a,r.Present(3)?&research:nullptr);
            sim_archive::WriteOwned(a,r.Present(4)?&entities:nullptr);
            Check(!a.mResets);
        }
    }
    void Load(FILE* f,U n) {
        auto rng=std::make_unique<CRandomStream>();
        auto resources=std::make_shared<CSimResources>();
        std::shared_ptr<CSimResources> alias;
        ISimResources* other=nullptr;
        auto commands=std::make_unique<CCommandDB>(&sim);
        auto research=std::make_unique<CResearchCmdDB>(&sim);
        auto entities=std::make_unique<EntityDB>();
        sim.mRandom=rng.get();
        sim.mResources=resources.get();
        sim.mCommandManager=commands.get();
        sim.mResearchCommands=research.get();
        sim.mEntities=entities.get();
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Record r{i};
            {
                BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
                a.PreRegister(REF_MakeDynamic(&sim));
                if (!i) {
                    CRandomStream* foreign=nullptr;
                    bool rejected=false;
                    try { sim_archive::ReadOwned(a,foreign,rng); }
                    catch (const std::logic_error&) { rejected=true; }
                    Check(rejected);
                    rejected=false;
                    try { sim_archive::ReadResources(a,other,resources); }
                    catch (const std::logic_error&) { rejected=true; }
                    Check(rejected);
                }
                sim_archive::ReadOwned(a,sim.mRandom,rng);
                sim_archive::ReadResources(a,sim.mResources,resources);
                sim_archive::ReadResources(a,other,alias);
                auto copy=alias;
                copy=resources;
                Check(!copy || copy.use_count()==4);
                copy.reset();
                sim_archive::ReadOwned(a,sim.mCommandManager,commands);
                sim_archive::ReadOwned(a,sim.mResearchCommands,research);
                sim_archive::ReadOwned(a,sim.mEntities,entities);
                for (auto& entry:a.mPointers) Check(entry.mState!=kTrackUnowned);
            }
            Check(rng.get()==sim.mRandom && bool(rng)==r.Present(0));
            if (rng) {
                CRandomStream expected(r.Seed());
                U spare;
                std::memcpy(&spare,&rng->mSpare,sizeof spare);
                Check(spare==0x3f800000u+i && rng->mHasSpare==bool((i>>5)&1));
                Check(rng->mTwister.Next()==expected.mTwister.Next());
            }
            Check(resources.get()==sim.mResources && bool(resources)==r.Present(1));
            Check(alias==resources && other==sim.mResources);
            if (resources) {
                Check(resources.use_count()==2 && alias.use_count()==2);
                Check(resources->Deposits().size()==r.Count());
                for (U j=0;j<r.Count();++j) {
                    auto& item=resources->Deposits()[j];
                    Check(item.area.x0==r.Edge(j) && item.type==EResourceType(1+((i+j)&1)));
                }
            }
            Check(commands.get()==sim.mCommandManager && bool(commands)==r.Present(2));
            if (commands) Check(commands->mSim==&sim && commands->mCommands.empty());
            Check(research.get()==sim.mResearchCommands && bool(research)==r.Present(3));
            if (research) Check(research->mSim==&sim && research->mCommands.empty());
            Check(entities.get()==sim.mEntities && bool(entities)==r.Present(4));
            if (entities) Check(entities->Entries().begin()==entities->Entries().end());
        }
        sim.mRandom=nullptr;
        sim.mResources=nullptr;
        sim.mCommandManager=nullptr;
        sim.mResearchCommands=nullptr;
        sim.mEntities=nullptr;
    }
};
} // namespace simowners

int main(int argc,char** argv) {
    return anires::Run<simowners::Native>(argc>1?std::atoi(argv[1]):512,"simowners64.tmp");
}
