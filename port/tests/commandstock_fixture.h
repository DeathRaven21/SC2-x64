#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace commandstock {
using U=std::uint32_t;
constexpr const char* commands[]={"RULEUCC_Teleport","RULEUCC_Jump","RULEUCC_Transport",
    "RULEUCC_Nuke","RULEUCC_EMP","RULEUCC_SiloBuildAntiNuke","RULEUCC_SiloBuildRedirectNuke",
    "RULEUCC_SiloBuildNuke","RULEUCC_SiloBuildEMP","RULEUCC_Reclaim","RULEUCC_Repair",
    "RULEUCC_Capture","RULEUCC_Dive","RULEUCC_Dock","RULEUCC_Attack","RULEUCC_Ferry","",""};
constexpr U flags[]={0x1000,0x1000000,0x100,0x400,0x800,0x4000,0x8000,0x10000,0x20000,
                     0x400000,0x40,0x80,0x200000,0x800000,4,0x2000,0,0};
inline U Bits(float f) { U bits;std::memcpy(&bits,&f,4);return bits; }
struct Trial {
    int i;
    int Count() const { return i%21?1+((i/2)%4):0; }
    int Index(int k) const { return (i/3+5*k)%18; }
    const char* Command(int k) const { return commands[Index(k)]; }
    bool Preserve() const { return i&1; }
    bool Focus() const { return i%9!=2; }
    bool Tele(int k) const { return (i+3*k)&2; }
    int Tick() const { return i%17?i*23%236:0; }
    float Fraction() const { return Tick()?float(i%8)*.125f:0; }
    float Price(int j) const { return float((i*17+25*j)%120)*.25f; }
    float Funds(int j) const { return float((i*31+53*j)%290)*.25f; }
    U Mask(int j) const {
        U mask=63;
        if ((i+j)%19) for (int k=0;k<8;++k)
            if ((i*3+j*5+k*11)%13) mask|=flags[Index(k)];
        return mask;
    }
    int Stamp(int j,int k) const { return (i*13+j*29+7*k)%125-11; }
    float Duration(int j,int k) const { return 1+float((i*7+j*9+3*k)%60)*.25f; }
    int Silo(int j,int row,int slot) const {
        if (row==0) return (i*3+7*j+slot)%14-2;
        if (row==1 && !(i%17)) return 0x7fffffff-j;
        if (row==1) return (i*5+13*j+slot)%6;
        return 6+(i+j+3*slot)%5;
    }
    float Progress(int j) const { return float((i*3+7*j)%12-1)*.125f; }
};
inline std::string Key(int i) { return "orders_abil_0"+std::to_string(i+1); }
struct Outcome {
    std::string command,number;
    unsigned pushes=0,tag=0,tint=0,bar=0,fill=0;
    bool enabled=false,count=false,clock=false;
    std::array<std::string,4> textures;
    void Print() const {
        std::printf(" %s,%d.%u.%u %d.%s.%x %d.%08x.%x",command.c_str(),int(enabled),pushes,tag,
                    int(count),number.c_str(),tint,int(clock),fill,bar);
        for (auto& path:textures) std::printf(" %s",path.c_str());
    }
};
struct Result {
    int stock[4]{};
    Outcome slots[8];
    void Print(int i) const {
        std::printf("%d %d/%d %d/%d",i,stock[0],stock[1],stock[2],stock[3]);
        for (auto& slot:slots) slot.Print();
        std::putchar('\n');
    }
};
template<class Player> int Run(int n) {
    Player p;
    for (int i=0;i<n;++i) {
        Result result;
        p.Apply({i},result);
        result.Print(i);
    }
    return 0;
}
} // namespace commandstock
