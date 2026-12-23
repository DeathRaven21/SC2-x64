#pragma once
#include "mainmenu_fixture.h"
#include "float_fixture.h"
#include <direct.h>
#include <process.h>
#include <string>

namespace mpdetails {
using mainmenu::U;
using mainmenu::Check;
using floats::Bits;
constexpr U count=5;
constexpr const char* keys[]{"Army","Long economy counter name","Research","Ignored column","Lost"};
constexpr int categories[]{1,2,3,7,0};
constexpr const char* alias="label_gamertag";
constexpr const char* name="Example player name";
struct Palette {
    std::string directory="tmp_mpdetails_"+std::to_string(_getpid()),path=directory+"/GameColors.lua";
    Palette() {
        std::string script="GameColors={FactionColors={";
        for (int f=0;f<4;++f) {
            script+="{";
            for (int c=0;c<5;++c) {
                script+="{ui_flag='/textures/ui/common/360/hd/color_";
                script+=std::to_string(f)+"_"+std::to_string(c);
                if (c==2) script+="/360/hd/flag";
                script+=".dds'},";
            }
            script+="},";
        }
        script+="}}";
        Check(!_mkdir(directory.c_str()));
        auto* output=std::fopen(path.c_str(),"wb");
        Check(output && std::fwrite(script.data(),1,script.size(),output)==script.size());
        Check(!std::fclose(output));
    }
    ~Palette() { Check(!std::remove(path.c_str()) && !_rmdir(directory.c_str())); }
};
struct Trial {
    U i;
    bool sparse=false;
    bool Pad() const { return i%2; }
    bool Platform() const { return !sparse && i%5<3; }
    bool Present(U j) const { return sparse?(j==0 || j==3):(i+j)%6!=0; }
    bool Observer(U j) const { return !sparse && (i+j)%7==1; }
    U Faction(U j) const { return (i+j)%4; }
    U Color(U j) const { return (i+3*j)%5; }
    U Index(U j) const { return sparse?(j==3?1u:0u):(j+3)%count; }
    // These are the IDs and teams of an MP001 skirmish with one AI
    // in the fourth lobby seat. Its assigned army index is one.
    U Player(U j) const { return j==3?100u:0u; }
    int Team(U j) const { return j==3?2:1; }
    std::string Name(U j) const {
        if (sparse) return j==3?"Arnold":"Player";
        return "P"+std::to_string(j)+std::string((i+j)%35,char('A'+j));
    }
    bool Has(U row,U key) const { return ((i+71*row)>>key)&1; }
    U Value(U row,U key) const {
        if ((i+row+key)%5==2) return 0x7fa02341u;
        return Bits(.375f*float(int(i+31*row)-int(47*key)));
    }
};
inline void Seat(bool refreshed,U id,int team) {
    std::printf(" %s=%u/%d",refreshed?"refresh":"lookup",id,team);
    Check(id==~0u && team==(refreshed?2:1));
}
inline void Label(const std::string& value) { std::printf(" [%s]",value.c_str()); }
inline void Row(U j,const std::string& text,U faction,int color,const std::string& image,const std::string& flag) {
    std::printf(" r%u:%s/%u.%d/%s/%s",j,text.c_str(),faction,color,image.c_str(),flag.c_str());
}
inline void Value(const std::string& key,U bits) { std::printf(" %s=%08x",key.c_str(),bits); }
template<class F>
int Run(int argc,char** argv,F play) {
    U trials=argc>1?U(std::atoi(argv[1])):128;
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        play(Trial{i});
        if (i<2) {
            std::printf(" sparse");
            play(Trial{i,true});
        }
        std::puts("");
    }
    return 0;
}
} // namespace mpdetails
