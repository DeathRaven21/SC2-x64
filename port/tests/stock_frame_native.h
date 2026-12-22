#pragma once
#include "../src/moho/SimFrame.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/WorldParticles.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <stdexcept>

namespace stockskirmish {
using namespace Moho;

// Consume only the viewer's frame. A hidden record must not survive into
// the next beat, and an update needs a matching constant record first.
class FrameCheck {
    struct EntitySample {
        gpg::Vector3 position{};
        float health=0,progress=0;
        bool partial=false;
    };
    std::map<unsigned,EntitySample> entities;
    std::set<unsigned> units;
    std::set<int> commands,retired;
    unsigned beats=0,sounds=0,lights=0,updates=0,hidden=0,stats=0,killedProps=0;
    bool beams=false,trails=false,particles=false;
    ScopedWeakPtr<UserEntity> commanderLink;
    int shake=0,victory=0,defeat=0;
    bool stopped=false;
    static void Check(bool ok,const char* why) {
        if (!ok) throw std::runtime_error(why);
    }
public:
    void Consume(const Sim& sim,const SimFrame& frame,const UserFrameReceiver& user) {
        auto& u=frame.mUpdates;
        Check(frame.mBeat==beats && frame.mBeat+1==sim.mBeat && frame.mTick==sim.mTick &&
              frame.mFocusArmy==0 && frame.mTickComplete!=frame.mStopped,"invalid snapshot clock");
        Check(!sim.mBeatComplete && !sim.mTickComplete && sim.mEntities->mDeferred.empty(),
              "pending simulation changes after publication");
        Check(u.mArmies.size()==2 && frame.mResearchChanges.size()==2,"incomplete army snapshot");
        if (!beats) {
            Check(frame.mNewArmies.size()==2 && frame.mResearchDefinitions.size()==2 &&
                  !frame.mResearchDefinitions[0].empty() && !frame.mResearchDefinitions[1].empty(),
                  "missing starting army or research definitions");
            Check(frame.mAddedDecals.size()==72 && frame.mNewEntities.size()>=2207 &&
                  frame.mNewUnits.size()==3,"initial view should contain local units and terrain");
        } else Check(frame.mNewArmies.empty() && frame.mResearchDefinitions.empty(),
                     "army definitions sent twice");
        for (auto& v:frame.mNewEntities)
            Check(entities.try_emplace(v.mEntity.value).second,"duplicate visible entity");
        for (auto& v:frame.mNewUnits) {
            auto id=v.mEntity.mEntity.value;
            Check(entities.try_emplace(id).second && units.insert(id).second,"duplicate visible unit");
        }
        if (!beats) {
            Check(units==std::set<unsigned>{0,1,2},"starting units leaked across armies");
            commanderLink.Set(user.FindUnit({0}));
            Check(commanderLink.Get() && user.FindUnit({0})->mPoses[1],"missing initial commander pose");
        }
        for (auto& v:u.mEntities) {
            auto it=entities.find(v.mId.value);
            Check(it!=entities.end(),"missing constant record before entity update");
            auto& e=it->second;
            e.position=v.mData.mTransform28.position;
            e.health=v.mData.mUnknown1C[0];
            e.progress=v.mData.mUnknown64;
            e.partial|=e.progress>0 && e.progress<1;
        }
        for (auto& v:u.mUnits) Check(units.count(v.mId.value),"update for unknown unit");
        // A destroyed prop leaves the ID index through its own frame list.
        // A fading mesh outside vision can still outlive that ID.
        for (auto id:frame.mKilledProps) {
            Check(!units.count(id.value) && entities.erase(id.value)==1,"unknown destroyed prop");
            Check(!user.Entries().count(id.value),"destroyed prop kept its visible ID");
            ++killedProps;
        }
        for (auto id:frame.mHiddenEntities) {
            Check(entities.erase(id.value)==1,"unknown hidden entity");
            units.erase(id.value);
        }
        Check(user.beat==beats && user.tick==frame.mTick && user.stopped==frame.mStopped &&
              user.Entries().size()==entities.size(),"viewer state diverged from frame");
        Check(bool(commanderLink.Get())==bool(units.count(0)) && commanderLink.Get()==user.FindUnit({0}),
              "commander reference did not follow visibility");
        if (frame.mWorldParticles) {
            beams|=!frame.mWorldParticles->beams.empty();
            trails|=!frame.mWorldParticles->trails.empty();
            for (const auto& p:frame.mWorldParticles->particles) {
                Check(std::isfinite(p.position.x) && std::isfinite(p.position.y) &&
                      std::isfinite(p.position.z),"invalid particle position");
                particles|=p.lifetime>0 && p.textures[0] && !p.textures[0]->GetName().empty();
            }
        }
        for (auto& entry:u.mNewCommands) commands.insert(entry.mId);
        for (auto id:u.mRemovedCommandIds) retired.insert(id);
        if (!shake && !frame.mCameraShakes.empty()) shake=frame.mTick;
        if (!defeat && u.mArmies[0].mUnknown160) defeat=frame.mTick;
        if (!victory && frame.mVictoryStats) {
            Check(frame.mArmyStatsSyncRequested,"missing victory statistics request");
            victory=frame.mTick;
        }
        Check(!u.mArmies[1].mUnknown160,"unexpected defeat of second player");
        stopped=frame.mStopped;
        stats+=frame.mArmyStatsSyncRequested;
        sounds+=unsigned(u.mSounds.size());
        lights+=unsigned(frame.mNewLights.size());
        hidden+=unsigned(frame.mHiddenEntities.size());
        updates+=unsigned(u.mEntities.size());
        ++beats;
    }
    void Finish(const Sim& sim,bool ai) const {
        Check(beats && stats && sounds,"missing frames, score or sound events");
        if (ai) {
            Check(beams && trails,"missing camera-visible combat effects");
            Check(particles,"missing live textured emitter particles");
            Check(HasFinalOutcome(sim),"incomplete end of game");
            std::printf("outcome shake %d defeat %d victory %d stopped %d\n",shake,defeat,victory,sim.mTick);
        } else {
            Check(!stopped && !victory && !defeat && beats==460,"unexpected human game outcome");
            for (int id:{117,118,119})
                Check(commands.count(id) && retired.count(id),"unpublished build or move command");
            int complete=0;
            for (auto id:units) {
                auto& sample=entities.at(id);
                if (sample.partial && sample.progress==1 && sample.health==3000) ++complete;
            }
            Check(complete==2,"both completed generators should be visible");
            auto* entity=sim.mEntities->Find(EntId{0});
            auto* commander=entity ? entity->AsUnit():nullptr;
            Check(commander && units.count(0),"missing commander after move");
            auto actual=commander->GetPosition(),sent=entities.at(0).position;
            Check(std::hypot(sent.x-actual.x,sent.z-actual.z)<.001f,"stale commander position");
        }
        if (killedProps) std::printf("destroyed props %u\n",killedProps);
        std::printf("frames %u updates %u hidden %u sounds %u lights %u stats %u\n",
                    beats,updates,hidden,sounds,lights,stats);
    }
private:
    bool HasFinalOutcome(const Sim& sim) const {
        return stopped && shake>0 && defeat>=shake && victory>=defeat &&
               sim.mTick>victory && sim.mStopped && sim.mOthersEjected &&
               !units.count(0) && hidden && lights;
    }
};
} // namespace stockskirmish
