#pragma once
#include "../src/moho/Eyefinity.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>

namespace monitors {
using namespace Moho::adl;
using Moho::Eyefinity;
using Moho::EyefinityGrid;
using Moho::EyefinityPanel;
static int test,issue,primary,rows,cols,total,w,h,rotation;
static bool framed;
static Allocate allocate;
static int openModules,controllers;
static Adapter* failedInfo;
inline void Check(bool ok) { if (!ok) {std::fprintf(stderr,"failed at %d\n",test);std::abort();} }
inline bool Flags(int i,unsigned& flags) {
    std::printf("D%d ",i);
    flags=i==primary ? 5 : 1;
    return i<4;
}
inline void* LoadDriver(const wchar_t* name) {
    bool first=std::wcscmp(name,L"atiadlxx.dll")==0;
    Check(first || !std::wcscmp(name,L"atiadlxy.dll"));
    if (issue>=0) std::printf("L%d ",int(first));
    if (issue==1 || (first && (test&4))) return nullptr;
    ++openModules;
    return &test;
}
template<class T> T* New(int n) {
    T* p=static_cast<T*>(allocate(n*int(sizeof(T))));
    std::memset(p,0,n*sizeof(T));
    return p;
}
inline int Start(Allocate callback,int one) {
    Check(one==1 && callback);
    if (issue==3) return -1;
    ++controllers;
    allocate=callback;
    return 0;
}
inline int Destroy() { Check(controllers==1); --controllers; return 0; }
inline int Count(int* count) {
    *count=issue==5 ? 0 : 4;
    return issue==4 ? -1 : 0;
}
inline int Adapters(Adapter* a,int bytes) {
    Check(bytes==4*0x624 && !a[2].index && !a[0].size);
    for (int i=0;i<4;++i) {
        a[i].index=40+i;
        a[i].osDisplay=primary;
        a[i].present=i>0;
        a[i].exists=i!=1;
    }
    if (issue==7) a[2].present=a[3].present=0;
    if (issue==6) { failedInfo=a; return -1; }
    return 0;
}
inline int MapDisplays(int id,int* nm,void** maps,int* nt,Target** targets,int option) {
    Check(id==42 && option==1);
    *maps=New<int>(*nm=1);
    *targets=New<Target>(*nt=issue==9 ? 1 : total);
    for (int i=0;i<*nt;++i) (*targets)[i].display=100+i;
    return issue==8 ? -1 : 0;
}
inline int Index(int id,int n,Target* a,int* out) {
    Check(id==42 && n==total && a[0].display==100);
    *out=71;
    return issue==10 ? -1 : 0;
}
inline int Details(int id,int index,Map* map,int* np,GridTarget** positions,
                   int* nn,NativeMode** native,int* nb,BezelMode** bezel,
                   int* nt,BezelMode** temporary,int* no,Offset** offsets,int option) {
    Check(id==42 && index==71 && option==2);
    map->rows=rows;
    map->columns=cols+(issue==12);
    *native=New<NativeMode>(*nn=2);
    *bezel=New<BezelMode>(*nb=2);
    *temporary=New<BezelMode>(*nt=1);
    if (issue!=13) {
        if (framed) {
            (*bezel)[1].width=w;
            (*bezel)[1].height=h;
            (*bezel)[1].index=991;
        } else {
            (*native)[1].width=w;
            (*native)[1].height=h;
        }
    }
    *positions=New<GridTarget>(*np=total);
    *offsets=New<Offset>(*no=total+1);
    for (int i=0;i<total;++i) {
        auto& p=(*positions)[total-1-i];
        p.display=((i==0 && issue==14) || (i==1 && issue==-2)) ? -1 : 100+i;
        p.row=i/cols;
        p.column=i%cols;
        auto& o=(*offsets)[total-i];
        o.display=100+i;
        o.index=issue==-1 ? -1 : 991;
        o.width=1790+i;
        o.height=1000-i;
        o.x=p.column*1900+3;
        o.y=p.row*1060+5;
    }
    return issue==11 ? -1 : 0;
}
inline int Modes(int id,int display,int* n,Mode** out) {
    int i=display-100;
    Check(id==42 && i>=0 && i<total);
    if (issue>=0) std::printf("M%d ",i);
    if ((issue==15 && i%2==0) || (issue==16 && i%2==1) ||
        (issue==17 && i!=total-1) || issue==18) return -1;
    *out=New<Mode>(*n=1);
    (*out)->width=w+(issue==19 && !i);
    (*out)->height=h;
    (*out)->rotation=rotation;
    return 0;
}
inline Entry LookupDriver(void* module,const char* name) {
    Check(module==&test);
    const struct Export { const char* name; Entry fn; } names[]={
        {"ADL_Main_Control_Create",reinterpret_cast<Entry>(Start)},
        {"ADL_Main_Control_Destroy",reinterpret_cast<Entry>(Destroy)},
        {"ADL_Adapter_NumberOfAdapters_Get",reinterpret_cast<Entry>(Count)},
        {"ADL_Adapter_AdapterInfo_Get",reinterpret_cast<Entry>(Adapters)},
        {"ADL_Display_SLSMapIndex_Get",reinterpret_cast<Entry>(Index)},
        {"ADL_Display_SLSMapConfig_Get",reinterpret_cast<Entry>(Details)},
        {"ADL_Display_Modes_Get",reinterpret_cast<Entry>(Modes)},
        {"ADL_Display_DisplayMapConfig_Get",reinterpret_cast<Entry>(MapDisplays)},
    };
    for (int i=0;i<8;++i) if (!std::strcmp(names[i].name,name))
        return issue==2 && i==(test/32)%8 ? nullptr : names[i].fn;
    Check(false);
    return nullptr;
}
inline void UnloadDriver(void* module) { Check(module==&test && openModules==1);--openModules; }
inline void Show(int enabled,int supported,int index,int count,const EyefinityGrid& g,
                 const EyefinityPanel* p,int x,int y,int width,int height) {
    std::printf("=%d,%d,%d,%d|%d,%d,%d,%d,%d,%d|%d,%d,%d,%d ",enabled,supported,index,count,
        g.enabled,g.columns,g.rows,g.width,g.height,g.bezel,x,y,width,height);
    if (p) for (int i=0;i<count;++i,++p)
        std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d ",p->column,p->row,p->x,p->y,p->width,p->height,
            p->visibleX,p->visibleY,p->visibleWidth,p->visibleHeight,p->preferred);
    std::puts("");
}
template<class VM> int Run(int n) {
    const char* normal[]={"game","/other"};
    const char* disabled[]={"game","/DISABLE_Eyefinity"};
    for (test=0;test<n;++test) {
        std::printf("t%d ",test);
        issue=test%32;
        primary=(test*7+test/32)%5;
        cols=2+((test*3+test/64)%6);
        rows=1+((test*5+test/192)%4);
        total=rows*cols;
        w=cols*1921+test%7;
        h=rows*1081+test%11;
        rotation=90*((test+test/128)%4);
        framed=(test^(test/32))&1;
        VM vm;
        vm.Init(issue==0 ? disabled : normal);
        vm.Print();
        if (issue==21 || issue==22) {
            vm.Init(issue==21 ? disabled : normal);
            vm.Print();
        }
        vm.Reset();
        vm.Print();
    }
    return 0;
}
} // namespace monitors
