#pragma once
#include "navcontrol_fixture.h"

namespace navland {
using namespace navcontrol;
constexpr U dim=16;
using B=std::uint8_t;
struct Data : Frame {
    B costs[dim*dim],regions[dim*dim],dirs[dim*dim];
    bool human,force,local,first,second,hasGrid,direct,response,groupRoute,apply,oldCell;
    U movement,lastMovement,type,requestType,command,id,agentCell;
    const char* Personality() const { return human?(index&1?"Human":"huMAn"):"SkirmishOpponentCPU"; }
    Data(U i):Frame(i) {
        air=false;
        movement=Next()%5==2 ? 8:1;
        lastMovement=Next()%4 ? movement:Next()%9;
        requestType=Next()%3+1;
        type=Next()%5==2 ? 5:requestType;
        human=Next()%3;queued=Next()%4!=1;command=Next()%3==0?2:Next()%3==0?4:12;
        force=Next()%3==0;local=Next()%5!=4;
        first=Next()%3==2;second=Next()%4==2;hasGrid=Next()%5!=0;
        direct=Next()%2;response=Next()%4!=3;groupRoute=Next()%2;apply=Next()%4==3;
        oldCell=Next()%2;
        id=0xa4900017u+Next();
        auto x=1+Next()%14,z=1+Next()%14;
        agentCell=x+(z<<16);
        if (i%9==5) point={3.125f,0,7.5f};
        for (U k=0;k<dim*dim;++k) {
            costs[k]=i%19==4 ? 255:Next()%4 ? B(Next()%254):B(254+Next()%2);
            regions[k]=i%23==7 ? 255:Next()%8 ? 1:2;
            dirs[k]=i%5==1 || i%11==3 ? 0:Next()%5==1 ? 16:0;
        }
    }
};
template<class Engine,class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):8192;
    Engine e;
    for (U i=0;i<n;++i) {
        Data d(i);
        std::printf("%u ",i);
        Driver t(e,d);
        t.Start(e,d);t.Show();
        t.Issue(d);t.Show();
        t.TickNavigator();t.Show();
        t.TickNavigator();t.Show();
        std::putchar('\n');
    }
    return 0;
}
} // namespace navland
