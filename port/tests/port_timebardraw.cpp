#include "../src/moho/TimeBarDraw.h"
#include "../src/moho/TimeBar.h"
#include "../src/moho/GameTime.h"
#include "timebardraw_script.inc"

namespace bardraw {
using namespace Moho;
struct Trace : TimeBarRenderer {
    void Solid(uint32_t color) override { floats::Print(color); }
    void Quad(const TextureVertex& a,const TextureVertex& b,
              const TextureVertex& c,const TextureVertex& d) override {
        floats::Print(a); floats::Print(b); floats::Print(c); floats::Print(d);
    }
    void Line(const TextureVertex& a,const TextureVertex& b) override {
        floats::Print(a); floats::Print(b);
    }
    Metrics Font(int size,const char* name) override {
        std::printf("F%d %s ",size,name);
        return {font.height,font.ascent,font.leading};
    }
    float Width(const char* text) override { return Measure(text); }
    void Text(const char* s,gpg::Vector3 pos,gpg::Vector3 u,gpg::Vector3 v,
              uint32_t color,float limit) override {
        bardraw::Text(s,pos,u,v,color,limit);
    }
};
static void Clear() { TimeBar::Get().Clear(); }
static void Add(const Record& e) { TimeBar::Get().Record({e.start,e.end,e.name,e.color}); }
static void Render(float x,float y,float w,float h,float seconds) {
    Trace trace;
    DrawTimeBar(trace,x,y,w,h,seconds);
}
} // namespace bardraw
int main(int argc,char** argv) {
    gpg::time::gLastTicks=INT64_C(1)<<61;
    gpg::time::gFrequency=8;
    gpg::time::gSecondsPerTick=.125f;
    if (Moho::GameTicks()!=1) return 2;
    bardraw::Exercise(argc>1 ? std::atoi(argv[1]) : 512);
}
