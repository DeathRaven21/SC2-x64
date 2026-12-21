#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace wxinput {
static unsigned trial,nextHandle;
static std::wstring value;
static void Check(bool ok) {
    if (!ok) { std::fprintf(stderr,"wxinput %u\n",trial);std::abort(); }
}
static void Text(const wchar_t* p) { while (*p) std::printf("%04x",unsigned(*p++)); }
static void Widget(char kind,int id,const wchar_t* label,int x,int y,int w,int h,
                   unsigned style,const wchar_t* name) {
    std::printf("%c%u/%d/%d,%d,%d,%d/%x/",kind,++nextHandle,id,x,y,w,h,style);
    Text(name);
    std::putchar(':');
    Text(label);
}
static unsigned Sizer(int orientation) {
    std::printf(" S%u,%d",++nextHandle,orientation);
    return nextHandle;
}
static void Add(char kind,unsigned p,unsigned c,int proportion,int flags,int border) {
    std::printf(" %c%u,%u,%d,%x,%d ",kind,p,c,proportion,flags,border);
}
static void Minimum(unsigned id,int x,int y) { std::printf(" M%u,%d,%d ",id,x,y); }
static void Default(unsigned id) { std::printf(" D%u",id); }
static void Fit(unsigned id) { std::printf(" F%u",id); }
static void Assigned(unsigned id,bool old) { std::printf(" Z%u,%d",id,old); }
static int Modal() {
    int result=trial%4==0?5101:trial%4==1?-14:5100;
    std::printf(" R%d",result);
    return result;
}
static unsigned Transfers() { return trial%4==2?2:trial%4==3?1:0; }
static std::wstring Entered(unsigned input) {
    std::printf(" V%u",input);
    return value;
}
static void Close() { std::putchar('x'); }
static void Message(const char* s) { std::printf(" C[%s]",s); }
static void Command(const char*);
static bool Show(const char*,const char*,const char*,std::string&);
static int Run(unsigned count) {
    for (;trial<count;++trial) {
        nextHandle=0;
        switch (trial%7) {
        case 0:value=L"";break;
        case 1:value=L"%s 7 \u03a9 \u00e9";break;
        case 2:value=L"a \"quoted\" answer";break;
        case 3:value=L"\u65e5\u672c\u8a9e";break;
        default:value=std::wstring(trial%67,L'q')+std::to_wstring(trial);
        }
        if (trial%3==0) Command(trial%2?"wxinputbox":"WxInputBox 123");
        else {
            std::string initial=std::string(trial%42,'x')+"\xc3\xa9";
            std::string response="prior contents longer than sixteen";
            bool accepted=Show(trial%2?"":"\xce\xa9 input",initial.c_str(),
                               trial%5?"Prompt":"type your response \xc3\xa9 here",response);
            std::printf(" A%d[%s]",accepted,response.c_str());
        }
        Check(nextHandle==7);
        std::puts("");
    }
    return 0;
}
} // namespace wxinput
