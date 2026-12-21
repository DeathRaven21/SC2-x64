#pragma once
#include "aiplacement_fixture.h"
#include <vector>
#include <algorithm>

namespace positionbuild {
using namespace aiplacement;
template<class Driver>
int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver d;
    for (U i=0;i<n;++i) {
        Board board(i);
        Configure(board,i);
        d.Start(i,board);
        V center{board.center.x,0,board.center.z};
        std::vector<V> points{center,{6,0,6},{10,0,9},{3,0,3},{8,0,8},{7.f,2,5.5f}};
        for (U k=0;k<i%8;++k) points.push_back(Location(i,k));
        if (i%2) std::reverse(points.begin(),points.end());
        d.Begin(points);
        d.AvoidDeposits();
        d.ShowResult();
        d.AvoidOrigin(center);
        d.ShowResult();
        d.Begin(points);
        d.Buildable(int(i%4)-1,board.noMass);
        d.ShowResult();
        d.Begin(points);
        float radius=float((i*7)%9);
        int threshold=int(i%5)-1;
        d.Count(i%2==0,threshold,radius,int(i%4));
        d.ShowResult();
        d.Count(i%2!=0,threshold+(i%2 ? -3:3),radius,int(i%4));
        d.ShowResult();
        std::puts("");
        d.Finish();
    }
    return 0;
}
} // namespace positionbuild
