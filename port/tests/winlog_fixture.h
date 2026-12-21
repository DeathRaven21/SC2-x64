#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <vector>

namespace winlog {
using U=std::uint32_t;
using List=std::vector<std::string>;
static unsigned posted,created;
static bool visible,exists;
static U hash;
static void Check(bool ok) { if (!ok) std::abort(); }
static void NewWindow() {
    Check(!exists);
    ++created;
    exists=true;
    visible=false;
    std::putchar('C');
}
static void DropWindow() { Check(exists);exists=false;std::putchar('D'); }
static void Display(bool on) { Check(exists);visible=on;std::putchar(on?'+':'-'); }
static void Posted(int type,int id) { Check(type==10000 && !id && exists);++posted; }
static void Mix(U v) { hash=(hash^v)*16777619u; }
static void Row(int kind,unsigned depth,int category,const std::string& text) {
    Mix(U(kind));Mix(depth);Mix(U(category));Mix(unsigned(text.size()));
    for (unsigned char ch:text) Mix(ch);
}
static void Records();
static void Begin();
static void Finish();
static void Create();
static void Destroy();
static void Execute(const char*);
static void Toggle();
static void Show(bool);
static void Message(int,const std::string&,const List&,int);
static void Context();
static unsigned Drain();
static std::wstring Format(unsigned);
static void Batch(unsigned n,int category) {
    for (unsigned i=0;i<n;++i) Message(category,std::to_string(i),{},0);
}
static void Consume() {
    hash=2166136261u;
    auto count=Drain();
    std::printf(" [%u,%08x,%u,%u]",count,hash,posted,created);
}
static int Run(unsigned n) {
    Begin();
    Records();
    std::printf("%x\n",hash);
    Execute("WIN_ShowLogDialog");
    Check(!exists);
    Context();
    Consume();
    for (unsigned i=0;i<n;++i) {
        if (exists && i%19==7) Destroy();
        if (i%23==3) Create();
        if (i%7==0) Execute("WIN_ToggleLogDialog");
        if (i%9==1) Toggle();
        if (i%13==3) Show(i%2);
        if (i%11==4) Execute("WIN_ShowLogDialog true");
        if (i%11==5) Execute("WIN_ShowLogDialog TRUE");
        if (i%11==7) Execute("WIN_ShowLogDialog false");
        if (i%11==8) Execute("WIN_ShowLogDialog trueX");
        auto wide=Format(i);
        Check(!wide.empty());
        for (auto c:wide) std::printf("%04x",unsigned(c));
        List scopes;
        for (unsigned j=0;j<i%6;++j)
            scopes.push_back(std::string(1+j*7,char(65+j)));
        Message(int(i%6)-1,i%5?"test\nmessage "+std::to_string(i):"",scopes,int(i%8)-1);
        if (i%5==2) Message(3,"repeat",scopes,0);
        if (i%7==1) Consume();
        std::putchar('\n');
    }
    Consume();
    if (exists) Destroy();
    Batch(10001,0);Consume();
    Batch(7,1);Consume();
    Batch(10000,2);Consume();
    Batch(1,3);Consume();
    Batch(10200,4);Consume();
    Context();
    Finish();
    std::putchar('\n');
    return 0;
}
} // namespace winlog
