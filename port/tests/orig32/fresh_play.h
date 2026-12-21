#pragma once
#include <type_traits>
#include "fresh_spawn.h"

namespace freshproduction {
template<class F,class Follow=std::nullptr_t> void Play(U sim,const Plan& d,F submit,Follow follow=nullptr) {
    U rules=Word(sim+0x8cc),army=Word(Word(sim+0x938));
    auto factory=Call(0x5b6f60,{0,rules},{0});
    auto product=Call(0x5b6f60,{0,rules},{1});
    Verify(factory && product);
    U map=Word(sim+0x8d0);
    Verify(Word(map+0x1c)-Word(map+0x18)==256*20);
    auto* samples=reinterpret_cast<const std::uint16_t*>(Word(Word(map)));
    Verify(samples[U(d.z)*(d.map.w+1)+U(d.x)]/128.f==d.GroundHeight());
    Verify((Word(map+0x1534)&255)==d.map.hasWater);
    if (d.map.hasWater) Verify(Word(map+0x1538)==mapcosts::Bits(d.map.elevation));
    Verify(*(reinterpret_cast<unsigned char*>(Word(map+0x1428))+U(d.z)*d.map.w+U(d.x))==1);
    spawn32::Creation data{};
    data.army=army;data.bp=factory;
    Verify(bool(*reinterpret_cast<const unsigned char*>(0x18ca50d))==bool(d.map.hasWater));
    data.pose[0]=1;data.pose[4]=d.x;data.pose[5]=d.spawnHeight;data.pose[6]=d.z;
    data.flag24=1;data.flag25=1;data.mode=d.layer;data.flag30=1;
    U builder=Call(0x87bd40,{0,0,0,0,P(&data)},{1});
    Verify(builder && Word(builder+0x85c));
    U rally=Call(0x657db0,{0,Word(builder+0x85c)},{0});
    Verify(rally);
    Show(Word(builder+0x198));Show(Word(rally+0x40));
    clients::Host local{1,1,false};
    U send[2]{},decode[7]{},out=0;
    Call(0x5ddf70,{0,local.m},{P("local"),0,42,0});
    Call(0x7f0970,{P(send),local.m});
    Call(0x7ee400,{P(decode),0,P(&out)},{sim,rules,attached});
    Call(0x4a4330,{local.m+4},{0,31,P(decode)});

    Call(0x7f09a0,{0,P(send)},{0});
    U queue=submit(P(send),sim,builder,factory,product,d);
    Verify(queue);
    U items=Word(army+0x2f4)+40;
    bool reached=false,queued=false;
    [[maybe_unused]] bool clicked=false;
    for (U i=1;i<=(d.supplied ? 4096u:std::is_same_v<Follow,std::nullptr_t>?160u:360u);++i) {
        Call(0x7f2190,{0,P(send)},{1});
        Call(0x5df390,{0,local.m},{i});
        Show(Word(sim+0x920));
        Show((Word(items+12)-Word(items+8))/4);
        Show(Word(queue+16)!=Word(queue+20));
        auto cash=Word(army+0x274)+56;
        Show(Word(cash));Show(Word(cash+4));
        Verify(Word(items+12)-Word(items+8)==4);
        U item=Word(Word(items+8))-8,q=Word(item+0x75c);
        Show(Word(item+0x198));Show(Word(item+0x18c)&255);Show(Word(item+0xdc));
        bool active=Word(q+16)!=Word(q+20);
        queued|=active;
        Show(active);
        for (U off:{0xb0,0xb4,0xb8,0xa0,0xa4,0xa8,0xac}) Show(Word(item+off));
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto word:digest) Show(word);
        ++Word(sim+0x918);
        if (Word(queue+16)==Word(queue+20) && !(Word(item+0x18c)&255) && Word(q+16)==Word(q+20)) {
            auto value=[](U address) {
                float f;std::memcpy(&f,reinterpret_cast<const void*>(address),4);return f;
            };
            if constexpr (!std::is_same_v<Follow,std::nullptr_t>) {
                if (!clicked) {
                    d.CheckArrival(queued,value(item+0xb0),value(item+0xb8),value(cash),value(cash+4));
                    follow(P(send),sim,item,product,d,i+1);
                    clicked=true;
                    queued=false;
                    continue;
                }
                follow.Check(queued,value(item+0xb0),value(item+0xb8));
            } else d.CheckArrival(queued,value(item+0xb0),value(item+0xb8),value(cash),value(cash+4));
            reached=true;
            break;
        }
    }
    Verify(reached);
    Call(0x7ee440,{},{P(decode)});
}

template<class F,class Follow=std::nullptr_t> void Test(const Plan& d,F submit,Follow follow=nullptr) {
    HookJump(0xefdd2e,reinterpret_cast<void*>(runtime32::TypeName));
    bind32::EntitiesSession catalog(d.records.c_str());
    if (d.supplied) ReadCatalog(catalog);
    catalog.Publish();
    std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
    World w{Sample(0)};
    RunGame(w,d,catalog.rules,P(reinterpret_cast<void*>(FileInfo)),true,[&](U sim,const Request&){ Play(sim,d,submit,follow); });
}
} // namespace freshproduction
