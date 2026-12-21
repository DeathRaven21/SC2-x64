#pragma once
#include "platoon_order_fixture.h"

namespace attackPath {
using namespace porder;
constexpr int width=128;
constexpr unsigned stride=129;
constexpr int moves[]{2,1,3,6};
constexpr int paths[]{5,1,0,4};
constexpr const char* graphs[]{"AirGraph","LandGraph","NavalGraph","AmphibiousGraph"};
constexpr Point start{12.f,2.f,11.f},middle{57.f,3.f,61.f},goal{110.f,4.f,101.f};
constexpr Point firstNode{18.f,2.f,20.f},lastNode{98.f,4.f,91.f};
constexpr float graphWeight=7.25f;
constexpr unsigned turn=3073;

struct Case {
    int i;
    int Type() const { return i%4; }
    int Mode() const { return (i/4)%20; }
    bool Enemy() const { return Mode()!=1; }
    int Path() const { return Mode()==2?7:paths[Type()]; }
    int Movement() const { return moves[Type()]; }
    bool AvailableCarrier() const { return (i/80)%2 && (Type()==1 || Type()==3); }
    bool ClearBase() const { return Mode()==4 || Mode()==5 || Mode()==18; }
    bool Split() const { return Mode()==5 || Mode()==10 || Mode()==13 || Mode()==19; }
    Point Expansion() const { return ClearBase()?goal:Point{}; }
    bool Graph() const { return i%7>=2 || Mode()==18; }
    const char* GraphName() const { return Type()==3 && (i/4)%2?"LandGraph":graphs[Type()]; }
    bool EnemyCommander() const { return Mode()==14 || Mode()==15; }
    const char* Victory() const { return EnemyCommander() || Mode()==16?"demoralization":"supremacy"; }
    int Marks() const { return Mode()==0 || Mode()==6?0:Mode()==11?68:1+(i*19)%14; }
    unsigned Kind(int j) const { return unsigned((i*5+j*3)%10); }
    int Alerts() const { return Mode()<6?0:Mode()==17?36:4; }
    int Air() const { return (i%7)*4; }
    int Land() const { return (i%5)*5; }
    float Guard() const { return Mode()==19?2.f:float((i*5)%18); }
    Point Mark(int j) const {
        if (!j) return goal;
        return {float(13+(i*7+j*113)%101)+.5f,8.f,float(7+(i*13+23*j)%109)+.25f};
    }
    int Score(int cell,int army,int index) const {
        if (!army && Mode()!=7) return 0;
        if (army && Mode()==7) return 0;
        if (Mode()==9) return 0;
        if (Mode()==15 && index!=9) return 0;
        return ((cell*47+army*37+i*3+index*7)%15)-(index==9?4:2);
    }
    unsigned Source(int j) const { return (j+3)%4; }
    unsigned Expiry(int j) const { return turn+j%5; }
    float Priority(int j) const { return float(1+(i*79+17*j)%113)/3.f; }
    float Magnitude(int j) const { return float(j*33%71); }
    unsigned AntiAir(int j) const { return j%2; }
};

struct MapData {
    std::uint8_t region[width*width]{},cost[width*width]{};
    void Fill(const Case& q,std::uint16_t* heights) {
        for (int i=0;i<width*width;++i) {
            int x=i%width;
            bool blocked=q.Split() && x>70;
            region[i]=blocked?2:1;
            cost[i]=(i%7==0 || q.Mode()==12)?255:0;
        }
        for (unsigned i=0;i<stride*stride;++i) heights[i]=std::uint16_t((i*77+q.i*3)%1200);
    }
};

template<class Test> int Cases(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):384;
    for (int i=0;i<count;++i) {
        Value(i);
        Test driver(Case{i});
        driver.Compare();
        std::puts("");
    }
    return 0;
}
} // namespace attackPath
