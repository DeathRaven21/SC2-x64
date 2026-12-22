#pragma once
#include "float_fixture.h"
#include <initializer_list>

namespace scenecontrols {
using U=unsigned;
constexpr int count=14;
constexpr int parent[count]{-1,0,0,0,0,0,0,0,0,0,2,10,2,3};
constexpr const char* names[count]{"Main","Btn_1","Btn_2","tooltip text","MainAction","Inactive","Duplicated",
    "first row with a longer name","Duplicated","bTn","Btn_2child","label","label2","tooltip text child"};
constexpr const char* parts[]{"Btn","btn","Main","Inactive","tooltip text","_","Duplicated","a longer name",
    "first row with a longer name","missing","","l","bTn","2","text child"};
struct Item {
    int x,y,w,h;
    U kind;
    bool visible,secondary,skip,enabled;
};
struct View { int left,top,right,bottom; };

template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    floats::Random random{0xb30740};
    for (U trial=0;trial<n;++trial) {
        Host scene;
        auto draw=[&](U n) { return int(random.Next()%n); };
        for (int j=0;j<count;++j) {
            Item item{draw(951)-150,draw(721)-120,draw(200),draw(100),random.Next()%17,
                      bool(draw(5)),!draw(4),!draw(3),bool(draw(2))};
            if (trial%4==0) {
                item.x=(j%3)*100;item.y=(j/3)*100;item.w=60;item.h=60;
                item.visible=true;item.secondary=false;
            } else if (trial%4==1) {
                item.x=j*20;item.y=j%3-1;item.w=38;item.h=j==3?1:7;
            } else if (trial%4==2) {
                item.x=draw(11);item.y=draw(11);item.w=draw(5);item.h=draw(5);
            }
            scene.Init(j,item);
        }
        auto find=[&](int from,U filter,int dx,int dy,float angle,int anchor,bool direct) {
            int choice=scene.Move(from,filter,dx,dy,angle,anchor,direct);
            std::printf(" %d",choice);
        };
        find(-1,0,1,0,45,2,true);
        find(0,0,1,0,45,2,false);
        static constexpr int directions[][2]{{0,0},{0,1},{-1,0},{1,0},{0,-1},{1,1},{1,-1},
            {-1,1},{-1,-1},{-127,1},{-127,-1},{42,25}};
        for (auto& d:directions) {
            for (bool direct:{false,true}) {
                find(1+int(trial%9),0,d[0],d[1],trial%7==1?0.f:90.f,2,direct);
                find(draw(count),random.Next()%19,d[0],d[1],float(draw(541)-120),draw(4),direct);
            }
        }
        View view{draw(91)-40,draw(191)-60,draw(600)+50,draw(300)+150};
        scene.Place(2,1,view,trial%3==0,trial%4);
        scene.Set(parts[trial%15],(trial/15)%2);
        scene.Read();
        for (int j=1;j<10;++j) find(j,0,draw(5)-2,draw(5)-2,float(draw(361)),trial%3,trial&1);
        std::puts("");
    }
    return 0;
}
} // namespace scenecontrols
