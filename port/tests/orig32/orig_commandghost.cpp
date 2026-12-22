#include "unit_types.h"
#include "user_command.h"
#include "unitmaterial.h"
#include "../commandghost_fixture.h"

namespace commandghost {
using bvser32::Word;
static U device[16]{},factory[12]{},*resources=factory,library;
static U rules[18]{},*game=rules,manager=0;
static U mesh[0x100/4]{},lod[0x40/4]{},set[0x38/4]{};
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
struct Instance {
    U table,removed,rest[16];
    static void __thiscall Delete(Instance* self,U flags) {
        Check(flags==1 && !self->removed++);
    }
};
static Instance actor;
static U created,createdTick,createdSecondary;
static float createdScale[3];
static U __stdcall Create(U renderer,U tick,U primary,U secondary,U bp,const float* scale,U animated,
                           unitmaterial::Material* m,U owner) {
    Check(renderer==P(&manager) && bp==P(mesh) && !(animated&255) && primary==0xff00ff00u);
    Material(m->file.c_str(),m->technique.c_str(),m->state.c_str(),m->mode,m->ordinal);
    for (auto* p=m->defines.begin;p!=m->defines.end;++p)
        std::printf(" %s=%s",p->key.c_str(),p->value.c_str());
    for (auto& s:m->samplers) std::printf(" [%s]",s.c_str());
    for (U i=0;i<8;++i) std::printf("%d",m->textures[i].sheet!=nullptr);
    Check(!created++);
    createdTick=tick;
    createdSecondary=secondary;
    std::memcpy(createdScale,scale,12);
    U handle[]{P(m),owner};
    Call(0x9d9af0,{P(handle)});
    return P(&actor);
}
static void __attribute__((regparm(1),stdcall)) Transform(Instance* self,const float* a,const float* b) {
    Check(self==&actor && !std::memcmp(a,b,28) && a[0]==1.f && !a[1] && !a[2] && !a[3]);
    Check(Word(P(self)+0x28)==0xd800d800u && Word(P(self)+0x2c)==~0u);
    if (created==1) {
        Actor(createdTick,createdScale,Word(P(self)+0x28),createdSecondary);
        ++created;
    }
    Position(a+4);
}
static U __thiscall GetCamera(U) { return 11; }
static U __cdecl Camera(const char* name) {
    Check(!std::strcmp(name,"WorldCamera"));
    static U camera[3]{0,0,P(reinterpret_cast<void*>(GetCamera))},*ptr=camera;
    return P(&ptr);
}
static void __cdecl Footprint(U,U batch,U color,U field,U camera) {
    Check(batch==3 && field==7 && camera==11);
    Tile(color);
}

struct Original {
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
        HookJump(0x461650,reinterpret_cast<void*>(Blend));
        HookJump(0x461740,reinterpret_cast<void*>(Alpha));
        HookJump(0x9e2b20,reinterpret_cast<void*>(Renderer));
        HookJump(0x9e1740,reinterpret_cast<void*>(Create));
        HookJump(0x9e0a90,reinterpret_cast<void*>(Transform));
        HookJump(0x9c13a0,reinterpret_cast<void*>(Camera));
        HookJump(0xa5de70,reinterpret_cast<void*>(Footprint));
        rules[17]=P(reinterpret_cast<void*>(Lookup));
        mesh[0x64/4]=P(lod);
        lod[0x2c/4]=P(set);
        set[0x24/4]=P(&material);
    }
    static void Finish() {}
    void Test() {
        Case p;
        U slot=P(reinterpret_cast<void*>(Instance::Delete));
        actor={P(&slot),0,{}};
        created=0;
        auto& text=material.text[2];
        std::strcpy(text.small,p.Normal());
        text.capacity=15;
        text.size=std::strlen(text.small);
        U bp[0x900/4]{},graph[0xfe4/4]{},view[0x500/4]{};
        bp[0]=0x135aef0;
        bp[0x440/4]=floats::Bits(p.scale);
        U field=7,inner[]{0,P(&field)},outer[16]{};
        outer[0x34/4]=P(inner);
        view[0x34/4]=P(outer);
        view[0x30/4]=P(&game);
        view[0x474/4]=p.tick;
        graph[0xf1c/4]=P(view);
        usercmd32::Database db{0};
        U constant[15]{42,~0u,0x3f800000};
        constant[7]=p.blueprint?P(bp):0;
        constant[14]=15;
        U command=db.Create(P(constant),false,1);
        Word(command+0x50)=p.type;
        Word(command+0x54)=2;
        Word(command+0x58)=0xf0000000;
        std::memcpy(reinterpret_cast<void*>(command+0x5c),p.target,12);
        U node[0x74/4]{};
        Call(0xa23b20,{P(node)});
        node[1]=p.live?command:0;
        std::memcpy(node+3,p.initial,12);
        node[6]=floats::Bits(p.weight);
        Call(0xa26e00,{},{P(graph),P(node)});
        Call(0xa26e00,{},{P(graph),P(node)});
        Call(0xa28b50,{},{P(graph),3,P(node)});
        std::memcpy(node+3,p.drag,12);
        for (U flags:{0x10001u,1u,0u}) {
            node[7]=flags;
            Call(0xa28b50,{},{P(graph),3,P(node)});
        }
        node[1]=0;
        Call(0xa28b50,{},{P(graph),3,P(node)});
        Call(0xa23ba0,{P(node+8)});
        Check(actor.removed==U(node[8]!=0));
    }
};
} // namespace commandghost
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return meshbind::Run<commandghost::Original>(argc,argv);
}
