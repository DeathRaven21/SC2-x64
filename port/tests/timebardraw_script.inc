#include "float_fixture.h"
namespace bardraw {
struct Record {
    int64_t start,end;
    const char* name;
    uint32_t color;
};
struct FontSize { float height,ascent,leading; };
static FontSize font;
static float Measure(const char* text) {
    std::printf("W%s ",text);
    return float(std::strlen(text))*3.75f;
}
template<class V>
static void Text(const char* text,const V& pos,const V& u,const V& v,uint32_t color,float limit) {
    std::printf("T%s ",text);
    floats::Print(pos); floats::Print(u); floats::Print(v);
    floats::Print(color); floats::Print(limit);
}
static void Render(float,float,float,float,float);
static void Clear();
static void Add(const Record&);
static void Exercise(int count) {
    floats::Random r{3419761};
    const char* names[]{"Draw","build","BUILD","Draw","Overhead","z","draw","Z","Ui",
                        "Frame/Wait for other thread","","8","mixer","ab","aa","AI"};
    constexpr float windows[]{1.f,.5f,2.f,.25f,0.f,-1.f,.88f,.0625f,4.f};
    for (int i=0;i<count;++i) {
        Clear();
        const int64_t now=3+2*i;
        int records=i==0 ? 0 : (i==1 ? 1024 : int(r.Next()%39));
        for (int j=0;j<records;++j) {
            const auto end=now-int(r.Next()%(i==1 ? 5 : 13))+2;
            Add({end-int(r.Next()%16),end,names[r.Next()%16],r.Next()});
        }
        font={float(1+r.Next()%18),float(1+r.Next()%11),float(r.Next()%4)*.5f};
        float x=r.Value(),y=r.Value(),w=10+float(r.Next()%700),h=50+r.Value();
        Render(x,y,w,h,windows[i%9]);
        std::putchar('\n');
    }
}
} // namespace bardraw
