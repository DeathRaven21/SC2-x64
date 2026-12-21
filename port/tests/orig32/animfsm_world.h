#pragma once
#include "bvser.h"
#include "../animfsm_fixture.h"
#include <cstring>

namespace animfsm {
using bvser32::Word;
static void Text(U* field,const char* text) {
    field[6]=15;
    Call(0x405770,{0,P(field)},{P(text),U(std::strlen(text))});
}
static const char* Str(U p) { return p?reinterpret_cast<const char*>(p):""; }

struct Original {
    U map[4]{},ctrl[60]{},tree[16]{},bp[32]{},states[count][16]{},edges[count][8][8]{};
    explicit Original(U i) {
        ctrl[0xb4/4]=~0u;
        ctrl[0xd8/4]=42;
        for (int j=0;j<count;++j) {
            auto* s=states[j];
            Text(s,names[j]);s[7]=j;s[8]=parent[j];
            auto links=Edges(j);
            for (U k=0;k<links.size();++k) {
                Text(edges[j][k],links[k].event);
                edges[j][k][7]=links[k].target;
            }
            s[10]=P(edges[j]);s[11]=s[12]=s[10]+32*links.size();s[13]=Type(i,j);
            for (int k=0;k<4;++k) s[14]|=((Flags(i,j)>>k)&1)<<(8*k);
            s[15]=j-1;
        }
        bp[25]=P(states);bp[26]=bp[27]=P(states+count);bp[28]=Start(i);
        Call(0x71c610,{0,0,0,0,P(map)},{0});
        Call(0x71dca0,{},{P(tree)});
        Call(0x71de60,{},{P(tree),P(bp),P(ctrl),P(map)});
    }
    ~Original() {
        // The original releases event strings and the arrays of pointers.
        // Free the individual leaked plain records once their owner is gone.
        std::vector<U> records;
        for (int j=0;j<count;++j) {
            records.push_back(Word(tree[4]+4*j));
            U links=Word(tree[6]+4*j);
            records.push_back(links);
            for (U k=0;k<Word(links);++k) records.push_back(Word(Word(links+4)+4*k));
        }
        Call(0x71dd80,{0,P(tree)});
        if (ctrl[5]) std::abort();
        Call(0x71c640,{P(map)});
        for (U p:records) Call(0xefe003,{},{p});
    }
    bool Send(const char* name,int serial,const char* detail,int value) {
        return Call(0x71e470,{},{P(tree),P(name),U(serial),P(detail),U(value)})&255;
    }
    void TrimOverrides() {
        U root=tree[14],first=Word(root),last=Word(root+8),result=0;
        if (Call(0x71fc80,{Word(root+4)})!=first || Call(0x71fc60,{Word(root+4)})!=last) std::abort();
        Call(0x71fbf0,{0,0,P(&first)});
        Call(0x71f330,{0,0,0,0,P(tree+13),P(&result)},{first,last});
        if (result!=last || tree[15]!=2) std::abort();
    }
    void Trace() {
        U name=0,f=tree[1];
        Call(0x71e690,{P(&name),P(tree)});
        std::printf("%s,%u,%d,%d,%s,%d,%s,%d,%u,%d%d/",Str(name),map[2],int(Word(f+12)),int(Word(f+16)),
            Str(tree[9]),int(tree[10]),Str(tree[11]),int(tree[12]),tree[15],ctrl[50]&255,(ctrl[50]>>16)&255);
        if (name) Call(0xefe003,{},{name});
        for (int j=0;j<count;++j) {
            U r=Word(f+20)+24*j,node=Word(tree[4]+4*j);
            bool basic=!Word(node+8);
            std::printf("%d%d%x%d.",int(Word(r+20)),Word(r+16)&255,basic?Word(node+24)&15:0,
                        basic?int(Word(node+20)):-1);
            for (U p=Word(r+4);p!=Word(r+8);p+=4) std::printf("%d",int(Word(p)));
            std::printf("/");
        }
        for (U j=0;j<count;++j) std::printf("%d",Call(0x71ffa0,{0,f,j})&255);
        for (U p=Word(f+32);p!=Word(f+36);p+=4) std::printf("%d",int(Word(p)));
    }
};
} // namespace animfsm
