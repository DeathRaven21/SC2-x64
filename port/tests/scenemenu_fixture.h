#pragma once
#include "uiscene_fixture.h"

namespace scenemenu {
using uiscene::Memory;
using uiscene::Packed;
using uiscene::U;
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Case {
    U i;
    U Rows() const { return i%7; }
    U Groups() const { return Rows()*3; }
    U Buttons() const { return Rows()*(i/7%5); }
    U Count() const { return Groups()+Buttons()+1; }
    U Id(U j) const { return 123+j; }
    U Target(U j) const { return j<Rows()?Id(j):Id(Count()-1); }
    Bytes Make() const {
        Packed p;
        p.Space(152);
        Put(p.raw,0,1280);Put(p.raw,4,720);
        U groups=p.Space(108*Groups()),buttons=p.Space(136*Buttons()),menu=p.Space(128);
        if (Groups()) { Put(p.raw,16,Groups());p.Link(20,groups); }
        if (Buttons()) { Put(p.raw,56,Buttons());p.Link(60,buttons); }
        Put(p.raw,136,1);p.Link(140,menu);
        U seed=i;
        auto pick=[&](U n){ seed=seed*1664525u+1013904223u;return (seed>>8)%n; };
        for (U j=0;j<Count();++j) {
            U pos=menu;
            std::vector<U> children;
            if (j<Groups()) {
                pos=groups+j*108;
                if (j<Rows()) {
                    children.push_back(Id(j+Rows()));
                    for (U n=j;n<Buttons();n+=Rows()) children.push_back(Id(Groups()+n));
                }
            } else if (j<Groups()+Buttons()) {
                U n=j-Groups();
                pos=buttons+n*136;
                if (n<Rows()) children.push_back(Id(n+Rows()*2));
                for (U k=0;k<4;++k) p.String(pos+112+4*k,"");
                p.Link(pos+128,p.Space(16));
            } else {
                for (U n=0;n<Rows();++n) children.push_back(Id((i+n)%Rows()));
                Put(p.raw,pos+108,i%5==1?pick(5)+1:0);
                for (U k=0;k<4;++k) Put(p.raw,pos+112+4*k,pick(61)-20);
            }
            if (!children.empty()) {
                U list=p.Space(U(children.size())*4);
                Put(p.raw,pos,U(children.size()));
                p.Link(pos+4,list);
                for (U k=0;k<children.size();++k) Put(p.raw,list+4*k,children[k]);
            }
            U rect=p.Space(28),x=pick(800)-400,y=pick(600)-300;
            Put(p.raw,rect,x);Put(p.raw,rect+4,x+pick(100)-8);
            Put(p.raw,rect+8,y);Put(p.raw,rect+12,y+pick(70)-8);
            p.Link(pos+16,rect);
            p.String(pos+20,"Menu item number "+std::to_string(j));
            p.String(pos+24,"");
            Put(p.raw,pos+28,Id(j));Put(p.raw,pos+32,pick(2));
            Put(p.raw,pos+104,j);
        }
        return p.Finish();
    }
};
inline void State(int x,int y,int w,int h,bool visible) {
    std::printf(" %d,%d,%d,%d:%d",x,y,w,h,int(visible));
}
template<class Probe> int Run(int argc,char** argv) {
    unsigned trials=argc>1?U(std::atoi(argv[1])):256;
    (void)&uiscene::Generate;
    for (U i=0;i<trials;++i) {
        Case c{i};
        std::printf("%u",i);
        Memory io;
        io.data=c.Make();
        File file(io);
        std::int64_t ticks=0;
        unsigned bytes=0;
        Check(file.Load("fixture",ticks,bytes)==0);
        Probe p(file,c);
        p.Dump();
        p.Expand(c.Target((i/11)%7));p.Dump();
        p.Expand(c.Target((i/17)%6));p.Dump();
        p.Collapse();p.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace scenemenu