#pragma once
#include "curvecontrol_fixture.h"

namespace emitterpreview {
using namespace curvecontrol;
inline void Parameter(unsigned i,float value) { std::printf(" P%u",i);Show(value); }
inline void Curve(unsigned i,U count,float range) { std::printf(" C%u.%u",i,count);Show(range); }
inline void Texture(unsigned i,const char* value) { std::printf(" T%u[%s]",i,value); }
inline void Field(U i,const wchar_t* value) { std::printf(" F%x",i);Text(value); }
inline void Refreshed(U i) { std::printf(" R%u",i); }
inline void Slider(int tick) { std::printf(" s%d",tick); }
inline void Range(int low,int high) { std::printf(" r%d,%d",low,high); }
inline void State(double repeat,bool active) {
    std::printf(" m%u",U(active));floats::Print(repeat);
}

inline void Choice(U h,int value) { std::printf(" Q%x.%d",h,value); }
inline void CheckedItem(U h,int id,bool value) { std::printf(" K%x.%x.%u",h,U(id),U(value)); }
inline void Close(U mode) { std::printf(" X%u",mode); }

struct Trial {
    U k,panels;
    const wchar_t *repeat,*textures[3]{L"/textures/test.dds",L"/ramp/\u03bb",L""};
    const char *blueprint,*bone;
    float position[3],tick;
    bool attached,active,paused,fill=false;
    const char* image[3]{"/textures/smoke.dds","/ramp/\xce\xbb",""};
    const wchar_t* path=L"effects/\u03bb/test.bp";
    const wchar_t* newId=L"TestBlueprint \u03bc";
    explicit Trial(U n) : k(n),panels(n%4),position{float(k)-44.25f,-1,6.125f},
        tick(float(int(n%43)-4)*1.5f),attached(bool(n&1)),active(n%3==1),paused(n%13==3) {
        const wchar_t* periods[]{L"50",L"0.001",L"0",L"1",L"1.0001",L"-2.5",L"x",L"10.25",L"4e1"};
        repeat=periods[n/2%9];
        const char* names[]{"","short","preview-long-blueprint-name","miss"};
        blueprint=names[n/3%4];
        bone=n%4==1? "-2":"missing";
        if (n%9==4) tick=1;
    }
    void ForFill() {
        fill=true;
        paused=(k&1)!=0;
        active=k%11!=0;
        blueprint=(k&1)?"MiXeD\\Long\\Emitter.BP":"Test.BP";
        if (k%3) image[2]="water.dds";
    }
    U Definition(U i) const { return (k+i*5)%27; }
    U Count(U i) const { return 1+(k+i)%4; }
    Key Sample(U i,U j) const {
        float value=(k%3)?(float(int((k+i+j*3)%17)-8)*.125f):(float(int(j)-1)*51.375f);
        return {float(j+1)*.125f,value,float(i+j)*.625f};
    }
    int Fidelity() const { Event('Y');return int(k%8)-1; }
    U Lookup(const char* name) const { std::printf(" D[%s]",name);return k%9; }
    bool Open(const char* name) const { std::printf(" A[%s]",name);return k%13!=2; }
    const wchar_t* Number(U id) const {
        std::printf(" G%x",id);
        switch (id) {
        case 0x18c: return k%3?L"-1":L"1.25tail";
        case 0x190: return repeat;
        case 0x1a0: return L"6";
        case 0x1a4: return L"2";
        case 0x1a8: return L"3e-3";
        case 0x1ac: return L"100";
        default: std::abort();
        }
    }
    bool Option(U menu,int id) const {
        std::printf(" O%x.%x",menu,U(id));
        return ((k%19+U(id))%5)<2;
    }
    int Blend() const { Event('B');return int(k%7)-1; }
    bool Play() const { Event('p');return (k&4)!=0; }
    int Scroll() const { Event('s');return int(k%19)-2; }
    bool Create(const char* name,int army,bool flag,int boneIndex,const float* point) const {
        std::printf(" +[%s]%d,%u,%d",name?name:"-",army,U(flag),boneIndex);
        if (point) for (U i=0;i<3;++i) Show(point[i]);
        return !name || std::strcmp(name,"miss")!=0;
    }
    float Get(U index) const {
        if (index!=3) {
            std::printf(" g%u",index);
            switch (index) {
            case 4: return -float(k%30)*.125f;
            case 5: return (.375f+float(k%17))*1.125f;
            case 7: return float(k%5)-1.25f;
            case 8: return float(k%4);
            case 14: return float(k%5)*.5f;
            case 16: return float(int(k%7)-3)*.01f;
            case 19: return k%3?100:99.875f;
            default: return float(int((index+k)%5)-2);
            }
        }
        std::printf(" t");Show(tick);
        return tick;
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    Driver::Setup();
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u",i);
        {
            Driver d(t);
            d.Apply(true);
            d.Play();
            d.Tick();
            d.Scroll();
            d.Tick();
            d.Apply(false);
            d.Expire();
            d.Play();d.Scroll();d.Tick();
            d.Apply(false);
            d.Tick();
        }
        t.ForFill();
        {
            Driver d(t);
            d.Populate();
            d.Write();
            d.Expire();
            d.Populate();
        }
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace emitterpreview
