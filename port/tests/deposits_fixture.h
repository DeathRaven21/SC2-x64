#pragma once
#include "../include/gpg/Collision.h"
#include "../include/gpg/Rect.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace deposits {
using U=std::uint32_t;
using gpg::Rect2i;
using gpg::Rect2f;
using gpg::Vector3;
struct Point { int x,y; };
struct Entry { Rect2i r; int t; };
struct Field { const std::uint16_t* samples; int w,h; };
struct View {
    gpg::Plane planes[6];
    U count;
};
static U trial;
static void Check(bool b) {
    if (!b) { std::fprintf(stderr,"resource trial %u failed\n",trial); std::abort(); }
}
static void Emit(Entry e) {
    std::printf(" %d,%d,%d,%d:%d",e.r.x0,e.r.y0,e.r.x1,e.r.y1,e.t);
}
static void Measure(double d) {
    U bits=0x7fc00000;
    if (!std::isnan(d)) {
        float v=float(d);
        std::memcpy(&bits,&v,sizeof(bits));
    }
    std::printf(" %08x",bits);
}
static void Result(bool ok,Point p) { std::printf(" %d:%d,%d",int(ok),p.x,p.y); }

template<class D> void Exercise(D& input) {
    U seed=trial*31+1;
    auto pick=[&](int n) { seed=1664525*seed+1013904223; return int((seed>>8)%U(n)); };
    auto point=[&]() { return Point{pick(27)-7,pick(24)-9}; };
    auto size=[&]() { return Point{pick(13)-3,pick(12)-2}; };
    auto position=[&]() {
        auto p=point();
        Vector3 v{p.x+pick(8)*.25f,1234.f,p.y+pick(8)*.25f};
        if (pick(12)==0) v.x+=65536.f;
        if (pick(48)==0) v.z=std::numeric_limits<float>::infinity();
        return v;
    };
    auto rect=[&]() {
        auto p=point(),s=size();
        return Rect2i{p.x,p.y,p.x+s.x,p.y+s.y};
    };
    if (trial%11==0) {
        // Equidistant centers with exact and inexact square roots.
        int z=trial%5;
        input.Add(1,{-2,z-1,0,z+1});
        input.Add(1,{0,z-1,2,z+1});
        input.Nearest({0,0},10,1);
        input.Nearest({0,0},std::sqrt(float(1+z*z)),1);
        input.Nearest({0,0},0,1);
    } else {
        for (U i=0;i<trial%32;++i) {
            int t=pick(4);
            if (i&1) input.Add(t,rect());
            else { auto p=position(); input.Add(t,p,size()); }
        }
    }
    input.Dump();
    for (U i=0;i<24;++i) {
        int t=pick(4);
        auto p=position();
        auto s=size();
        auto r=rect();
        if (input.Count() && i%2==0) {
            auto e=input.At(pick(input.Count()));
            t=e.t;
            r=e.r;
            if (i%4) r.x0=r.x1;
            else if (i%8) { --r.x0; ++r.x1; }
        }
        Rect2f f{float(r.x0),float(r.y0),float(r.x1),float(r.y1)};
        if (i%3) { f.x0-=.25f; f.y1+=.5f; }
        if (i==23) f.x0=std::numeric_limits<float>::quiet_NaN();
        std::printf(" %02x",input.Checks(t,p,s,r,f));
        auto origin=point();
        if (i==0) origin={50000,0};
        input.MeasureDistances(origin,s);
        input.Nearest(origin,pick(25)-2.f,t);
    }
    std::uint16_t heights[17*13];
    for (auto& x:heights) x=std::uint16_t(pick(4096));
    View v{{{{1,0,0},-2},{{-1,0,0},10},{{0,0,1},0},{{0,0,-1},8},
            {{0,1,0},-22},{{0,-1,0},25}},trial%7};
    input.Visible(v,{heights,17,13},trial%4);
    input.Resize(input.Count()+5);
    input.Dump();
    input.Resize(input.Count()-5);
}
template<class D> int Run(int argc,char** argv,const char* path) {
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    D::Init();
    auto file=std::fopen(path,"w+b");
    Check(file);
    auto maps=argc>3 ? std::fopen(argv[3],"rb"):nullptr;
    if (argc>3) Check(maps);
    for (trial=0;trial<n;++trial) {
        D input;
        std::printf("%u",trial);
        if (!maps) Exercise(input);
        else {
            U count;
            Check(std::fread(&count,4,1,maps)==1);
            for (U i=0;i<count;++i) {
                int t;
                Point size;
                Vector3 p;
                Check(std::fread(&t,4,1,maps) && std::fread(&p,12,1,maps) && std::fread(&size,8,1,maps));
                input.Add(t,p,size);
                auto e=input.At(i);
                Check(e.t==t);
                auto r=e.r;
                Rect2f f{float(r.x0),float(r.y0),float(r.x1),float(r.y1)};
                std::printf(" %02x",input.Checks(t,p,size,r,f));
                input.Nearest({int(p.x),int(p.z)},2,t);
            }
            input.Dump();
        }
        std::rewind(file);
        input.Save(file);
        auto len=std::ftell(file);
        Check(len>0);
        std::rewind(file);
        for (long i=0;i<len;++i) {
            int c=std::fgetc(file);
            Check(c!=EOF);
            std::printf("%02x",c);
        }
        std::rewind(file);
        D loaded;
        loaded.Resize(15);
        loaded.Load(file);
        Check(loaded.Count()==input.Count());
        loaded.Dump();
        std::puts("");
    }
    if (maps) Check(std::fgetc(maps)==EOF && !std::fclose(maps));
    Check(!std::fclose(file) && !std::remove(path));
    return 0;
}
} // namespace deposits
