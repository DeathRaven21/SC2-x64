#pragma once
#include "../src/moho/StockGameData.h"
#include "gpg/RuntimeD3D10.h"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <vector>

namespace stockplay {
// The desktop launcher works directly from the game's own file index.
// Keep the earlier staged archive interface for individual test fixtures.
struct PCGameFiles {
    std::unique_ptr<Moho::StockGameData> files;
    std::string data,effects,title="--frontend";
    std::vector<char*> command;
    void Open(int& argc,char**& argv) {
        if (argc<2 || std::strcmp(argv[1],"--game")) return;
        if (argc<3 || !*argv[2]) throw std::runtime_error("Pass the local game directory after --game");
        namespace fs=std::filesystem;
        auto root=fs::canonical(argv[2]);
        // Saves, preferences, replays and captures belong to the player.
        for (auto path=fs::canonical(fs::current_path());;path=path.parent_path()) {
            if (fs::equivalent(path,root))
                throw std::runtime_error("Choose a player working directory outside the game data");
            if (path==path.root_path()) break;
        }
        std::string requested;
        for (int i=3;i+1<argc;++i)
            if (!_stricmp(argv[i],"/language")) { requested=argv[i+1]; break; }
        files=std::make_unique<Moho::StockGameData>(root.string(),requested);
        std::printf("PC language %s\n",Moho::StockGameData::Language());
        gpg::gal::BuiltinEffects10::SetGameDirectory(root.c_str());
        data=(root/"gamedata").string();
        effects=(root/"gamedata"/"effects.scd").string();
        command={argv[0],data.data(),effects.data()};
        if (argc==3 || std::strncmp(argv[3],"--",2)) command.push_back(title.data());
        command.insert(command.end(),argv+3,argv+argc);
        argc=int(command.size());
        command.push_back(nullptr);
        argv=command.data();
        std::printf("PC file index %u packages %u entries\n",files->Packages(),files->Entries());
    }
};
} // namespace stockplay
