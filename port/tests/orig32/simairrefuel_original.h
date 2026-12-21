#pragma once
#include "simrefuel_original.h"
#include "height_map.h"

namespace refuel {
struct FlightClient : Client {
    using Client::Client;
    static constexpr bool flying=true;
    terrain32::Map surface{terrainSize,terrainSize};
    U rng[628]{};
    U option[2]{P(drive.game.varVT),Bits(1)},values[2]{P(drive.game.var),P(option)};
    void Start(Service kind,U i) {
        PrepareFlight(kind,i);
        Order(kind);
    }
    void PrepareFlight(Service kind,U i) {
        if (!i) {
            for (U f:{0x106c0c0,0x106c0a0,0x107ab40,0x107a7d0,0x107a830,0x107a890,0x107a8f0}) Call(f);
            Word(0x18df5cc)=0x7f800000;
            Word(0x18df270+12)=Word(0x18df6ec+12)=1;
        }
        std::memset(surface.Data(),0,(terrainSize+1)*(terrainSize+1)*sizeof(std::uint16_t));
        surface.UpdateRanges({0,0,terrainSize,terrainSize});
        drive.terrain[0]=P(&surface);
        Prepare(kind,i);
        Word(s+0x9fc)=P(values);Word(s+0xa00)=P(values+2);
        Call(0x411580,{8271+i,0,P(rng)});
        Word(s+0x924)=P(rng);
        float altitude=3.f+.25f*(i%9);
        U b=P(drive.bp),a=b+0x2d4;
        Word(b)=0x135aef0;
        Word(b+0x7b4)=2;Word(b+0x738)=Bits(altitude);
        Word(b+0x7b8)=2;Byte(b+0x7bc)=Byte(b+0x7c0)=1;
        Word(b+0x86c)=Bits(.5f);Word(b+0x870)=Word(b+0x874)=Word(b+0x878)=Bits(-1);
        Byte(a+2)=1;Word(a+12)=Bits(.625f);
        Word(a+0x38)=Word(a+0x84)=Bits(1);
        Word(a+0x68)=Bits(5);Word(a+0x7c)=Bits(2.f);Word(a+0x8c)=Bits(3);Word(a+0x80)=Bits(10);
        for (U j=0;j<8;++j) Word(a+0x40+4*j)=Bits(j<4?1:3);
        for (U j=0xbc;j<=0xcc;j+=4) Word(b+j)=Bits(1);
        Word(u+0x154)=16;Word(u+0xb4)=Bits(altitude);
        for (U off:{0xbc,0x1b4}) std::memcpy(&Word(u+off),&Word(u+0xa0),28);
        Word(u+0xd8)=Bits(1);
        Word(u+0x358)=2;Byte(u+0x9af)=1;
        Word(u+0x6c4)=Bits(altitude);
        Word(u+0x6c8)=Word(u+0x6d0)=Word(u+0x6d4)=Word(u+0x6d8)=Bits(1);
        U m=Word(u+0x758);
        std::memset(&Word(m),0,0x1e8);
        Check(Call(0x7b2470,{},{m,u})==m);
        Call(0x7989d0,{u});
        Call(0x7989f0,{u});
        drive.agents[0]=Word(u+0x768);
        Check(Word(u+0x35c)==5);
        entries[0]=c+4;
        queue[0][4]=P(entries);queue[0][5]=P(entries+2);
    }
    void Abort() { Call(0x661f40,{0,Word(u+0x858)},{1}); }
    void Update(Service kind,U frame,U ticks) {
        Client::Update(kind,frame,ticks);
        TraceFlight();
    }
    void CheckLaunch() {
        Check(Word(u+0x154)==16 && !(Word(u+0x318)&0x80000000));
        Check(Word(p+0x2c)==0 && !Loaded());
        float y;
        std::memcpy(&y,&Word(u+0xb4),4);
        Check(y>0 && y<32.f);
    }
    void TraceFlight() {
        U m=Word(u+0x758),n=Word(u+0x858);
        Show(Word(u+0x154));Show(Word(u+0xb4));
        for (U off:{0x48,0x4c,0x50}) Show(Word(Word(u+0x2ac)+off));
        Show(Byte(m+0x88));
        for (U off:{0x50,0x80,0x74,0x78}) Show(Word(m+off));
        Show(Word(n+0x60));Show(Byte(n+0x84));
    }
};
} // namespace refuel
