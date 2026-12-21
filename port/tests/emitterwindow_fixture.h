#pragma once
#include "curvepanel_fixture.h"
#include "emitterpreview_fixture.h"
#include <array>

namespace emitterwindow {
using namespace curvecontrol;
using curvepanel::Widget;
using curvepanel::Sizer;
using curvepanel::Add;
using curvepanel::Set;
using emitterpreview::Parameter;
using emitterpreview::Texture;
using emitterpreview::Slider;
using emitterpreview::Range;

inline void Window(U h,const wchar_t* title,int id,int x,int y,int w,int height,U style,const wchar_t* name) {
    Widget(h,0,id,name,title,int(style));
    std::printf(" %d,%d,%d,%d",x,y,w,height);
}
inline void Binding(int id,int last,U event,U action) {
    std::printf(" B%x,%x,%u,%u",id,last,event,action);
}
inline void Accelerator(int flags,int key,int id) {
    std::printf(" K%x,%x,%x",flags,key,id);
}
inline void Record(U count,const wchar_t* label,const wchar_t* name,float low,float high,float range,Key key) {
    std::printf(" C%u",count);
    Text(label);Text(name);Show(low);Show(high);Show(range);Show(key);
}

inline void CommandInfo(const char* name,const char* help) { std::printf(" [%s][%s]",name,help); }
inline void Catalog(const char* root,const char* mask,bool recurse) {
    std::printf(" [%s][%s]%u",root,mask,U(recurse));
}
inline void Log(const char* text) { std::printf(" L[%s]",text); }
inline void Popup(const wchar_t* text,const wchar_t* caption,int style) {
    std::printf(" !%u",U(style));Text(text);Text(caption);
}
inline void FloatControl(U value,U mask) { std::printf(" f%x.%x",value,mask); }
inline void Saved(const std::string& bytes) {
    auto end=bytes.find("\tLifetime");
    Check(end!=std::string::npos);
    Output(bytes.substr(0,end));
}
inline bool Open(const char* path) { std::printf(" o[%s]",path);return *path!=0; }
inline const char* ResolvePath(const char* name) { std::printf(" r[%s]",name);return "Disk\\Folder"; }
inline const char* VirtualPath(const char* path) {
    std::printf(" v[%s]",path);
    return "/Virtual\\Example/Alpha.BP";
}
inline void Title(const wchar_t* value) { Event('t');Text(value); }

struct Trial {
    U k;
    float position[3];
    const char* bone;
    bool selected,found,unit;
    explicit Trial(U i) : k(i),position{5.25f+float(i),-1.5f,0},
        bone(i%3==1?"-1":i%3==2?"missing-long-bone-name":nullptr),
        selected(i%4!=0),found(i%4>=2),unit(i%4==3) {}
    bool Create(int army,bool flag,int boneIndex,const float* point) const {
        std::printf(" +%d,%d,%u",boneIndex,army,U(flag));
        if (point) for (U i=0;i<3;++i) Show(point[i]);
        return k%7!=3;
    }
    U Mode() const { return (k/3)%3; }
    bool Stale() const { return !selected && (k&4)!=0; }
    const char* ExpectedBone() const { return bone && (!Mode() || selected)?bone:""; }
    U Count() const { return k%5==0?0:k%5==1?1:2; }
    const char* Blueprint(U i) const {
        return i?"Smoke_emit.bp":"/effects/Emitters/Example_One_emit.bp";
    }
    const char* Id() const { return k%2?"/virtual/test/Name_One_emit.bp":"Short_emit.bp"; }
    const wchar_t* file=nullptr;
    std::wstring path;
    const wchar_t* directory=L"Disk\\Selected";
    bool choose=true;
    void Select(int id) {
        std::printf(" #%.3x",id);
        choose=(k%9!=4);
        if (id>=0x29e && id<=0x2a0) {
            file=(k%2)?L"smoke.medium.DDS":L"\u03bc.dds";
        } else if (id==0x2a8) {
            const wchar_t* names[]{L"Delta_A_B.bp",L"Unsplit.bp",L"_START.bp",L"bad.lua",L"UPPER.BP"};
            file=names[k%5];
        } else {
            file=k%11==3?L"BadExtension.dds":L"Alpha_Complex_Unit.bp";
        }
        path=std::wstring(directory)+L"\\"+file;
    }
    bool Dialog(const wchar_t* title,const wchar_t* folder,const wchar_t* mask,int style) const {
        std::printf(" ?%x",U(style));Text(title);Text(folder);Text(mask);
        return choose;
    }
    U Lookup(const char* name) const {
        std::printf(" b[%s]",name);
        return k%7;
    }
    bool Kind(char id) const {
        Event(id);
        if (id=='B') return k%7==2;
        if (id=='T') return k%7==1;
        return k%7>=3;
    }
    int Width(U h) const { return int((h*31+k*29)%113)-10; }
    int Height(U h) const { return 9+int((h+k*7)%23); }
    float Tick() const { return 1.5f*k; }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):32;
    Driver::Setup();
    for (U i=0;i<n;++i) {
        Trial t(i);
        std::printf("%u",i);
        {
            Driver d(t);
            d.RecordAll();
            if (t.Mode()!=2) for (int id:{0x29b,0x29c,0x29d,int(0x29e + i%3),0x2a8,0x29d,0x2ad,0x2ae}) {
                t.Select(id);
                d.Command(id);
            }
        }
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace emitterwindow
