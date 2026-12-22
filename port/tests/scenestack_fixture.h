#pragma once
#include "uiscene_fixture.h"

namespace scenestack {
using uiscene::U;
using uiscene::Packed;
using uiscene::Memory;
inline void Check(bool value) { if (!value) std::abort(); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline std::string Name(U n) { return n&1?"Main menu with a long alias":"normal"; }
inline std::string Backing(const char* name) { return std::string("fixture/")+name; }
struct Case {
    U i;
    U Count() const { return i%7+1; }
    U Width() const { return 970+i%1024; }
    U Height() const { return 512+i%600; }
    U Animations() const { return (i*7)%12; }
    Bytes Make() const {
        Packed p;
        p.Space(152);
        Put(p.raw,0,1280);Put(p.raw,4,720);
        Put(p.raw,16,Count());
        U groups=p.Space(Count()*108);
        p.Link(20,groups);
        for (U j=0;j<Count();++j) {
            U pos=groups+108*j;
            U rect=p.Space(28);
            p.Link(pos+16,rect);
            Put(p.raw,rect,j*10);
            Put(p.raw,rect+4,100+j*10);
            Put(p.raw,rect+8,200+j);
            Put(p.raw,rect+12,300+j);
            p.String(pos+20,"Item_"+std::to_string(j));
            p.String(pos+24,"");
            Put(p.raw,pos+28,101+j);
            Put(p.raw,pos+32,j%2);
            Put(p.raw,pos+36,j*13);
            Put(p.raw,pos+40,1);
            Put(p.raw,pos+60,j*17);
            Put(p.raw,pos+64,1);
            Put(p.raw,pos+104,Count()-j);
        }
        Put(p.raw,144,Animations());
        U table=p.Space(Animations()*24);
        p.Link(148,table);
        for (U j=0;j<Animations();++j) {
            U pos=table+j*24;
            p.String(pos,"animation"+std::to_string(j));
            Put(p.raw,pos+4,12+j);Put(p.raw,pos+8,j%2);Put(p.raw,pos+12,j+2);
            U track=p.Space(12),keys=p.Space(32);
            Put(p.raw,pos+16,1);p.Link(pos+20,track);
            Put(p.raw,track+4,2);p.Link(track+8,keys);
            for (U k=0;k<2;++k) {
                U key=keys+k*16,value=p.Space(12);
                Put(p.raw,key,1);
                Put(p.raw,key+4,(j+2)*k);
                Put(p.raw,key+8,1);
                p.Link(key+12,value);
                Put(p.raw,value,101+j%Count());
                p.Link(value+4,p.Space(28));
                Put(p.raw,value+8,Bits(k?.75f:.25f));
            }
        }
        return p.Finish();
    }
};
inline void Tick(U id,float elapsed) { std::printf(" t%u:%08x",id,Bits(elapsed)); }
inline void Node(U id,int left,int right,int top,int bottom,bool visible) {
    std::printf(" %u(%d,%d,%d,%d,%d)",id,left,right,top,bottom,int(visible));
}
inline void Animation(U state,U frame,U last,float elapsed) {
    std::printf(" %u/%u/%u/%08x",state,frame,last,Bits(elapsed));
}

template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Probe probe;
        if (i%11==0) probe.Empty(uiscene::Generate(0));
        probe.Insert(i);
        for (U j=0;j<3;++j) probe.Load(Case{i+j},j);
        probe.Move(i);
        probe.Select(i);
        probe.TickAll(i);
        probe.Dump();
        probe.Remove("Normal");
        probe.Remove("normal");
        probe.Dump();
        probe.Clear();
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace scenestack