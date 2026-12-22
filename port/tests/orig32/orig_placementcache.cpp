#include "unit_types.h"
#include "user_queue.h"
#include "unitmaterial.h"
#include "../placementcache_fixture.h"

namespace commandghost {
using bvser32::Word;
static U device[16]{},factory[12]{},*resources=factory,library;
static U rules[18]{},*game=rules,manager=0;
static U mesh[0x100/4]{},lod[0x70/4]{},set[0x38/4]{};
static unitmaterial::Blueprint material;
static U __thiscall Resources(U) { return P(&resources); }
static U __thiscall Library(U) { return P(&library); }
static bool __stdcall Blend(U) { return false; }
static bool __stdcall Alpha(U,stats32::Text*) { return false; }
static unitmaterial::Ref* __thiscall Texture(U,unitmaterial::Ref* out,const char* path,U watcher,U fallback) {
    Check(!std::strcmp(path,Case{}.Normal()) && !watcher && (fallback&255));
    static unitmaterial::Sheet sheet{};
    *out={&sheet,0};
    return out;
}
static U __thiscall Lookup(U,const void*) { return Case{}.mesh?P(mesh):0; }
static U __cdecl Renderer() { return P(&manager); }
static U root,mode,thumb,requests,loads;
static bool ready;
static void TextAt(U address,const char* name) {
    auto& t=*reinterpret_cast<stats32::Text*>(address);
    std::strcpy(t.small,name);
    t.size=std::strlen(name);
    t.capacity=15;
}
static void __cdecl Snapshot(U* out,U cursor,U flags) {
    Check(cursor==Word(0x18ca63c)+0x50c && !flags);
    std::memset(out,0,0x60);
    out[0]=mode;out[2]=root;
}
static U __thiscall Pick(U self,U out,U,U) {
    std::memcpy(reinterpret_cast<void*>(out),reinterpret_cast<void*>(Word(self+4)),12);
    return out;
}
static U __thiscall FindUnit(U,U) { return thumb; }
static U* __cdecl Request(U* out,const char* path) {
    Check(!std::strcmp(path,"/model.scm") || !std::strcmp(path,"/lower.scm"));
    ++requests;
    out[0]=P(&ready);out[1]=0;
    return out;
}
static bool __attribute__((regparm(1))) Ready(const U* handle) {
    Check(*handle==P(&ready));
    return ready;
}
static U* __cdecl GetScm(U* out,const char* path,U watcher) {
    Check(!watcher && (!std::strcmp(path,"/model.scm") || !std::strcmp(path,"/lower.scm")));
    ++loads;
    out[0]=P(&ready);out[1]=0;
    return out;
}
static bool __cdecl PathBlocked(int,int,int,int,U) { return false; }
static bool __cdecl InvalidSite(U,const float* p,float* out,U) {
    out[0]=p[0];out[1]=0;out[2]=p[1];
    return false;
}
static bool graph;
static void __stdcall Acquire(U session,U* out,U create) {
    Check(session==Word(0x18ca63c) && !create);
    out[0]=graph;out[1]=0;
}
static U __thiscall Queue(U unit) { return Word(unit+4); }
static bool __thiscall State(U unit,int index) {
    Check(index==5);
    return Word(unit+4);
}
struct Instance {
    U table,removed,tick;
    float scale[3],point[3];
    U words[40];
    static void __thiscall Delete(Instance* self,U flags) {
        Check(flags==1 && !self->removed++);
    }
    void Show() const {
        Check(!removed);
        Actor(tick,scale,Word(P(this)+0x28),Word(P(this)+0x2c));
    }
};
static Instance actors[96];
static U count;
static U __stdcall Create(U renderer,U tick,U primary,U secondary,U bp,const float* scale,U animated,
                           unitmaterial::Material* m,U owner) {
    Check(renderer==P(&manager) && bp==P(mesh) && !(animated&255) && count<96);
    if (m) {
        Check(primary==0xd800d800u);
        Material(m->file.c_str(),m->technique.c_str(),m->state.c_str(),m->mode,m->ordinal);
        for (auto* p=m->defines.begin;p!=m->defines.end;++p)
            std::printf(" %s=%s",p->key.c_str(),p->value.c_str());
        for (auto& s:m->samplers) std::printf(" [%s]",s.c_str());
        for (U i=0;i<8;++i) std::printf("%d",m->textures[i].sheet!=nullptr);
        U handle[]{P(m),owner};
        Call(0x9d9af0,{P(handle)});
    } else Check(primary==0xff00ff00u && !owner);
    static U slot=P(reinterpret_cast<void*>(Instance::Delete));
    auto& a=actors[count++];
    a={};a.table=P(&slot);a.tick=tick;
    std::memcpy(a.scale,scale,12);
    Word(P(&a)+0x28)=primary;Word(P(&a)+0x2c)=secondary;
    return P(&a);
}
static void __attribute__((regparm(1),stdcall)) Transform(Instance* self,const float* a,const float* b) {
    Check(!std::memcmp(a,b,28) && a[0]==1.f && !a[1] && !a[2] && !a[3]);
    std::memcpy(self->point,a+4,12);
}

struct Original {
    PlacementPlan p;
    U view[0x550/4]{},cache[0x78/4]{},bp[2][0x900/4]{};
    U unit[0x280/4]{},slots[17]{},commands[3]{};
    usercmd32::Database db{0};
    usercmd32::Queue queue{P(unit)};
    static void Setup() {
        unit32::Register();
        Call(0x1069950);
        Call(0x1069ef0);
        Call(0xb661b0);
        device[14]=P(reinterpret_cast<void*>(Resources));
        device[15]=P(reinterpret_cast<void*>(Library));
        factory[11]=P(reinterpret_cast<void*>(Texture));
        Word(0x1937314)=1;
        Word(0x18f9760)=P(device);
        Word(0x18cebbc)=0x7fc00000;
        HookJump(0x461650,reinterpret_cast<void*>(Blend));
        HookJump(0x461740,reinterpret_cast<void*>(Alpha));
        HookJump(0x9e2b20,reinterpret_cast<void*>(Renderer));
        HookJump(0x9e1740,reinterpret_cast<void*>(Create));
        HookJump(0x9e0a90,reinterpret_cast<void*>(Transform));
        HookJump(0xa8c070,reinterpret_cast<void*>(Acquire));
        HookJump(0xa1f730,reinterpret_cast<void*>(Snapshot));
        HookJump(0x7a6c00,reinterpret_cast<void*>(Request));
        HookJump(0x4d8590,reinterpret_cast<void*>(Ready));
        HookJump(0x5d9300,reinterpret_cast<void*>(GetScm));
        HookJump(0x83b210,reinterpret_cast<void*>(PathBlocked));
        HookJump(0xab8720,reinterpret_cast<void*>(InvalidSite));
        rules[15]=P(reinterpret_cast<void*>(FindUnit));
        rules[17]=P(reinterpret_cast<void*>(Lookup));
        mesh[0x64/4]=P(lod);
        lod[0x2c/4]=P(set);
        set[0x24/4]=P(&material);
    }
    static void Finish() {}
    void Cursor(bool other,U i,bool append) {
        if (!p.mesh) return;
        view[0x474/4]=p.tick+i+(!append?10:0);
        if (append) Call(0xa537e0,{0,P(cache)},{P(bp[other])});
        else Call(0xa53930,{},{P(cache),i,P(bp[other])});
    }
    void Graph(bool open) {
        graph=open;
        Call(0xa53450,{0,0,P(cache)},{0});
    }
    void Clear() { Call(0xa54180,{},{P(cache)}); }
    void Step(U pass) {
        for (U i=0;i<3;++i) {
            U c=commands[i];
            Word(c+0x50)=p.Type(i,pass);
            Word(c+0x54)=2;
            Word(c+0x58)=0xf0000000;
            p.Point(reinterpret_cast<float*>(c+0x5c),i,pass);
        }
        view[0x474/4]=p.tick+20+pass;
        Call(0xa52660,{},{P(cache)});
    }
    void Trace() {
        U n=(cache[4]-cache[3])/8;
        Check(n==(cache[8]-cache[7])/4);
        std::printf(" [%u,%u,%u]",n,cache[12],(cache[20]>>8)&255);
        for (U i=0;i<n;++i) {
            std::printf(" %u",Word(cache[7]+4*i)==P(bp[1]));
            reinterpret_cast<Instance*>(Word(cache[3]+8*i))->Show();
        }
        for (U it=Word(cache[11]);it!=cache[11];Call(0xa56a60,{0,0,P(&it)})) {
            auto* a=reinterpret_cast<Instance*>(Word(it+16));
            a->Show();
            Stamp(Word(it+12),a->point,Word(P(a)+0x9c)&255);
        }
    }
    void Prepare() {
        for (U c:commands) Word(c+0x50)=2;
        U width=2+trial%3,height=2+trial%4;
        Word(P(bp)+0xdc)=width|(height<<8)|((trial%2?1u:2u)<<16);
        Word(P(bp)+0x78c)=floats::Bits(float(width));
        Word(P(bp)+0x790)=floats::Bits(float(height));
        Word(P(bp)+0x7ac)=trial%2?2:0;
        for (U j=0;j<2;++j)
            TextAt(P(bp[j])+0x6b4,j==trial%2?"Illuminate":"UEF");
        thumb=P(bp[1]);
        U data[2]{},bridge[16]{},terrain[0x1540/4]{};
        std::uint16_t samples[33*33]{};
        U field[]{P(samples),33,33};
        view[0x34/4]=P(bridge);
        bridge[0x34/4]=P(data);
        data[1]=P(terrain);
        terrain[0]=P(field);
        terrain[4]=terrain[5]=32;
        terrain[0x1534/4]=p.Water();
        terrain[0x1538/4]=0x40800000;
        view[0x530/4]=p.CheckSites()?0x100:0;
        auto* entries=view+0x108/4;
        entries[0]=entries[1]=entries[3]=P(entries+4);
        entries[2]=entries[0]+16*44;
        view[0x3d8/4]=floats::Bits(4.f);
        view[0x3dc/4]=floats::Bits(2.f);
        TextAt(entries[0]+16,"alt");
        Word(entries[0])=floats::Bits(.25f);
        TextAt(P(lod),"/model.scm");
        TextAt(P(lod)+56,p.Second()?"/lower.scm":"");
        mesh[0x68/4]=P(lod)+112;
        U vtable[8]{},camera[2]{P(vtable)};
        vtable[7]=P(reinterpret_cast<void*>(Pick));
        requests=loads=0;
        for (U step=0;step<7;++step) {
            ready=!p.Delay(step);
            mode=p.Mode(step);
            root=mode?P(bp):0;
            entries[1]=entries[0]+(p.Template(step)?44:0);
            float a[3],b[3],hover[3];
            p.Drag(step,a,b,hover);
            camera[1]=P(hover);
            std::memcpy(cache+14,a,12);
            std::memcpy(cache+17,b,12);
            view[0x474/4]=p.tick+40+step;
            Call(0xa515f0,{},{P(cache),P(camera)});
            std::printf(" m%u.%u.%u.%u.%u.%u.%u",cache[13],cache[20]&255,cache[21],
                        (cache[24]-cache[23])/8,(cache[28]-cache[27])/8,requests,loads);
            Trace();
            for (U j=cache[3];j!=cache[4];j+=8) {
                auto* instance=reinterpret_cast<const Instance*>(Word(j));
                Position(instance->point);
            }
        }
    }
    void Test() {
        auto& text=material.text[2];
        std::strcpy(text.small,p.Normal());
        text.capacity=15;
        text.size=std::strlen(text.small);
        count=0;
        for (U j=0;j<2;++j) {
            bp[j][0]=0x135aef0;
            bp[j][0x440/4]=floats::Bits(p.Scale(j));
        }
        slots[6]=P(reinterpret_cast<void*>(Queue));
        slots[16]=P(reinterpret_cast<void*>(State));
        unit[0]=unit[0x1c0/4]=P(slots);
        unit[1]=queue.Address();
        unit[0x1a8/4]=34;
        unit[0x1c4/4]=p.building;
        unit[0x260/4]=floats::Bits(p.progress);
        view[0x30/4]=P(&game);
        view[0x414/4]=db.Address();
        Word(0x18ca63c)=P(view);
        Call(0xa51360,{},{P(cache)});
        Check(cache[0]==P(view) && !cache[1] && !cache[13] && !cache[20] && !cache[21]);
        Words(cache+14,24);
        for (U i=0;i<3;++i) {
            U constant[15]{p.Key(i),~0u,0x3f800000};
            constant[7]=p.blueprint || i!=1?P(bp[i%2]):0;
            constant[14]=15;
            commands[i]=db.Create(P(constant),false,1);
        }
        U ids[]{0x1ffffffu,p.front,42};
        queue.Apply(ids,3);
        if (p.assigned) Call(0xaa7030,{0,0,0,0,0,commands[1]},{1,P(unit)});
        p.Script(*this);
        Call(0xa514d0,{},{P(cache)});
        for (U i=0;i<count;++i) Check(actors[i].removed==1);
        Word(0x18ca63c)=0;
    }
};
} // namespace commandghost
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return meshbind::Run<commandghost::Original>(argc,argv);
}
