#pragma once
#include "float_fixture.h"
#include <string>

namespace uimanagerdraw {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Select(const char* name) { std::printf(" program[%s]",name); }
inline void Sheet() { std::printf(" sheet"); }
inline void Draw(unsigned pass) { std::printf(" draw%u",pass); }
struct Trial {
    U n,head,alpha,queries=0;
    int width,height;
    float x,y;
    std::string shader;
    Trial(U i,floats::Random& r) : n(i),head(i%2),alpha(r.Next()) {
        static const int d[]{0,1,768,1080,1440,1920,4096,16777217,-1,-913,0x7fffffff,int(0x80000000)};
        width=n%4 ? d[(i/2)%12]:int(r.Next());
        height=n%5 ? d[(i/4)%12]:int(r.Next());
        x=float(int(r.Next()%10000)-2000)*.25f;
        y=float(int(r.Next()%8000)-1000)*.25f;
        if (!(n%17)) alpha=0x7fa12345;
        shader.assign(n%66,char('A'+r.Next()%26));
    }
    void Size(U i,int& w,int& h) {
        Check(head==i);
        w=queries%2?-111:width;
        h=queries%2?height:-222;
        ++queries;
    }
    bool Quad() const { return n%5!=0; }
    bool Cursor() const { return n%7!=0; }
    bool Texture() const { return n%4!=0; }
    bool Visible() const { return n%9!=0; }
    unsigned Pass() const { return (n%4)*4; }
    float Fade() const { return n%11?.75f:0.f; }
    bool Pending() const { return n&2; }
    void Print(const void* view,const void* projection,float a,bool dirty) {
        Check(queries==4+2*unsigned(Cursor() && Quad()));
        unsigned out[32]{};
        std::memcpy(out,view,64);
        std::memcpy(out+16,projection,64);
        std::printf(" %u %08x %u ",queries,floats::Bits(a),unsigned(dirty));
        floats::Print(out);
        std::puts("");
    }
};
template<class Host> int Run(int argc,char** argv) {
    floats::Random random{0xa4d080u};
    U n=argc>1?std::atoi(argv[1]):2048;
    Host h;
    for (U i=0;i<n;++i) {
        Trial t(i,random);
        h.Test(t);
    }
    return 0;
}
} // namespace uimanagerdraw