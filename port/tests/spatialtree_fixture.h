#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace tree {
using U=std::uint32_t;
constexpr int Slots=56;
struct Vec { float x,y,z; };
struct Box { Vec low,high; };
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float x) { U u; std::memcpy(&u,&x,4); return u; }

struct Digest {
    U word=2166136261u;
    void Add(U x) { word=(word^x)*16777619u; }
    void Data(const void* data,int n) {
        for (int i=0;i<n;++i) {
            U bits;
            std::memcpy(&bits,static_cast<const char*>(data)+i*4,4);
            Add(bits);
        }
    }
};

struct Sequence {
    U seed=0x381fd44u;
    U Next() { seed=seed*1664525u+1013904223u; return seed; }
    int Pick(int max) { return int((Next()>>7)%max); }
    Box Bounds(int w,int h) {
        float x=float(Pick(w*2+64)-32)*0.5f,z=float(Pick(h*2+64)-32)*0.5f;
        if (!Pick(4)) { x=2;z=15; }
        float y=float(Pick(40)-20);
        return {{x,y,z},{x+float(1+Pick(44)),y+float(1+Pick(24)),z+float(1+Pick(32))}};
    }
    float Key() {
        constexpr float keys[]{0,-1,1,2,3,-2,0.5f,-0.f,1,-3,3};
        return keys[Pick(11)];
    }
    unsigned Flags() {
        constexpr U flags[]{0x100,0x400,0x200,0x800,0x500,0x600,0xc00,0x300};
        return flags[Pick(8)]|U(Pick(32));
    }
};
template<class Tree> int Run(int n) {
    Tree db;
    Sequence r;
    db.Resize(256,128);
    for (int i=0;i<Slots;++i) {
        db.Attach(i,0x100u<<(i%4));
        db.Key(i,float(i%7-3));
        db.Move(i,{{1,float(i),0},{float(i+2),float(i+1),32}});
    }
    db.Show(0);
    for (int j=0;j<505;++j) db.Move(0,{{1,-1,1},{float(508-j),0,1}});
    db.Show(1);
    db.Refresh(0);
    db.Show(2);
    for (int i=0;i<n;++i) {
        int k=r.Pick(Slots);
        int op=r.Pick(14);
        if (op==0) db.Detach(k);
        else if (op==1) db.Attach(k,r.Flags());
        else if (op==2) db.Resize(256,128);
        else if (!db.Has(k)) {
            unsigned flags=r.Flags();
            db.AttachAt(k,flags,r.Bounds(256,128));
        } else if (op<6) db.Key(k,r.Key());
        else if (op==6) db.Refit(k);
        else db.Move(k,r.Bounds(256,128));
        db.Show(3+i);
    }
    for (int d:{64,128,256,512,1024,2048,0}) {
        for (int i=0;i<Slots;++i) db.Detach(i);
        db.Resize(d,d>1024 ? 1024 : d);
        for (int i=0;i<Slots;++i) {
            unsigned flags=r.Flags();
            db.AttachAt(i,flags,r.Bounds(d,d>1024 ? 1024 : d));
        }
        db.Refit(3);
        db.Show(d);
    }
    return 0;
}
} // namespace tree
