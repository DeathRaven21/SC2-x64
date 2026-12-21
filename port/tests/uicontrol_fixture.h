#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace uicontrol {
using U=std::uint32_t;
struct Box { int l,t,r,b; };
static U Bits(float f) { U u; std::memcpy(&u,&f,4); return u; }

constexpr const char* names[]={"hud","g_resources","b_research",
    "label_energy_val","label_mass_rate","g_resources",""};
constexpr int n=sizeof(names)/sizeof(names[0]);

template<class Scene> int Run(int cases) {
    U rand=8675309;
    auto next=[&](int size) { rand=1664525u*rand+1013904223u; return int(rand>>8)%size; };
    for (int c=0;c<cases;++c) {
        Scene scene;
        int edges[14]{};
        for (int i=0;i<6;++i) {
            edges[i*2]=next(1201)-300;
            edges[i*2+1]=c<1024 ? ((c>>i)&1) : next(4)-1;
        }
        edges[12]=(c>>6)&1;
        edges[13]=(c>>7)&1;
        int x=next(301)-150,y=next(401)-200;
        Box view={x,y,x+next(2048)+128,y+next(1024)+64};
        for (int i=0;i<n;++i) {
            int l=next(1101)-200,t=next(801)-100;
            scene.Init(i,{l,t,l+next(481)-20,t+next(171)-10},edges);
            scene.Rotate(i,float(next(2880)-1440)*.25f);
            if (i) scene.Parent(i,i<4?0:i/2);
        }
        scene.Add(0,2);
        scene.Remove(0,6);
        if (c&16) scene.Parent(2,c%3==0?-1:1);
        scene.Arrange(1280+next(1281),720+next(721),(c&256)?&view:nullptr);
        std::printf("%d",c);
        auto show=[&](int id) {
            Box r=scene.Rect(id);
            int hits=0;
            for (int x:{r.l-1,r.l,r.l+1,(r.l+r.r)/2,r.r,r.r+1})
                for (int y:{r.t-1,r.t,(r.t+r.b)/2,r.b,r.b+1})
                    hits=hits*2+scene.Hit(id,x,y);
            std::printf(" %d,%d,%d,%d,%d",r.l,r.t,r.r,r.b,hits);
        };
        for (int i=0;i<n;++i) show(i);
        scene.Set(0,view,c&512);
        scene.Show(0,false,c&1);
        scene.Show(1,true,c&2);
        if (c&4) scene.Parent(3,1);
        if (c&8) scene.Show(0,true,false);
        for (int i=0;i<n;++i) {
            show(i);
            std::printf(",%d,%d,%08x,%d",scene.Visible(i),scene.Owner(i),scene.Rotation(i),scene.Find(names[i]));
            scene.Children(i);
        }
        std::printf(" %d,%d\n",scene.Find("G_resources"),scene.Find("label_mass_r"));
    }
    return 0;
}
} // namespace uicontrol
