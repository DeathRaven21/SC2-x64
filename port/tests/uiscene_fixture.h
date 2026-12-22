#pragma once
#include "stored_bdf.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>

namespace uiscene {
using U=std::uint32_t;
struct View { int x,y,w,h; };
struct Node {
    unsigned id=0;
    int order=0;
    int selectionIndex=0;
    int radioAxis=0,radioSelection=-1;
    bool radioAnimate=false;
    U mUnknown18=0,mUnknown1C=0;
    std::string name;
    int l=0,r=0,t=0,b=0;
    U rotation=0;
    bool visible=false,skip=false,secondary=false;
    int parent=-1;
    std::vector<unsigned> children;
    std::map<int,std::vector<std::pair<std::string,std::string>>> events;
};

struct Memory final : BaseIO {
    Bytes data;
    unsigned at=0;
    void* Alloc(size_t n) override { return std::malloc(n?n:1); }
    void Free(void* p) override { std::free(p); }
    void* AllocSection(unsigned,unsigned n) override { return Alloc(n); }
    void FreeSection(unsigned,void* p) override { Free(p); }
    void* Open(const char*) override { at=0; return this; }
    void Close(void*) override {}
    bool Read(void*,void* p,unsigned n) override {
        if (n>data.size()-at) return false;
        std::memcpy(p,data.data()+at,n);
        at+=n;
        return true;
    }
};

struct Packed {
    Bytes raw;
    std::vector<unsigned> fixups;
    unsigned Space(unsigned n) {
        auto pos=unsigned(raw.size());
        raw.resize(pos+((n+3)&~3u));
        return pos;
    }
    void Link(unsigned pos,unsigned target) {
        Put(raw,pos,target);
        fixups.push_back(pos);
    }
    void String(unsigned pos,const std::string& text) {
        auto data=Space(unsigned(text.size())+1);
        Link(pos,data);
        std::memcpy(raw.data()+data,text.c_str(),text.size()+1);
    }
    Bytes Finish() {
        auto n=unsigned(fixups.size());
        Bytes b(32+((4*n+4+31)&~31u));
        std::memcpy(b.data(),"MFDB",4);
        Put(b,4,7);
        Put(b,24,n);
        Put(b,28,1);
        for (unsigned i=0;i<n;++i) Put(b,32+i*4,fixups[i]);
        AppendStoredBody(b,raw);
        return b;
    }
};

static inline Bytes Generate(unsigned trial,bool radio=false) {
    Packed p;
    U seed=trial+1337;
    auto pick=[&](unsigned n) {seed=1664525u*seed+1013904223u;return (seed>>8)%n;};
    p.Space(152);
    Put(p.raw,0,1280); Put(p.raw,4,720);
    unsigned n=trial%51;
    auto first=p.Space(n*108);
    Put(p.raw,16,n);
    p.Link(20,first);
    for (U i=0;i<n;++i) {
        auto pos=first+108*i;
        U count=std::min(3u,n>3*i+1?n-3*i-1:0);
        auto list=p.Space(count*4);
        Put(p.raw,pos,count);
        p.Link(pos+4,list);
        for (U j=0;j<count;++j) Put(p.raw,list+4*j,102+3*i+j);
        U events=(trial+i)%3;
        auto handlers=p.Space(events*12);
        Put(p.raw,pos+8,events);
        p.Link(pos+12,handlers);
        for (U j=0;j<events;++j) {
            auto entry=handlers+j*12,args=p.Space(16);
            Put(p.raw,entry,j?2:5);
            Put(p.raw,entry+4,2);
            p.Link(entry+8,args);
            p.String(args,"Action_"+std::to_string(i));
            p.String(args+4,"");
            p.String(args+8,"PlaySound");
            p.String(args+12,"Long string argument "+std::to_string(j));
        }
        U l=pick(512),t=pick(320);
        auto r=p.Space(28);
        Put(p.raw,r,l); Put(p.raw,r+4,l+pick(512));
        Put(p.raw,r+8,t); Put(p.raw,r+12,t+pick(256));
        Put(p.raw,r+24,0x3f000000|pick(65536));
        p.Link(pos+16,r);
        p.String(pos+20,(i%2?"test":"layout_with_a_long_name")+std::to_string(i));
        p.String(pos+24,"");
        Put(p.raw,pos+28,101+i);
        Put(p.raw,pos+32,pick(4)?1:0);
        for (U k=0;k<6;++k) {
            Put(p.raw,pos+36+8*k,pick(500)-30);
            Put(p.raw,pos+40+8*k,pick(6)==1);
        }
        Put(p.raw,pos+84,pick(8)==0);
        Put(p.raw,pos+88,pick(8)==0);
        Put(p.raw,pos+92,i%7==1?~0u:i%7==2?0x80000000u:(i+trial)%9);
        Put(p.raw,pos+96,pick(5)==0);
        Put(p.raw,pos+100,pick(3)==1);
        Put(p.raw,pos+104,(n-i+trial)%n);
    }
    if (radio) {
        auto pos=p.Space(120),r=p.Space(28);
        Put(p.raw,32,1);
        p.Link(36,pos);
        p.Link(pos+16,r);
        Put(p.raw,r+16,0x3f800000u+trial);
        Put(p.raw,r+20,0xc1000000u-trial);
        p.String(pos+20,"radio_group");
        p.String(pos+24,"");
        Put(p.raw,pos+28,800);
        Put(p.raw,pos+32,1);
        Put(p.raw,pos+104,n);
        Put(p.raw,pos+108,trial%4);
        Put(p.raw,pos+112,trial%3);
        Put(p.raw,pos+116,n && trial%7?101+trial%n:0xffffffffu);
    }
    return p.Finish();
}

template<class Scene> void Report(Scene& s,int pass) {
    std::printf("Pass %d %u\n",pass,s.Size());
    for (unsigned j=0;j<s.Size();++j) {
        auto e=s.Describe(j);
        std::printf("%u %d %s %d %d %d %d %08x %d%d%d %d",e.id,e.order,e.name.c_str(),
                    e.l,e.r,e.t,e.b,e.rotation,e.visible,e.skip,e.secondary,e.parent);
        std::printf(" index %d",e.selectionIndex);
        std::printf(" radio %d,%d,%d words %08x,%08x",e.radioAxis,e.radioSelection,int(e.radioAnimate),
                    e.mUnknown18,e.mUnknown1C);
        for (auto i:e.children) std::printf(" +%u",i);
        for (auto& [event,actions]:e.events) {
            std::printf(" #%d",event);
            for (auto& [name,arg]:actions) std::printf(" %s=%s",name.c_str(),arg.c_str());
        }
        std::printf(" hit %d %d %d %d\n",s.Find(e.id),s.Pick(e.l,e.t,0),s.Pick(e.r,e.b,1),
                    s.Pick((e.l+e.r)/2,(e.t+e.b)/2,0));
    }
    std::printf("Draw %d",s.Find(~0u));
    s.Draw(pass!=2);
    std::puts("");
}

template<class Scene> int Run(int argc,char** argv) {
    bool files=argc>1 && !std::strcmp(argv[1],"--stock");
    int n=files?0:argc>1?std::atoi(argv[1]):512;
    auto* in=files?std::fopen("scenes.dat","rb"):nullptr;
    if (files && (!in || !std::fread(&n,4,1,in))) return 5;
    for (int i=0;i<n;++i) {
        Memory io;
        if (files) {
            unsigned size=0;
            if (!std::fread(&size,4,1,in)) return 6;
            io.data.resize(size);
            if (!std::fread(io.data.data(),size,1,in)) return 7;
        } else io.data=Generate(i,i%5!=0);
        File f(io);
        std::int64_t start=0;
        unsigned bytes=0;
        std::printf("Scene %d\n",i);
        if ((!files || Scene::useCompressed) && (f.Load("ui",start,bytes) || f.Count()!=1)) return 8;
        View viewport={17+i%73,21-i%109,1025+i%127,747+i%51};
        Scene s;
        if (!s.Load(f,files?&io.data:nullptr,1280,720,i&1?&viewport:nullptr)) return 9;
        Report(s,0);
        s.Arrange(1919,1081,nullptr);
        Report(s,1);
        s.Arrange(1600,900,&viewport);
        Report(s,2);
    }
    if (in) std::fclose(in);
    return 0;
}
} // namespace uiscene
