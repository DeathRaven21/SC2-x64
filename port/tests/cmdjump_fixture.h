#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace cmdjump {
using U=unsigned;
using B=unsigned char;
struct Point { float x,y,z; };
inline void Check(bool b) { if (!b) std::abort(); }
inline U Bits(float f) { U v;std::memcpy(&v,&f,4);return v; }
inline U Cell(int x,int z) { return std::uint16_t(x)|(U(z)<<16); }
inline void Show(U v) { std::printf(" %x",v); }
inline void Vector(float x,float y,float z) { Show(Bits(x));Show(Bits(y));Show(Bits(z)); }
inline const char* Name(U index) {
    static const char* names[]{"","jump","long-ability-resource-name","id","ballistic","hide","warp"};
    return names[index];
}
inline const char* source=R"lua(
result = ""
actor = {}
function actor:OnUnitJump(state) result = result .. (state and "+" or "-") end
function actor:OnLayerChange(next,old) result=result .. "/" .. next .. ":" .. old end
function actor:OnMotionVertEventChange(next,old) result=result .. ";" .. next .. ":" .. old end
)lua";

struct Input {
    U movement,layer,start,caps,previous,tick,count,enabled,mode;
    B costs[32*32]{},regions[32*32]{};
    Point pos,dest;
    float range,bonus,speed,factor,cooldown;
    bool water,navigator,dead,hasCosts;
    explicit Input(U i) {
        U seed=0xe35bu+i;
        auto next=[&]() { return (seed=seed*1664525+1013904223)>>7; };
        U move[]{1,7,9,6,2,5,0,3};
        movement=move[next()%8];layer=1u<<(next()%5);
        start=i%7==2?5:0;
        mode=i%11;caps=next();
        count=next()%8;enabled=next();
        previous=i%3==0?0:i%17==1?~0u:i%19==13?0x2000001u:next()%450+1;
        tick=next()%800;
        cooldown=i%5 ? float(next()%5000)*.01f : .09999999f;
        speed=i%31 ? 3.2f+float(next()%13) : 0.f;
        factor=.25f*float(1+next()%9);
        range=i%8 ? 40.f : float(next()%10);
        bonus=i%2 ? float(next()%6) : 0.f;
        water=next()%5==1;
        navigator=next()%11!=6;
        dead=next()%17==10;
        hasCosts=next()%3!=2;
        pos={float(next()%16)+.75f,float(int(next()%36)-12)*.25f,float(next()%8)+1.125f};
        dest={float(next()%26)+.5f,-4.75f,float(next()%26)+1.25f};
        if (i%23==9) {
            pos={3,0,3};dest=pos;range=9;
        }
        if (i%23==10) {
            pos={3,0,3};dest={6,9,7};range=5;bonus=0;
        }
        if (i%3) {
            for (U j=0;j<32*32;++j) {
                regions[j]=next()%8==0 ? 255 : B(next()%4);
                costs[j]=next()%4==0 ? 255 : B(next()%250);
            }
        }
        if (i%37==8) std::memset(regions,255,sizeof regions);
        if (i%37==4) std::memset(costs,255,sizeof costs);
    }
};
template<class Driver> int Run(int argc,char** argv) {
    for(U i=0,n=argc>1?U(std::atoi(argv[1])):1024;i<n;++i) {
        std::printf("%u",i);
        Input d(i);
        Driver t(d);
        t.Snapshot();
        if (d.mode==9) t.UnrecognizedState();
        else if (t.Step()==0 && d.mode!=0) {
            auto wait=t.Step();
            if (wait>0 && d.mode!=1) { t.Advance(0x70000000u);wait=t.Step(); }
            if (!wait && d.mode!=2 && t.Step()==1) {
                t.Event(i%5);
                if (d.mode!=3) {
                    if (d.mode==4) {
                        t.Repeat(49);
                        t.Step();
                    } else {
                        t.Step();
                        auto target=t.Destination();
                        if (i%4) target.x+=.25f;
                        target.y=i%2?6.5f:0;
                        t.Position(target);t.Step();
                    }
                    if (d.mode>=6) {
                        t.Step();
                        t.Land(d.water?8:1);
                        t.Step();
                        t.Step();
                        t.Idle();
                        t.Step();
                    }
                }
            }
        }
        t.Destroy(d);
        std::puts("");
    }
    return 0;
}
} // namespace cmdjump
