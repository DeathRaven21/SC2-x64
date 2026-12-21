#pragma once
#include "debugdraw_fixture.h"
#include "prim_batch_fixture.h"
#include <cstdint>

namespace debugdraw {
using Matrix=gpg::Matrix4;
struct Scene {
    Matrix projection,view,combined;
    Vec v[4];
    U colors[4];
    int width,height,fonts[4];
    const char* text[4];
    unsigned lines,labels,world,screen,quads;
};
inline void Text(int height,const char* text,Vec p,Vec x,Vec y,U color,float limit) {
    std::printf("text %d %s ",height,text);
    floats::Print(p);
    floats::Print(x);
    floats::Print(y);
    floats::Print(color);
    floats::Print(limit);
    std::puts("");
}
inline void Font(int height,const char* face) { std::printf("font %d %s\n",height,face); }
inline void Select(const char* name) { std::printf("select %s\n",name); }
inline void Solid(U color) { std::printf("solid %08x\n",color); }
void Render(const Scene&);

inline int Scenes(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 1024;
    floats::Random r{0x457220};
    for (int i=0;i<count;++i) {
        Scene s{};
        for (auto* m:{&s.view,&s.projection,&s.combined})
            for (auto& row:m->row)
                for (auto& x:row) x=r.Value()*.005f;
        if (i%4==0) s.combined={{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
        for (int j=0;j<4;++j) {
            s.v[j]={r.Value()*.01f,r.Value()*.01f,r.Value()*.01f};
            s.colors[j]=r.Next();
            s.fonts[j]=12+int(r.Next()%3);
            constexpr const char* words[]{"a very long debug label","short","two","a second label spanning the inline buffer"};
            s.text[j]=words[j];
        }
        if (i%9==0) s.v[0]={-1,1,1};
        s.width=800+int(r.Next()%2500);
        s.height=600+int(r.Next()%1200);
        s.lines=r.Next()%5;
        s.labels=r.Next()%5;
        s.world=r.Next()%5;
        s.screen=r.Next()%5;
        s.quads=r.Next()%5;
        if (i%17==0) s.lines=s.labels=s.world=s.screen=s.quads=0;
        Render(s);
    }
    return 0;
}
} // namespace debugdraw
