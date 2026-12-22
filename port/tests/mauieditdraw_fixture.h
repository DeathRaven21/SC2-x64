#pragma once
#include "maui_host.h"
#include <algorithm>

namespace mauitest {
struct TraceDraw {
    U h=1,count=0,solids=0;
    void Word(U n) { h=h*16777619u+n; }
    void Solid(U color) { ++solids;Word(0x1111);Word(color); }
    void Glyph(U w,U h,const unsigned char* p,U n) {
        Word(0x2222);Word(w);Word(h);Word(n);
        for (U j=0;j<n;++j) Word(p[j]);
    }
    void Vertex(const void* v) {
        U words[6];
        std::memcpy(words,v,sizeof words);
        for (U n:words) Word(n);
    }
    void Quad(const void* a,const void* b,const void* c,const void* d) {
        Vertex(a);Vertex(b);Vertex(c);Vertex(d);
        ++count;
    }
};
inline TraceDraw geometry;
struct Style {
    U i;
    bool Shadow() const { return i&1; }
    bool Background() const { return i&2; }
    bool Caret() const { return i&4; }
    U First() const { return (i>>3)%4; }
    U Visible() const { return (i>>5)%10; }
    U SelectionStart() const { return (i*17)%8; }
    U SelectionEnd() const { return SelectionStart()+(i*23)%7; }
    U Position() const { return i%12; }
    U Color(U v) const { return (i+9)*1664525u+v*1013904223u; }
    float Alpha() const { return (int(i%13)-2)*.137f; }
    float Fade() const { return (i%6)*.22f; }
};

template<class Host> int DrawCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        Host host;
        host.Build();
        host.Run("box(edit,10.75,-20.125,137.25,23.5,1)");
        host.Set(u8"Édito ☀ κόσμος");
        geometry={};
        host.Render(Style{i});
        std::printf("%u %u %u %08x\n",i,geometry.count,geometry.solids,geometry.h);
        host.End();
    }
    return 0;
}
} // namespace mauitest
