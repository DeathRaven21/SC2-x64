#pragma once
#include "simconsole_fixture.h"

namespace simcmd {
using namespace simcon;
constexpr unsigned nEntities=13;
inline unsigned Id(U i) { return 0x1000u+i*i*37u; }
struct Input {
    U point[3],army;
    std::string text;
    std::vector<U> ids;
    explicit Input(U trial) {
        floats::Random r{0x87d690u+trial};
        for (auto& p:point) p=r.Next();
        if (trial%4==0) point[1]=0xff810001;
        static const U armies[]={0,1,2,255,256,0xffffffffu};
        army=armies[trial%6];
        text="capture "+std::to_string(trial)+" \"";
        text+=std::string(trial%175,char('A'+trial%26))+" a;b\"";
        if (trial%7==0) text+=";capture twice";
        if (trial%11==0) text+=std::string("\0trailing",9);
        for (U i=0;i<trial%39;++i) ids.push_back(Id(r.Next()%(nEntities+3)));
        if (trial%23==0) for (U i=0;i<nEntities;++i) ids.push_back(Id(i));
    }
};
inline void Packet(const char* bytes,U count) {
    Check(count>=21 && U(bytes[0])==0x1a);
    for (U i=0;i<count;++i) std::printf("%02x",static_cast<unsigned char>(bytes[i]));
}
// Exercise the real wire order as well as a sequence that has not already
// been sorted and deduplicated by the sending side.
inline void Unsorted(std::vector<char>& packet,const Input& s) {
    if ((s.point[0]&3)!=1) return;
    auto at=3+std::strlen(s.text.c_str())+1+12+1;
    U count=U(s.ids.size());
    packet.resize(at+4+4*count);
    packet[1]=char(packet.size());packet[2]=char(packet.size()>>8);
    std::memcpy(packet.data()+at,&count,4);
    if (count) std::memcpy(packet.data()+at+4,s.ids.data(),4*count);
}
inline void Resolved(const void* pos,U army,const std::vector<U>& units,
                     const std::vector<std::string>& args) {
    U bits[3];std::memcpy(bits,pos,12);
    for (U p:bits) Number(p);
    Number(army);
    for (U id:units) Number(id);
    for (auto& s:args) Output(s.c_str());
}
template<class Driver> int Cases(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        d.Run(Input(i));
        std::puts("");
    }
    return 0;
}
} // namespace simcmd
