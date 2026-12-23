#pragma once
#include "stock_save_session.h"
#include "../src/moho/CollisionBeam.h"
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

    static std::string File(unsigned n) {
        return "Team_"+std::to_string(GetCurrentProcessId())+"_"+std::to_string(times[n])+".sav";
    }
    static Words Snapshot(Sim& sim) {
        Words result{unsigned(sim.mTick),unsigned(CollisionBeam::InstanceCount())};
        for (unsigned army=0;army<sim.mArmies.size();++army) {
            unsigned units=0;
            for (auto& [id,e]:sim.mEntities->ArmyRange(army)) {
                auto* unit=e?e->AsUnit():nullptr;
                if (!unit) continue;
                ++units;
                result.push_back(id);
                auto p=unit->GetPosition();
                for (float f:{p.x,p.y,p.z}) {
                    unsigned bits;
                    std::memcpy(&bits,&f,sizeof bits);
                    result.push_back(bits);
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
                if (!slot.Save(File(n).c_str(),s)) throw std::runtime_error(slot.LastError());
                std::printf("Team save %d at %s\n",sim.mTick,File(n).c_str());
            }
        };
        return stocksave::Run(true,save,gameData,nullptr,nullptr,nullptr,&match);
    }

    template<class Player> void Verify(Player& player) {
        auto& s=player.s;
        Require(index<times.size() && s.sim.mArmies.size()==8 && s.sim.mTick==times[index],
                "Missing team save");
        Require(Snapshot(s.sim)==expected[index],"Team identities, positions, effects or random state");
        auto* acu=s.receiver.FindUnit({0});
        bool alive=acu && !acu->mDead;
        Require(alive==(index==0),"Team commander state");
        player.Update(0);
        auto suffix=".team"+std::to_string(times[index])+".png";
        player.CapturePanel(suffix.c_str());
        for (int n=0;n<160 && !s.sim.mStopped;++n) player.Beat();
        player.Update(0);
        player.Render(true);
        Require(s.sim.mTick==times[index]+160 && !lua_gettop(s.sim.mLua),"Team resume ticks");
        std::printf("Team resumed %d to %d commander %d\n",times[index],s.sim.mTick,alive);
        ++index;
    }
};
} // namespace stockplay