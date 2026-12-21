#pragma once
#include "ai_occupancy.h"
#include "classic_locale.h"
#include "entity_category.h"
#include "../cmddestination_fixture.h"

namespace destination {
struct Original {
    struct Rules {
        U vt=P(methods),methods[51]{};
        category32::Category ferry{},staging{},rebuilder{},empty{};
        bool rebuilding=false;
        static category32::Category* __thiscall Lookup(Rules* self,const char* name) {
            if (!std::strcmp(name,"REBUILDER")) return self->rebuilding?&self->rebuilder:&self->empty;
            if (!std::strcmp(name,"MOBILE")) return &self->ferry;
            if (!std::strcmp(name,"BENIGN")) return self->rebuilding?&self->staging:&self->empty;
            if (!std::strcmp(name,"SHIELD") || !std::strcmp(name,"DIRECTFIRE")) return &self->empty;
            if (!std::strcmp(name,"FERRYBEACON")) return &self->ferry;
            Check(!std::strcmp(name,"PODSTAGINGPLATFORM"));
            return &self->staging;
        }
        Rules() {
            methods[50]=P(reinterpret_cast<void*>(Lookup));
            empty.Init(); rebuilder.Init(); rebuilder.Add(0);
            ferry.Init(); ferry.Add(1);
            staging.Init(); staging.Add(2);
        }
        ~Rules() { empty.Reset(); rebuilder.Reset(); ferry.Reset(); staging.Reset(); }
    } rules;
    U army[0x198/4]{},methods[48]{},collision[19]{};
    buildcheck::World world;
    U sim[0x940/4]{},agent[0xd8/4]{};
    buildcheck::Blueprint bp[4];
    unit32::Unit units[actors];
    U grid=world.Obj()+0x50160,owner=units[0].Obj();
    Original() {
        Call(0xb5a790,{grid,dim},{dim});
        for (U i=1;i<4;++i) bp[i].data[0x5c/4]=i;
        sim[0x8cc/4]=P(&rules);
        world.pointers[0]=P(&world.land);
        world.holders[0]=P(world.pointers);
        world.land.pad=world.water.pad=dim*dim;
        for (auto& u:units) {
            u.words[0x1ac/4]=P(sim);
            world.Add(u,bp[0]);
        }
    }
    ~Original() {
        for (auto& u:units) world.grid.Remove(u.Entity());
        Call(0xb5a800,{0,grid});
    }
    void Fill(Rect2i r,bool value) { Call(0x83bf90,{0,P(&r),0,0,0,grid},{U(value)}); }
    void Begin(const Data& d) {
        world.Begin(sim,bp[0],d);
        std::memcpy(world.terrain.map+2,&d.allowed,16);
        std::memcpy(bp[0].data+0xec/4,&d.alternate,16);
        *reinterpret_cast<B*>(bp[0].Obj()+0x2d6)=d.fly;
        Fill({0,0,dim,dim},false);
        Fill(d.held,true);
        Fill(d.busy,true);
        agent[0xac/4]=d.agent==1 ? world.holders[4]:0;
        units[0].words[0x768/4]=d.agent ? P(agent):0;
        std::memcpy(units[0].words+0x8b4/4,&d.held,16);
        *reinterpret_cast<B*>(owner+0x18f)=d.alt;
        for (U j=0;j<actors;++j) {
            auto& u=units[j];
            auto& a=d.actor[j];
            u.words[0x19c/4]=bp[j ? a.ordinal:0].Obj();
            world.Update(u,a.p);
            u.words[0x154/4]=a.layer;
            Vector3 previous=a.moving ? Vector3{}:a.p;
            std::memcpy(u.words+0xcc/4,&previous,12);
            u.words[0xd8/4]=Bits(1);
            *reinterpret_cast<B*>(u.Obj()+0x18d)=a.dead;
            *reinterpret_cast<B*>(u.Obj()+0x18c)=a.built;
            u.words[0x864/4]=a.transport ? P(agent):0;
            u.words[0x318/4]=(a.attached<<14)|((!j && d.loading)<<8);
            u.words[0x774/4]=a.linked ? owner+4:0;
        }
        world.Sync();
        army[0]=P(methods);
        methods[47]=0x80b870;
        army[0x194/4]=d.full;
        units[0].words[0x1b0/4]=P(army);
        std::memcpy(bp[d.actor[1].ordinal].data+0xdc/4,&d.carrier,16);
        Vector3 zero{};
        if (d.shape==1) Call(0x531320,{P(&d.hull),0,0,0,P(collision),P(&zero)});
        else if (d.shape==2) {
            gpg::Sphere sphere{d.hull.center,d.hull.extent.x};
            Call(0x531110,{0,P(&sphere),P(&zero)},{P(collision)});
        }
        units[1].words[0x1dc/4]=d.shape ? P(collision):0;
        if (d.shape) Call(bvser32::Word(*collision),{0,P(collision)},{units[1].Obj()+0x254});
    }
    void EscortArea() {
        using bvser32::Word;
        U raw[0xb8/4]{},task=P(raw);
        Word(task+0x1c)=owner;Word(task+0x20)=P(sim);
        Call(0x630860,{task+0x74,0,0,0,units[1].Obj()});
        for (int j=0;j<2;++j) {
            Vector3 q{};
            Call(0x6db5d0,{},{task,P(&q)});
            Point(q);
        }
        Rect2i r{};
        std::memcpy(&r,&Word(owner+0x8b4),16);
        destination::Word(r.x0);destination::Word(r.y0);destination::Word(r.x1);destination::Word(r.y1);
        destination::Word(Any(r));
        Call(0x79ef40,{owner});
        Call(0x630860,{task+0x74,0,0,0,0});
    }
    void GuardArea(U i,const Data& d) {
        using bvser32::Word;
        U queue[11]{},slots[6]{},cmd[3][0x180/4]{},raw[0x9c/4]{};
        U task=P(raw);
        Word(owner+0x75c)=P(queue);
        queue[4]=P(slots);queue[5]=P(slots+6);
        Vector3 points[]={{5.25f,2,8.5f},{9.5f,3,11.25f},d.actor[1].p};
        for (U j=0;j<3;++j) {
            U c=P(cmd[j]);
            Word(c+0x98)=i%9==0 || j==i%4 ? 2:17;
            Word(c+0x124)=Word(c+0x9c)=2;
            std::memcpy(cmd[j]+0x130/4,points+j,12);
            std::memcpy(cmd[j]+0xa4/4,points+j,12);
            slots[2*j]=c+4;
        }
        Word(task+0x1c)=owner;Word(task+0x20)=P(sim);
        for (int j=0;j<2;++j) {
            Vector3 q{};
            Call(0x6e1c90,{0,task},{P(&q)});
            Point(q);
        }
        Rect2i r{};
        std::memcpy(&r,&Word(owner+0x8b4),16);
        destination::Word(r.x0);destination::Word(r.y0);destination::Word(r.x1);destination::Word(r.y1);
        destination::Word(Any(r));
        rules.rebuilding=i%2;
        bp[0].data[0x260/4]=Bits(float(2+i%14));
        Word(owner+0x738)=64;
        for (U j=1;j<actors;++j) {
            auto v=units[j].Obj();
            Word(v+0x1b0)=P(army);Word(v+0x774)=0;
            Word(v+0x94)=Bits((i+j)%3?3.f:8.f);Word(v+0x98)=Bits(8);
        }
        std::memcpy(raw+0x80/4,&d.actor[1].p,12);
        auto result=Call(0x6e2d10,{},{task});
        destination::Word(result?(result-owner)/sizeof(unit32::Unit):0);
        Call(0x79ef40,{owner});
        Word(owner+0x75c)=0;
    }
    bool BoardAt(Pos& p,bool hull) {
        return Call(hull ? 0x702e70:0x702970,{},{owner,units[1].Obj(),P(&p)})&255;
    }
    bool Area(Rect2i r) { return Call(0x79f000,{},{owner,P(&r)})&255; }
    bool Any(Rect2i r) { return Call(0x83bfb0,{0,P(&r)},{grid})&255; }
    bool Clear(Pos p,U ignore) {
        return Call(0x83ce80,{0,P(&p)},{world.Obj(),owner,ignore ? units[1].Obj():0})&255;
    }
    static U __thiscall Close(void*,U) { return 1; }
    static U __thiscall Select(void*,U) { return 0; }
    static U __thiscall Set(void*,const U* goal,U flag) {
        Check(!flag);Word(goal[0]);Word(goal[1]);Word(goal[8]);return 1;
    }
    void Attack(U i,const Data& d) {
        for (auto p:{d.point,Vector3{0,0,0},Vector3{7,0,8}})
            Word(Call(0x701060,{0,0,0,0,0,owner},{P(&p)})&255);
        U v[26]{},a=P(v),nv[5]{},nav=P(nv),task[0x84/4]{};
        v[16]=P(reinterpret_cast<void*>(Select));v[25]=P(reinterpret_cast<void*>(Close));
        nv[4]=P(reinterpret_cast<void*>(Set));
        task[0x1c/4]=owner;task[0x80/4]=0x100;task[0x24/4]=3;
        task[0x54/4]=2;task[0x6c/4]=~0u;std::memcpy(task+0x60/4,&d.point,12);
        units[0].words[0x848/4]=P(&a);units[0].words[0x858/4]=P(&nav);
        bp[0].data[0x260/4]=Bits(float(2+i%14));
        Word(Call(0x6bcd40,{0,P(task)}));
        units[0].words[0x848/4]=units[0].words[0x858/4]=0;
    }
    bool Adjust(Vector3& q,const Data& d) {
        return Call(0x701f40,{},{owner,P(&q),P(&d.excluded),d.full,U(d.step)})&255;
    }
};
} // namespace destination
