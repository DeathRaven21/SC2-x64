#pragma once
#include "simairrefuel_original.h"
#include "../simretrieve_fixture.h"

namespace retrieve {
struct RunFlight : FlightClient {
    using FlightClient::FlightClient;
    U pickup=0;
    void LinkCarrier() {
        queue[1][4]=P(entries);queue[1][5]=P(entries+2);
    }
    void Pickup(Trip trip,U i) {
        PrepareFlight(Carrier,i);
        Install();
        Word(p+0x28)=i%4;
        if (trip!=Late) LinkCarrier();
        if (trip==Submarine) {
            drive.terrain[0x1534/4]=1;drive.terrain[0x1538/4]=Bits(1.25f);
            Word(v+0xb4)=Bits(.5f);
            for (U off:{0xbc,0x1b4}) std::memcpy(&Word(v+off),&Word(v+0xa0),28);
            Word(v+0x6c4)=Word(Word(v+0x758)+0x54)=Bits(-.75f);
            pad[0x734/4]=Bits(2.5f);
            pad[0x778/4]=Bits(.5f);pad[0x77c/4]=Bits(.2f);
            Word(v+0x154)=4;Word(v+0x358)=5;
        }
        if (trip==SecondPassenger) {
            Word(guest+0x75c)=P(queue[0]);
            Word(guest+0x318)=0x100;
            Word(guest+0x78c)=v+12;
            Word(c+0x118)=guest+8;Word(c+0x104)=c+0x11c;
        }
        auto start=[&](U j) {
            auto& parent=drive.command[j];
            parent.unit=j ? v:u;parent.sim=s;
            drive.Schedule(P(&parent),P(drive.commandVT),0x980);
            U child=Call(0x6d3f30,{},{P(&parent),parent.unit,c});
            if (j) pickup=child;
            else Check(child && Word(child)==0x1369624);
        };
        start(trip!=LeftFirst);start(trip==LeftFirst);
        Check(pickup && Word(pickup)==0x13695d8 && (Word(v+0x318)&0x100));
    }
    void Observe(Trip trip,U frame) {
        if (frame==8 && trip==Late) LinkCarrier();
        if (frame==5 && trip==Diving) Word(v+0x318)|=0x400;
        if (trip==SecondPassenger && frame==290) {
            Check(drive.command[1].thread && Word(pickup+0x44)-Word(pickup+0x40)==4);
            Word(guest+0x318)=Word(guest+0x78c)=0;
        }
        if (drive.command[1].thread) {
            Show(Word(pickup+0x24));Show((Word(pickup+0x44)-Word(pickup+0x40))/4);
            Show(Byte(pickup+0x30));
        }
        Show(Word(p+0x28));Show(Word(v+0x154));Show(Word(u+0x78c)==v+12);
        TraceFlight();
    }
    void FinishPickup(Trip trip) {
        Show(Loaded());Show(Word(p+0x28));Show(Word(p+0x2c));
        Check(!((Word(v+0x318)|Word(u+0x318))&0x100));
        Check(Loaded()==(trip!=Diving));
        Check(drive.command[1].result==(trip==Diving?2u:1u));
        queue[1][4]=queue[1][5]=0;
    }
};
} // namespace retrieve
