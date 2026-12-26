#pragma once
// Test-only playback of UI acknowledgements measured in a local PC run.
#include "../src/moho/FrontEndData.h"
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace stockcampaign {
struct WaveTrial {
    struct Reply { int tick,number; };
    std::vector<Reply> schedule;
    std::string probe;
    std::size_t next=0;

    void Read(const char* script,const char* controls,bool allowEmpty=false) {
        std::ifstream lua(script,std::ios::binary);
        Require(bool(lua),"open local wave probe");
        probe.assign(std::istreambuf_iterator<char>(lua),std::istreambuf_iterator<char>());
        Require(!probe.empty() && !lua.bad(),"read local wave probe");
        std::ifstream file(controls);
        std::string row;
        int last=0;
        while (std::getline(file,row)) {
            std::istringstream fields(row);
            int tick=0,number=0;
            std::string more;
            Require((fields>>tick>>number) && !(fields>>more) &&
                    tick>last && tick<=10000 && number>0 && number<=512,
                    "invalid movie completion schedule");
            schedule.push_back({tick,number});
            last=tick;
        }
        Require(file.eof() && (allowEmpty || !schedule.empty()),"missing movie completion schedule");
    }

    void Begin(Moho::Sim& sim,lua_State* ui,lua_State* owner) {
        using stockskirmish::Script;
        Script(owner,"FrontEndData=FrontEndData or {}");
        Moho::RegisterFrontEndData(ui,owner);
        // Keep each original movie request and its script. Replace only
        // the wall-clock time of the UI reply with the recorded input.
        Script(ui,R"lua(
            local send=SimCallback
            local seen={}
            local mission=import('/lua/ui/game/missiontext.lua')
            local play=mission.PlayMFDMovie
            function mission.PlayMFDMovie(movie)
                assert(not seen[movie.ID])
                seen[movie.ID]=true
                return play(movie)
            end
            function SimCallback(data,...)
                if data.Func~='OnMovieFinished' then return send(data,...) end
            end
            function waveMovieFinished(number)
                local id='DIALOG_ID_'..number
                assert(seen[id], 'no pending movie '..id)
                seen[id]=nil
                send({Func='OnMovieFinished',Args=id})
            end
        )lua");
        lua_pushcfunction(sim.mLua,[](lua_State* L) -> int {
            if (lua_isstring(L,1)) std::puts(lua_tostring(L,1));
            return 0;
        });
        lua_setglobal(sim.mLua,"SC2_TEST_LOG");
        Script(sim.mLua,probe.c_str());
    }

    void BeforeTick(lua_State* ui,int tick) {
        if (next==schedule.size() || tick<schedule[next].tick) return;
        auto r=schedule[next++];
        Require(tick==r.tick,"missed movie response");
        std::printf("PC movie input %d %d\n",r.tick,r.number);
        auto call="waveMovieFinished("+std::to_string(r.number)+")";
        stockskirmish::Script(ui,call.c_str());
    }
};
}
