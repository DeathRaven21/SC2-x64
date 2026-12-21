#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <direct.h>
#include <string>

namespace palette {
using Color=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }
inline std::string Sample(int group) {
    std::string s=R"(GameColors={
        CivilianArmyColor="BurlyWood", UnidentifiedColor="FF808080",
        PlayerColors={"112233","0x010101","FFFFFfFF","red","LightGoldenrodYellow","345678"},
        SecondaryPlayerColors={"FFE0D044","FFFF0000",42,false,"violet","darkgreen"},
        ArmyColors={"FF334455","123456","RoyalBlue","blue","123456",false},)";
    if (group%2) {
        s+="FactionColors={";
        for (int f=0;f<3;++f) {
            s+="{";
            for (int i=0;i<6;++i) {
                char item[128];
                std::snprintf(item,sizeof item,
                    "{primary='%08x',secondary='%08x',icon=%s},",
                    0xff000000u+f*1234+i,0xec000000u+group*32+i*3+f,
                    i==2 ? "false" : i==3 ? "'broken'" : "'33ee66'");
                s+=item;
            }
            s+="},";
        }
        s+="},";
    }
    return s+"}\n";
}
inline const char* Directory="tmp_palette";
inline const char* File="tmp_palette/gameColors.lua";
template<class VM> int Run(int n,bool input) {
    const int rounds=input ? 1 : 4;
    Check(!_mkdir(Directory));
    for (int g=0;g<rounds;++g) {
        auto s=Sample(g);
        if (input) {
            s.clear();
            char block[4096];
            while (auto size=std::fread(block,1,sizeof block,stdin)) {
                Check(s.size()+size<=65536);
                s.append(block,size);
            }
        }
        auto file=std::fopen(File,"wb");
        Check(file && std::fwrite(s.data(),1,s.size(),file)==s.size() && !std::fclose(file));
        {
            VM vm;
            int count=vm.Count();
            Check(count>0 && count<=100);
            // All remaining calls should come from the cached table.
            Check(!std::remove(File));
            std::printf("C %d %08x %08x\n",count,vm.Civilian(),vm.Unidentified());
            for (int i=g;i<(input ? 3*count : n);i+=rounds) {
                int player=input ? i%count : (i/rounds)%count;
                int faction=input ? i/count : (i/(rounds*count))%3;
                std::string name=vm.Name(player);
                auto a=vm.Primary(player,faction);
                auto b=vm.Secondary(player,faction);
                auto c=vm.Icon(player,faction);
                std::printf("%d %d [%s] %08x %08x %08x %d %d %d %d\n",
                    player,faction,name.c_str(),a,b,c,vm.Army(a),vm.Army(c),vm.Army(0xff123456),vm.Army(0));
            }
            vm.CheckStack();
        }
    }
    Check(!_rmdir(Directory));
    return 0;
}
} // namespace palette
