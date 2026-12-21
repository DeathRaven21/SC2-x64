#pragma once
#include "scr_source_fixture.h"
#include <array>
#include <memory>

namespace scrframe {
using scrtabs::U;
using scrtabs::Check;
using scrtabs::Narrow;
using Strings=std::vector<std::string>;
static unsigned trial;
static bool pauseActive;
static const wchar_t* findText=L"";
static const wchar_t* selection=L"";
static bool HasFile() { return (trial&1)!=0; }
static int ReadInt(const std::string& key,int fallback) {
    std::printf(" i%s=%d",key.c_str(),fallback);
    return trial%3?int(17*key.size()+trial%113):fallback;
}
static void WriteInt(const std::string& key,int n) {
    std::printf(" w%s=%d",key.c_str(),n);
}
static Strings ReadList(const std::string& key) {
    std::printf(" l%s",key.c_str());
    if (key=="Options.Debug.Breakpoints") return {"enabled:1:first.lua","disabled:4:other.lua"};
    Check(key=="Options.Debug.Files");
    switch (trial%4) {
    case 0: return {};
    case 1: return {"first.lua","other.lua"};
    case 2: return {"first.lua","missing","first.lua","cannot-open","other.lua"};
    default: return {"directory/long_name_source.lua","other.lua","missing"};
    }
}
static void WriteList(const std::string& key,const Strings& list) {
    std::printf(" W%s",key.c_str());
    for (auto& item:list) std::printf("(%s)",item.c_str());
}
static void Save() { Check(HasFile());std::putchar('$'); }
static void Widget(char kind,int id,const wchar_t* title,int x,int y,int w,int h,U style,const wchar_t* name) {
    std::printf(" %c%d=%s,%d,%d,%d,%d,%x,%s",kind,id,Narrow(title).c_str(),x,y,w,h,style,Narrow(name).c_str());
}
static void Menu(const wchar_t* s) { std::printf(" m%s",Narrow(s).c_str()); }
static void Item(int id,const wchar_t* label,const wchar_t* help) {
    std::printf(" I%d,%s,%s",id,Narrow(label).c_str(),Narrow(help).c_str());
}
static void Toolbar(int id,U style,const wchar_t* name) { std::printf(" t%d,%x,%s",id,style,Narrow(name).c_str()); }
static void Bitmap(const wchar_t* path,int type) { std::printf(" b%s,%d",Narrow(path).c_str(),type); }
static void Splitter(int id,const wchar_t* name,int minimum) {
    std::printf(" S%d,%s,%d",id,Narrow(name).c_str(),minimum);
}
static void Directory(const wchar_t* root,const wchar_t* mask,int idx) {
    std::printf(" D%s,%s,%d",Narrow(root).c_str(),Narrow(mask).c_str(),idx);
}
static void Page(int id,const wchar_t* name,bool select,int image) {
    std::printf(" P%d,%s,%d,%d",id,Narrow(name).c_str(),int(select),image);
}
static void Column(int column,const wchar_t* label,int alignment,int width) {
    std::printf(" c%d,%s,%d,%d",column,Narrow(label).c_str(),alignment,width);
}
static void Tree(int id,U style,const wchar_t* name) {
    std::printf(" T%d,%x,%s",id,style,Narrow(name).c_str());
}
static void Rect(int x,int y,int w,int h,int flags) { std::printf(" R%d,%d,%d,%d,%d",x,y,w,h,flags); }
static void Client(int& w,int& h) { w=int(trial%389)+401;h=int(trial%137)+547; }
static void Split(int id,int n) { std::printf(" s%d:%d",id,n); }
static void Accelerator(int mod,int key,int cmd) { std::printf(" a%d:%d:%d",mod,key,cmd); }
static int Width(int page,int column) { return page+10*column+int(trial%7); }
static int query;
static void Position(int& x,int& y) { x=++query+int(trial);y=++query-int(trial); }
static void Size(int& w,int& h) { w=++query+400;h=++query+500; }
static int Modal() { std::putchar('?');return trial&1?5100:5101; }
static int Line() { return int(trial%8); }
static void StackCell(int row,int column,const wchar_t* text,int image) {
    std::printf(" r%d:%d:%s,%d",row,column,Narrow(text).c_str(),image);
}
static void TreeDelete(U id) { std::printf(" d%u",id); }
static bool Keep(const wchar_t* label) {
    auto name=Narrow(label);
    return name=="TestGlobal" || name=="TestLocal" || name=="ItemCount";
}
static void ShowValue(int column,const wchar_t* text) {
    std::printf(" %d:%s",column,Narrow(text).c_str());
}
static std::string Script() {
    return "TestGlobal="+std::to_string(trial)+"\nlocal function leaf(ItemCount)\n"
           "local TestLocal='item'..ItemCount\nTrace()\nend\nleaf(TestGlobal)";
}
static std::string PausedFile(unsigned mode) {
    return mode==0?"missing":mode==1?"CaseMismatch.lua":"first.lua";
}
static int PausedLine(unsigned mode) { return mode==2?340:1; }
static unsigned mode;
static void Start();
static void Stop();
static void Begin();
static void End();
static bool Open(const std::string& path);
static void Geometry();
static void Command(int id);
static void Activate();
static void TraceScript();
static void Frame(int level);
static void Inspect();
static void Dispatch();
static void Wait() {
    Dispatch();
    Inspect();
    if (mode<3) return;
    Frame(1);
    Frame(2);
    Frame(99);
    Command(trial%2?301:302);
    Inspect();
}
static int Run(unsigned count) {
    Start();
    for (trial=0;trial<count;++trial) {
        query=0;
        mode=trial%7;
        Begin();
        Geometry();
        Check(!Open("missing"));
        Check(Open("first.lua"));
        Check(Open("other.lua"));
        Check(Open("first.lua"));
        for (int id:{1003,1004}) Command(id);
        findText=L"needle";
        for (int id:{1002,1003,1004,201,103,304,303}) Command(id);
        findText=L"";
        Command(1002);
        Command(1003);
        selection=L"directory/long_name_source.lua";
        Activate();
        Command(101);
        selection=L"cannot-open";
        Activate();
        TraceScript();
        Command(305);
        if (trial%3) {
            Command(102);
            Command(101);
        }
        End();
        std::putchar('\n');
    }
    Stop();
    return 0;
}
} // namespace scrframe
