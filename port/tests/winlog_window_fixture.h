#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace logui {
using U=std::uint32_t;
using List=std::vector<std::string>;
static unsigned trial,positions,sizes;
static bool flags[5],output,dialog;
static std::wstring filter;
static const char* args[]{"log","/EDIT"};
static void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"winlog window trial %u failed\n",trial);std::abort(); }
}
static void Wide(const wchar_t* s) {
    U hash=2166136261u;
    while (*s) hash=(hash^U(*s++))*16777619u;
    std::printf("[%x]",hash);
}
static void Widget(char kind,int id,const wchar_t* title,int x,int y,int w,int h,U style,const wchar_t* name) {
    std::printf("%c%d,%d,%d,%d,%d,%x",kind,id,x,y,w,h,style);
    Wide(title);
    Wide(name);
}
static void Sizer(bool group,int orientation) { std::printf("Z%d%d",int(group),orientation); }
static void Add(bool group,int id,int p,int flags,int border) {
    std::printf("A%d,%d,%d,%x,%d",int(group),id,p,flags,border);
}
static bool ReadBool(const std::string& key,bool fallback) {
    std::printf("r%s%d",key.c_str(),int(fallback));
    if (trial%4==0) return fallback;
    auto first=key.back();
    return ((trial>>unsigned(first%5))&1)!=0;
}
static int ReadInt(const std::string& key,int fallback) {
    std::printf("i%s%d",key.c_str(),fallback);
    return trial%3?int(trial*13)+key.back():fallback;
}
static std::string ReadString(const std::string& key,const std::string& fallback) {
    std::printf("s%s<%s>",key.c_str(),fallback.c_str());
    switch (trial%4) {
    case 0:return fallback;
    case 1:return "FOO";
    case 2:return "";
    default:return "A very LONG mixed CASE filter";
    }
}
static void WriteInt(const std::string& key,int n) { std::printf("j%s%d",key.c_str(),n); }
static void WriteBool(const std::string& key,bool b) { std::printf("q%s%d",key.c_str(),int(b)); }
static void WriteString(const std::string& key,const std::string& value) {
    std::printf("t%s<%s>",key.c_str(),value.c_str());
}
static bool Checked(int id) {
    Check(id>=900 && id<=904);
    std::printf("k%d",id);
    return flags[id-900];
}
static void SetChecked(int id,bool value) {
    Check(id>=900 && id<=904);
    flags[id-900]=value;
    std::printf("K%d,%d",id,int(value));
}
static void SetFilter(const wchar_t* s) { filter=s;std::putchar('f');Wide(s); }
static const wchar_t* GetFilter() { std::putchar('g');return filter.c_str(); }
static void Show(bool window,bool value) {
    (window?dialog:output)=value;
    std::printf("%c%d",window?'W':'w',int(value));
}
static void TextColor(U r,U g,U b) { std::printf("c%u,%u,%u",r,g,b); }
static void Append(const wchar_t* text) { std::putchar('a');Wide(text); }
static int Last() { std::putchar('l');return int(0x10002+trial*3111); }
static void Scroll(U message,U argument) { std::printf("S%x,%x",message,argument); }
static void Position(int& x,int& y) {
    ++positions;
    x=int(positions*12+trial);y=-x;
    std::putchar('P');
}
static void Size(int& w,int& h) {
    ++sizes;
    w=int(222+sizes+trial);h=w+76;
    std::putchar('H');
}
static void Event(unsigned);
static void SetSizer(bool enabled,bool deleteOld) {
    std::printf("Y%d%d",int(enabled),int(deleteOld));
    Event(1);
    Event(8);
    Event(9);
}
static void SetRect(int x,int y,int w,int h,int f) {
    std::printf("R%d,%d,%d,%d,%x",x,y,w,h,f);
    Event(6);
}
static void Setup();
static void Begin();
static void Message(int,const char*,const List&,unsigned);
static void Open();
static void End();

static int Run(unsigned count) {
    Setup();
    for (trial=0;trial<count;++trial) {
        std::printf("%u ",trial);
        output=(trial%3!=0);
        dialog=false;
        positions=sizes=0;
        Begin();
        Message(int(trial%4),"init\nstart",{"app"},0);
        Open();
        Event(9);
        Event(8);
        Message(0,"*DEBUG: render\n\nnew",{"app","thread"},1);
        Message(1,"foo \xc3\xa9\n",{"app","thread","logic"},2);
        Message(2,"Warning!\r\nNEXT\n",{"app"},1);
        Message(3,"",{},0);
        Message(5,"other category \xe2\x98\xba",{"odd","custom"},0);
        Event(0);
        Event(0);
        for (unsigned j=0;j<5;++j) flags[j]=bool(trial&(1u<<j));
        filter=trial%3?L"FoO":L"*dEbUg:";
        Event(1+trial%6);
        Event(7);
        Message(2,"after clear foo",{"odd","custom"},2);
        Event(0);
        Event(6);
        if (trial==0) {
            // The old count stays fixed when a drain evicts the same number
            // of records as arrive. The new rows appear on a filter refresh.
            for (int j=0;j<9999;++j) Message(1,"hidden",{},0);
            Event(0);
            flags[0]=true;
            Event(1);
            for (int j=0;j<3;++j) Message(0,"deferred",{},0);
            Event(0);
            Event(1);
        }
        Message(1,"pending",{},0);
        End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace logui
