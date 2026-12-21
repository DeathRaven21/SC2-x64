#pragma once
#include "factoryqueue_fixture.h"

namespace factorymove {
using namespace production;

// Hold the product only during construction, so the rally command is
// delivered before its dispatcher is allowed to execute it.
constexpr auto prepare=R"lua(
local start=unit.OnStartBuild
local current
function unit:OnStartBuild(target,mode)
    start(self,target,mode)
    current=target
end
function release()
    current:SetBlockCommandQueue(false)
    current=nil
end
function unit:OnMotionHorzEventChange(n,old) result=result..'H'..n..old end
)lua";
// Reuse the ordinary x86 and x64 fixtures for supplied records. Each
// float is its exact IEEE-754 bit pattern in hexadecimal.
inline bool supplied=false,water=false,coast=false;
inline void ReadCount(int argc,char** argv) {
    if (argc<2) return;
    coast=!std::strcmp(argv[1],"--coast");
    water=coast || !std::strcmp(argv[1],"--water");
    if (!water && std::strcmp(argv[1],"--input")) return;
    unsigned count=0;
    Check(std::scanf("%5u",&count)==1 && count && count<=4096);
    static char n[16];
    std::snprintf(n,sizeof n,"%u",count);
    argv[1]=n;
    supplied=true;
}
inline float Number() {
    U bits;
    Check(std::scanf("%8x",&bits)==1);
    float value;
    std::memcpy(&value,&bits,4);
    Check(value>=-1000000.f && value<=1000000.f);
    return value;
}
constexpr auto useRates=R"lua(
function unit:OnCreate() result=result..'C' end
)lua";

struct Scenario : Plan {
    unsigned char costs[32*32]{};
    float x=(index&1?-1.f:1.f)*(1.f+index%5),z=5.f+(index/3)%6;
    float accel=2.f+index%9,speed=2.f+index%4,brake=4.f+index%5,turn=120.f+30.f*(index%5);
    float scale=1,delay=0,rolloff=0;
    float turnRadius=5,turnFacing=0,reverse=-1,steer=0,threshold=.5f;
    bool rotate=true,push=true,soft=false,ignore=false;
    int pushClass=2;
    float radius=.5f,repulse=-1,range=-1,goal=-1,friction=.5f,health=80,maxHealth=100;
    U type=1;
    float reverseDistance=-1,bank=0,catchUp=0,diveSpeed=1,elevation=0;
    float layerOffset=-.1f,transition=0,rollDamping=.5f,rollStability=.2f,wobble=0,wobbleSpeed=0;
    bool rotateBody=false;
    U Field() const { return water?4:radius<=1.5f?0:radius<=2.5f?1:2; }
    unsigned char Layers() const {
        if (!water) return 1;
        if (type==3) return 8;
        if (type==5) return 4|8;
        if (type==6) return 1|2;
        return 1|8;
    }
    void FillWater(std::uint16_t* terrain) const {
        // A shallow approach to a dry goal for hover and amphibious units.
        bool cross=coast && (type==6 || type==7 || type==9);
        for (int row=0;row<=32;++row) {
            int depth=256;
            if (cross && row>8) {
                int height=int(1280.f*(row-8)/(z-1));
                depth+=height<1280?height:1280;
            }
            for (int col=0;col<=32;++col) terrain[row*33+col]=std::uint16_t(depth);
        }
    }
    void ReadWater() {
        int tag=int(Number());
        Check(tag==3 || tag==5 || tag==6 || tag==7 || tag==9);
        type=U(tag);
        reverseDistance=Number();bank=Number();catchUp=Number();diveSpeed=Number();elevation=Number();
        layerOffset=Number();transition=Number();rollDamping=Number();rollStability=Number();
        wobble=Number();wobbleSpeed=Number();rotateBody=Number()!=0;
    }
    void Read() {
        rate=Number();time=Number();energy=Number();mass=Number();
        energyScale=Number();massScale=Number();scale=Number();excluded=Number()!=0;
        x=Number();z=Number();delay=Number();rolloff=Number();
        accel=Number();speed=Number();brake=Number();turn=Number();
        turnRadius=Number();turnFacing=Number();reverse=Number();steer=Number();
        rotate=Number()!=0;threshold=Number();pushClass=int(Number());
        push=Number()!=0;soft=Number()!=0;radius=Number();repulse=Number();
        range=Number();goal=Number();friction=Number();ignore=Number()!=0;
        health=Number();maxHealth=Number();
        Check(x>=-10 && x<=17 && z>=-6 && z<=21 && pushClass>=0 && pushClass<=255);
        Check(health>0 && maxHealth>=health && (radius==-1 || (radius>0 && radius<=16)));
        Check(rate>0 && time>0 && speed>0 && energy>=0 && mass>=0 && scale>0);
        availableEnergy=energy>8192?energy:8192;
        availableMass=mass>8192?mass:8192;
        originZ=8;instant=false;buildTicks=4096;
        if (water) { ReadWater();Check(z>2); }
    }
    Scenario() {
        quantity=1;cancel=false;rally=true;
        if (index%7==0) z=-z;
        for (int j=0;j<32;++j) for (int i=0;i<32;++i)
            costs[j*32+i]=(!i || !j || i==31 || j==31)?255:1;
        if (supplied) Read();
        else if (index%4>=2) {
            int row=z<0?9:14;
            for (int i=10;i<15;++i) costs[row*32+i]=index%4==2?255:8;
        }
    }
};
} // namespace factorymove