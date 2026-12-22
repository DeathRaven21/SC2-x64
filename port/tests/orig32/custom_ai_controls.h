#pragma once
#include "custom_ai_menu.h"
#include "campaign_menu.h"
#include "ui_list_box.h"

namespace customaicontrols {
using namespace customaiowners;
using customaimenu::self;
using customaimenu::Byte;
static U __cdecl MissingFont() { return 0; }
struct Scene {
    script32::State vm;
    customaimenu::Menu menu;
    U scene[24]{},parent[40]{};
    Scene() {
        campaignmenu::wrapper=P(vm.wrapper);
        HookJump(0xac1100,reinterpret_cast<void*>(campaignmenu::State));
        HookJump(0xb279c0,reinterpret_cast<void*>(MissingFont));
        HookJump(0x42a660,reinterpret_cast<void*>(listbox::Measure));
        Field(self+0x10)=P(scene);
    }
    ~Scene() {
        Check(scene[2]==scene[3] && parent[10]==parent[11]);
        if (scene[2]) Call(0xbbc8a0,{},{scene[2]});
        if (parent[10]) Call(0xbbc8a0,{},{parent[10]});
    }
    U Create(U operation,const std::string& title,int left,int top,U group=0) {
        S text{};
        text.capacity=15;
        Set(P(&text),title);
        U v[7]{};
        std::memcpy(v,&text,sizeof v);
        if (operation==0xc38360)
            return Call(operation,{},{self,v[0],v[1],v[2],v[3],v[4],v[5],v[6],group,U(left),U(top)});
        return Call(operation,{},{self,v[0],v[1],v[2],v[3],v[4],v[5],v[6],U(left),U(top)});
    }
};
} // namespace customaicontrols