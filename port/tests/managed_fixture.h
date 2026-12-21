#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace managed {
using U=std::uint32_t;
static unsigned trial,index,splashId,loads;
static bool live[24],isFrame[24],quiet;
static bool png,shown,loaded;
static int width,height;

static void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"managed trial %u index %u\n",trial,index);std::abort(); }
}
static void Create(bool frame,unsigned id,int windowId,const wchar_t* title,int x,int y,
                   int w,int h,unsigned style,const wchar_t* name) {
    Check(id<24 && !live[id] && windowId==-1 && x==-1 && y==-1);
    Check(!std::wcscmp(title,frame?L"Frame\u03b1":L"Dialog\u03b2"));
    Check(!std::wcscmp(name,L"fixture"));
    live[id]=true;
    isFrame[id]=frame;
    if (!quiet) std::printf(" %c%u,%d,%d,%x",frame?'F':'D',id,w,h,style);
}
static void OnDelete(bool frame,unsigned id) {
    Check(live[id] && isFrame[id]==frame);
    live[id]=false;
    if (!quiet) std::printf("-%u",id);
}
static void Drop(unsigned);
static void Queue(unsigned id) {
    Check(live[id]);
    if (!quiet) std::printf("!%u",id);
    if ((id+trial)%3==0) Drop(id);
}

static void Png() { Check(!png);png=true;std::putchar('P'); }
static bool Load(const char* path,unsigned type) {
    Check(!shown && !loaded && png && type==15);
    std::printf("L[%s]",path);
    return loaded=(trial+loads++)%4!=0;
}
static bool Screen(int& left,int& top,int& right,int& bottom) {
    Check(loaded);
    std::putchar('R');
    left=13;
    top=27;
    right=int(trial*97%3600);
    bottom=(trial%3?-1:1)*int(trial*89%2300);
    return (trial+loads)%5!=0;
}
static void Scale(int w,int h,int depth) {
    Check(loaded);
    width=w;
    height=h;
    std::printf("S%d,%d,%d",w,h,depth);
}
static unsigned Show(int placement,int timeout,int id,int x,int y,int w,int h,unsigned flags) {
    Check(loaded && !shown && width==w && height==h);
    shown=true;
    std::printf("W%d,%d,%d,%d,%d,%d,%d,%x",placement,timeout,id,x,y,w,h,flags);
    return ++splashId;
}
static void ReleaseBitmap(unsigned id) {
    Check(loaded && (id==1 || id==2));
    if (id==1) loaded=false;
    std::printf("b%u",id);
}
static void Close(unsigned id) {
    Check(shown && id==splashId);
    shown=false;
    std::putchar('C');
}
static void Begin();
static void End();
static void Add(unsigned,bool,int,int);
static void Clear();
static void Open(const char*);
static void Hide();
static int Run(unsigned count) {
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        png=shown=loaded=false;
        loads=splashId=0;
        Begin();
        auto pairs=1+trial%11;
        for (index=0;index<2*pairs;++index)
            Add(index,index%2,500+int(index),int(trial)-30);
        for (index=0;index<2*pairs;++index) {
            if ((trial+index)%5==0) {
                Drop(index);
                // Dialog slots must be refilled before passing control to
                // the original shutdown. It assumes all dialogs are live.
                if (index%2==0 || (trial+index)%2) Add(index,index%2,72,34);
            }
        }
        Clear();
        for (index=0;index<2*pairs;++index) if (live[index]) Drop(index);
        Open("intro.png");
        Open("replacement.png");
        if (trial%3) Hide();
        Open("last.png");
        if (trial%5==0) Hide();
        End();
        Check(!shown && !loaded);
        std::putchar('\n');
    }
    return 0;
}
} // namespace managed
