#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/SkirmishSetup.h"
#include "../src/moho/VirtualFileSystem.h"
#include <algorithm>
#include <cctype>
#include <string>

namespace stockplay {
struct Launch {
    stockskirmish::Match match;
    int start=1,enemyStart=2;
    Moho::SkirmishSetup::Map map;
    bool inspect=false;
    // The SC session sends game speed on the connection separately from
    // the scenario table. Direct command-line launches use their own speed.
    bool menuSpeed=false;

    static int Faction(const std::string& name) {
        if (name=="uef") return 1;
        if (name=="cybran") return 2;
        if (name=="illuminate") return 3;
        throw std::runtime_error("Expected uef, cybran or illuminate");
    }
    static int Slot(const std::string& name) {
        if (name.size()!=1 || name[0]<'1' || name[0]>'8')
            throw std::runtime_error("Expected a starting slot from 1 to 8");
        return name[0]-'0';
    }
    void Read(int argc,char** argv,bool& ai,const char*& output) {
        using namespace Moho;
        std::string mode=argv[3];
        inspect=mode=="--inspect" || mode=="--inspect-ai";
        ai=mode=="--ai" || mode=="--inspect-ai";
        if (!inspect && mode!="--play" && mode!="--ai") throw std::runtime_error("Unknown play mode");
        for (int i=4;i<argc;i+=2) {
            if (i+1==argc) throw std::runtime_error("Missing launch option value");
            std::string flag=argv[i],arg=argv[i+1];
            if (flag=="--map") match.id=arg;
            else if (flag=="--faction") match.sides[0].faction=Faction(arg);
            else if (flag=="--opponent") match.sides[1].faction=Faction(arg);
            else if (flag=="--start") start=Slot(arg);
            else if (flag=="--enemy-start") enemyStart=Slot(arg);
            else if (flag=="--image" && inspect) output=argv[i+1];
            else throw std::runtime_error("Unknown skirmish option");
        }
        // Resolve arguments against the same stock frontend catalog that
        // provides the map paths and army names. No script paths from argv.
        if (auto packages=StockGameData::Open()) DISK_SetFileSystem(std::move(packages));
        else {
            DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
            DISK_GetFileSystem()->AddSearchPath("lua.old","/",false);
        }
        SkirmishSetup setup;
        setup.Load();
        DISK_SetFileSystem({});
        Select(setup);
    }
    // A save or replay carries resolved seat assignments. Never replace
    // those with the defaults used by the command-line two-army launch.
    void Recover(stockskirmish::Match resolved) {
        Moho::SkirmishSetup catalog;
        catalog.Load();
        Recover(std::move(resolved),catalog);
    }
    void Recover(stockskirmish::Match resolved,const Moho::SkirmishSetup& catalog) {
        auto* selected=catalog.FindMap(resolved.id);
        if (!selected) throw std::runtime_error("Unrecognized saved skirmish map");
        auto index=[&](const std::string& army) {
            for (std::size_t i=0;i<selected->starts.size();++i)
                if (selected->starts[i].army==army) return int(i+1);
            throw std::runtime_error("Unrecognized saved army start");
        };
        for (auto& seat:resolved.sides) index(seat.army);
        map=*selected;
        match=std::move(resolved);
        match.id=map.id;
        start=index(match.sides.front().army);
        enemyStart=match.sides.size()>1?index(match.sides[1].army):0;
    }
    void Select(const Moho::SkirmishSetup& catalog) {
        auto* selected=catalog.FindMap(match.id);
        if (!selected) throw std::runtime_error("Unknown skirmish map");
        map=*selected;
        if (start==enemyStart || start<1 || enemyStart<1 ||
            unsigned(std::max(start,enemyStart))>map.starts.size())
            throw std::runtime_error("Choose two distinct starting slots on this map");
        match.id=map.id;
        match.sides[0].army=map.starts[start-1].army;
        match.sides[1].army=map.starts[enemyStart-1].army;
        std::printf("Skirmish %s %d x %d %zu slots %s\n",
                    map.id.c_str(),map.width,map.height,map.starts.size(),map.name.c_str());
    }
};
} // namespace stockplay
