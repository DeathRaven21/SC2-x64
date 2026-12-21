#pragma once
#include "user_research.h"
#include "army_constant.h"
#include "blueprint.h"
#include "../researchpanel_fixture.h"

namespace researchpanel {
using bvser32::Word;
struct Original {
    struct Manager {
        U* vt;
        U slots[18]{};
        Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Emit)); }
        static void __thiscall Emit(Manager*,U* message) {
            Wire(reinterpret_cast<const char*>(message[0]),message[1]-message[0]);
        }
    } manager;
    clients::Host local{1,1,false};
    U send[2]{};
    local32::Driver driver{P(send),1};
    script32::State ui;
    researchui32::Army armies[2];
    researchui32::Database db;
    researchui32::View view{db,driver,armies};
    researchui32::Technology tech[3];
    explicit Original(const Plan& p):db(p.source) {
        Call(0x7f0970,{P(send),P(&manager)});
        U client=Call(0x5ddf70,{0,local.m},{P("player"),0,42,p.sender});
        U sources=Call(Word(Word(client)),{0,client});
        if (!p.sources) Call(0x402df0,{0,sources});
        if (p.sources==2) {
            U out[3]{};
            Call(0x404650,{0,0,0,0,p.sender+1,P(out)},{sources});
        }
        driver.memory[2]=local.m;
        driver.Set(p.beat,0,1);
        view.Focus(p.focus);
        view.pointers[1]=view.pointers[0];
        auto* army=armies[0].data;
        army[0]=p.army;
        for (U j=0;j<3;++j) {
            auto& item=tech[j];
            item.Bind(armies[0],p.tech+j,p.Flags(j),p.Count(j));
            auto* node=item.node;
            std::strcpy(reinterpret_cast<char*>(node+5),names[j]);
            node[9]=U(std::strlen(names[j]));
            node[10]=15;
            node[13]=p.Completed(j);
        }
        // Three consecutive ordered-map nodes with the middle entry as root.
        U nil=P(tech[1].head),root=P(tech[1].node);
        army[0x2a4/4]=nil;
        army[0x2a8/4]=3;
        for (U i:{0u,2u}) {
            tech[i].node[0]=tech[i].node[2]=nil;
            tech[i].node[1]=root;
            tech[1].head[i]=tech[1].node[i]=P(tech[i].node);
        }
        float points=float(p.points)+.75f;
        std::memcpy(army+0xa0/4,&points,4);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        Run(init);
        blueprint32::Get(P(ui.wrapper),reinterpret_cast<U*>(0x18f4594),"ResearchDefinitions");
        Word(0x18f458c)=1;
        Word(0x18f4700)=0;
        Call(0xbfaa30);
    }
    ~Original() {
        Word(0x18f458c)=0;
        blueprint32::Release(reinterpret_cast<U*>(0x18f4594));
    }
    bool Attempt(U index) {
        return (Call(0xc00e90,{0,P(tech[index].node+4)},{0})&255)!=0;
    }
    void Run(const char* script) {
        if (ui.Run(script,"@army")) {
            std::fprintf(stderr,"%s: %s\n",script,reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
            std::abort();
        }
    }
    void Read() {
        Run("read()");
        std::printf("%s ",blueprint32::Result(ui).c_str());
        Show(Word(0x18f4700));
        for (auto& item:tech) {
            auto* node=item.node;
            // Completed single-level entries have no BOOSTS table. The PC
            // tree skips its cost lookup in that branch.
            Show(!node[0x30/4] || &item==tech+1 ? Call(0xc00550,{0,0,0,0,P(node+4)}):0);
            Show(Call(0xc00a90,{},{P(node+4)})&255);
            Show(node[0x2c/4]);Show(node[0x30/4]);
            Show((node[0x40/4]-node[0x3c/4])/4);
            for (U i=node[0x3c/4];i!=node[0x40/4];i+=4) Show(Word(i));
        }
        U v=armies[0].Commands();
        Show((Word(v+4)-Word(v))/8);
        for (U i=Word(v);i!=Word(v+4);i+=8) {
            U c=Word(i);
            Show(Word(c+4));Show(Word(c+8));Show(Word(c+12));Show(Word(c+16));Show(Word(c+32));
        }
    }
};
} // namespace researchpanel
