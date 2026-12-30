#pragma once
#include "stock_save_session.h"
#include "gpg/Str.h"
#include "../src/moho/CollisionBeam.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CUnitCommand.h"
#include <array>
#include <cstring>

// Exercise a team match at three different stages without a visible window.
// Each saved frame is compared to its own simulation, so the test follows
// changes to the AI instead of depending on a particular count of units.
namespace stockplay {
using Moho::CollisionBeam;
using Moho::Sim;
using stockskirmish::Require;

struct TeamSaveCheck {
    static constexpr std::array<int,3> times{2250,4180,5900};
    using Words=std::vector<unsigned>;
    std::array<Words,times.size()> expected;
    unsigned index=0;

    bool reopen=false,preplayed=false;
    std::string File(unsigned n) const {
        const auto id=reopen?std::string("copy"):std::to_string(GetCurrentProcessId());
        return "Team_"+id+"_"+std::to_string(times[n])+".sav";
    }
    static Words Snapshot(Sim& sim,Words* drones=nullptr) {
        Words result{unsigned(sim.mTick),unsigned(CollisionBeam::InstanceCount()),sim.mCommandSequence};
        auto scalar=[&](float f) {
            unsigned bits;
            std::memcpy(&bits,&f,sizeof bits);
            result.push_back(bits);
        };
        for (unsigned army=0;army<sim.mArmies.size();++army) {
            unsigned units=0;
            for (auto& [id,e]:sim.mEntities->ArmyRange(army)) {
                auto* unit=e?e->AsUnit():nullptr;
                if (!unit) continue;
                ++units;
                result.push_back(id);
                const auto& bp=unit->GetUnitBlueprint()->mBlueprintId;
                result.push_back(unsigned(bp.size()));
                result.insert(result.end(),bp.begin(),bp.end());
                auto p=unit->GetPosition();
                auto v=unit->GetVelocity();
                // The PC blends animation controls in ID order. The global
                // counter survives a match and a loaded clip keeps its ID.
                // This can change the last bits of a scaffold emitter when
                // it spawns a Cybran drone. Report these six values separately
                // between processes, retaining exact comparisons on reload.
                if (drones && bp=="uca0021") {
                    drones->push_back(id);
                    for (float f:{p.x,p.y,p.z,v.x,v.y,v.z}) {
                        unsigned bits;
                        std::memcpy(&bits,&f,sizeof bits);
                        drones->push_back(bits);
                    }
                } else {
                    for (float f:{p.x,p.y,p.z,v.x,v.y,v.z}) scalar(f);
                }
                scalar(unit->mVariable.mUnknown1C[0]); // health
                // Command IDs may be reassigned. Compare the running queue
                // in order, including the target and position of each order.
                const auto start=result.size();
                result.push_back(0);
                if (auto* q=unit->mCommandQueue) for (auto& ref:q->mCommands) {
                    auto* command=ref.Get();
                    if (!command) continue;
                    ++result[start];
                    auto target=command->mTarget.Snapshot();
                    result.push_back(unsigned(command->mVariable.mType));
                    result.push_back(unsigned(target.mType));
                    result.push_back(target.mEntity.value);
                    for (float f:{target.mPosition.x,target.mPosition.y,target.mPosition.z}) scalar(f);
                }
            }
            result.push_back(units);
        }
        gpg::MD5Context random;
        random.Init();
        sim.mRandom->AddToDigest(random);
        gpg::MD5Digest state{};
        random.Final(state.data());
        result.insert(result.end(),state.begin(),state.end());
        return result;
    }

    static std::string Digest(const Words& data) {
        gpg::MD5Context digest;
        digest.Init();
        digest.Update(data.data(),unsigned(data.size()*sizeof(unsigned)));
        gpg::MD5Digest value{};
        digest.Final(value.data());
        return gpg::MD5Context::Hex(value.data());
    }
    static void Report(Sim& sim) {
        Words drones{unsigned(sim.mTick)};
        auto data=Snapshot(sim,&drones);
        std::printf("Team state %d %s %s\n",sim.mTick,Digest(data).c_str(),Digest(drones).c_str());
    }

    static stockskirmish::Match Match() {
        stockskirmish::Match match;
        match.id="sc2_mp_001";
        match.sides.clear();
        int starts[]={1,6,5,8,3,4,2,7};
        for (unsigned i=0;i<8;++i) match.sides.push_back({
            "ARMY_"+std::to_string(starts[i]),1+int(i%3),1+int(i/4),i,i==0?"":i==7?"Cheat":"Normal"
        });
        match.settings={{"Victory","demoralization"},{"NoRushOption","Off"},{"TeamSpawn","random"},
                        {"FogOfWar","none"},{"GameSpeed","fast"}};
        return match;
    }

    int Create(const char* gameData) {
        auto match=Match();
        auto save=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
            stockworld::Session s(sim,client);
            s.Prepare("factory={}");
            for (unsigned n=0;n<times.size();++n) {
                while (sim.mTick<times[n] && !sim.mStopped) client.Advance();
                Require(sim.mTick==times[n] && !lua_gettop(sim.mLua),"Team save tick");
                expected[n]=Snapshot(sim);
                // The PC comparison supplies three existing slots. Play the
                // same lead-in and verify them without rewriting the input.
                if (!reopen && !slot.Save(File(n).c_str(),s)) throw std::runtime_error(slot.LastError());
                // Test the serialized name. The local loader can still find
                // the map via the scenario when the header is wrong.
                Moho::ScriptState user;
                auto saved=stocksave::detail::ReadSlot(File(n),user.Get());
                Require(gpg::STR_ToLower(saved.mName.c_str())==match.Base()+".scmap",
                        "Wrong team save map in launch header");
                std::printf("Team %s %d at %s\n",reopen?"reference":"save",sim.mTick,File(n).c_str());
            }
        };
        return stocksave::Run(true,save,gameData,nullptr,nullptr,nullptr,&match);
    }

    template<class Player> void Verify(Player& player) {
        auto& s=player.s;
        Require(index<times.size() && s.sim.mArmies.size()==8 && s.sim.mTick==times[index],
                "Missing team save");
        if (!reopen || preplayed)
            Require(Snapshot(s.sim)==expected[index],"Team units, motion, health, orders, beams or random state");
        Report(s.sim);
        auto* acu=s.receiver.FindUnit({0});
        bool alive=acu && !acu->mDead;
        Require(alive==(index==0),"Team commander state");
        player.Update(0);
        auto suffix=".team"+std::to_string(times[index])+".png";
        player.CapturePanel(suffix.c_str());
        for (int n=0;n<160 && !s.sim.mStopped;++n) {
            player.Beat();
            Report(s.sim);
        }
        player.Update(0);
        player.Render(true);
        Require(s.sim.mTick==times[index]+160 && !lua_gettop(s.sim.mLua),"Team resume ticks");
        std::printf("Team resumed %d to %d commander %d\n",times[index],s.sim.mTick,alive);
        ++index;
    }
};
} // namespace stockplay
