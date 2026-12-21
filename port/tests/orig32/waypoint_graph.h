#pragma once
#include "ai_marker.h"
#include "../platoon_order_fixture.h"

namespace porder {
// Sorted three-node graph with edges from start to waypoint to destination.
struct Graph {
    U entry[22]{},sentinel[22]{},head[31]{},node[3][31]{},links[2][7]{};
    static void String(U p,const char* s) {
        stats32::Init(*reinterpret_cast<stats32::Text*>(p),s);
    }
    void Attach(marker32::Utility& utility,const char* name,bool active,Point start,
                Point middle,Point goal,float penalty) {
        utility.words[7]=P(sentinel);utility.words[8]=active;
        sentinel[0]=sentinel[1]=sentinel[2]=active?P(entry):P(sentinel);
        sentinel[21]=0x101;
        if (!active) return;
        entry[0]=entry[1]=entry[2]=P(sentinel);entry[21]=1;
        String(P(entry)+12,name);entry[10]=0x1362c90;
        entry[12]=P(head);entry[13]=3;String(P(entry)+56,name);
        head[0]=P(node[0]);head[1]=P(node[1]);head[2]=P(node[2]);head[30]=0x101;
        Point points[]{start,middle,goal};
        const char* names[]{"A","B","C"};
        for (U i=0;i<3;++i) {
            U* p=node[i];
            p[0]=p[2]=P(head);p[1]=P(node[1]);p[30]=1;
            String(P(p)+12,names[i]);String(P(p)+44,names[i]);
            std::memcpy(p+18,&points[i],12);
            if (i==1) p[25]=Bits(penalty);
            if (i<2) {
                String(P(links[i]),names[i+1]);
                p[22]=P(links[i]);p[23]=p[24]=p[22]+28;
            }
        }
        node[1][0]=P(node[0]);node[1][2]=P(node[2]);node[1][1]=P(head);
    }
};
} // namespace porder
