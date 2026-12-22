#include "console.h"
#include "classic_locale.h"
#include "log_fixture.h"
#include "../luadoc_fixture.h"

static bool ScriptLine(int,int category,const std::string& text,const std::vector<std::string>& ctx,int prev) {
    luadoc::Emit(category,text,ctx,prev);
    return false;
}
namespace luadoc {
using namespace console32;
static U& W(U a) { return *At<U>(a); }
struct Original {
    Original() {
        SetupCommands();
        InitLog();
        L_open(0,"test");
        L_write(1,"ready");
        L_close(0);
        L_attach(0);
        for (U a:{0x10662d0,0x10664e0,0x10664f0,0x1066500,0x1066510,0x1066520,0x1066530,
                  0x1066540,0x1066560,0x10665c0,0x1066600,0x10668e0,0x107fdf0}) Call(a);
        Check(W(0x18ce0ec)==W(0x18ce0fc) && W(0x18ce0f0)==W(0x18ce0f4) &&
              W(0x18ce0f4)==W(0x18ce0f8) && W(0x18ce0ec)!=W(0x18ce0f0));
    }
    ~Original() {
        L_detach(0);
        Call(0x502170,{},{P("/fixture/hook/path")});
        Check(W(0x18ce194));
        for (U a:{0x109bf50,0x109bf20,0x109bf00,0x109bcd0}) Call(a);
        Check(!FindCommand("luadoc") && !W(0x18ce194) && !W(0x18ce198) && !W(0x18ce19c));
        FinishCommands();
    }
    void Defaults() {
        for (U a:{0x41a3e0,0x41a540,0x41f9b0,0x41fc40,0x420d30,0x4210b0,0x422a60,0x422c60,
                  0x46fe40,0x470060,0x470500,0x470620,0x470740,0x470840,0x4a19e0,0x4a1ae0,
                  0x4d1bd0,0x4d1cc0,0x4d1df0,0x4e7400,0x4e8740,0x4fbd60,0x4fdd90,0x4fe160,
                  0x4fea10,0x4fec30,0x4fed10,0x4fedf0,0x501b70,0x501c20,0x501cd0,0x501d80,
                  0x1066610,0x1066620,0x50e3e0}) Call(a);
        for (U a=0x1066650;a<0x10668a0;a+=16) Call(a);
        Call(0x1066b20);
        Call(0x1066b50);
        for (U a=0x1066b70;a<0x1066c50;a+=16) Call(a);
        for (U a=0x1068050;a<0x1068090;a+=16) Call(a);
        Call(0x106b300);
        for (U a=0x106b320;a<0x106b370;a+=16) Call(a);
        Call(0x106b870);
        for (U a=0x108dc00;a<0x108dcf0;a+=16) Call(a);
        auto* cmd=FindCommand("luadoc");
        Check(cmd && cmd->value==0x501ed0);
        std::printf("%s [%s]\n",cmd->name,cmd->help);
        ExecuteCommand("luadoc ignored");
        for (U addr:{0x1528288,0x1528298,0x15282d0,0x152933c}) W(addr)=0;
    }
    void Custom(const std::vector<Record>& records) {
        std::vector<std::array<U,5>> forms(records.size()+3);
        unsigned i=0;
        auto add=[&](const char* category,const char* name,const char* help) {
            Call(0x501420,{P(forms[i++].data()),0x1528284},{P(name),P(category),P(help)});
        };
        for (auto& r:records) add(r[0].c_str(),r[1].c_str(),r[2].c_str());
        add("<global>","abc",nullptr);
        add("<global>",nullptr,"xyz");
        add(nullptr,"name","help");
        ExecuteCommand("LUADOC");
        W(0x1528288)=0;
    }
    void Heap(const std::vector<Record>& records) {
        using Entry=std::array<Text,3>;
        static_assert(sizeof(Entry)==0x54);
        std::vector<Entry> values(records.size());
        unsigned i=0;
        for (auto& r:records) {
            U refs[]={P(r[0].c_str()),P(r[1].c_str()),P(r[2].c_str())};
            Call(0x50b7b0,{0,P(refs)},{P(&values[i++])});
        }
        auto* first=values.data();
        auto* last=first+values.size();
        if (first==last) return;
        Entry temp{},other{};
        Call(0x50c280,{0,P(first)},{P(&temp)});
        Call(0x50cb20,{0,P(last-1)},{P(&other)});
        Call(0x50c210,{P(&temp),0,0,0,P(&other)});
        for (unsigned j=0;j<3;++j) Check(std::strcmp(temp[j].c_str(),other[j].c_str())==0);
        Call(0x5013a0,{0,0,0,0,0,P(&temp)});
        Call(0x50c2d0,{0,0,0,0,0,P(&other)});
        stats32::Vector<Entry> inserted{};
        Call(0x50ade0,{0,P(&inserted)});
        for (const auto& r:values) {
            auto* where=(inserted.end-inserted.begin)%3 ? inserted.begin : inserted.end;
            Call(0x50b300,{},{P(&inserted),P(where),P(&r)});
        }
        for (auto* r=inserted.begin;r!=inserted.end;++r)
            Print({(*r)[0].c_str(),(*r)[1].c_str(),(*r)[2].c_str()});
        Call(0x50ada0,{0,0,0,0,P(&inserted)});
        Check(!inserted.begin && !inserted.end && !inserted.cap);
        Call(0x50bdc0,{},{P(first),P(last),0});
        for (const auto& r:values) Print({r[0].c_str(),r[1].c_str(),r[2].c_str()});
        Call(0x50bfa0,{P(first)},{P(last)});
    }
};
} // namespace luadoc

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return luadoc::Run<luadoc::Original>(argc>1 ? std::atoi(argv[1]) : 128);
}
