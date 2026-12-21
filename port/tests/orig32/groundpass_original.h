#pragma once
#include "ground_decals.h"
#include "calendar.h"
#include "frustum.h"
#include "../groundpass_fixture.h"
#include <deque>

namespace groundpass {
using stats32::Vector;
struct Define { stats32::Text name,value; };
struct Pair { U first,second; };
struct Sheet { U* methods;U id; };
struct Mem { U* methods; Buffer data; };
static std::deque<Mem> buffers;
static U gpu[57],*graphicsDevice=gpu,mem[4],tex[7],shader;
static U heads[12],samplers[14],args[14][2];
static Vector<U> units[14];
static Sheet sheets[2]{{tex,1},{tex,2}};
static U __stdcall Millis() { return 12345; }
static int __cdecl Ignore(void*) { return 0; }
static U __thiscall Shaders(void*) { return P(&shader); }
static U __thiscall Width(U,U head) { Check(!head);return 1280; }
static U __thiscall Height(U,U head) { Check(!head);return 720; }
static U __thiscall Context(U) { return P(heads); }
static int __stdcall Compile(U lib,stats32::Text* file,stats32::Text* name,Vector<Define>* defs,
                             stats32::Text* state,U type,U a,U b) {
    Check(lib==P(&shader));
    for (auto* d=defs->begin;d!=defs->end;++d) {
        Text(d->name.c_str());Text(d->value.c_str());
    }
    return Program(file->c_str(),name->c_str(),state->c_str(),type,a,b);
}
static Pair* __thiscall Bind(U id,U lib,Pair* out,stats32::Text* name,stats32::Text* sampler) {
    Check(lib==P(&shader));
    auto s=Slot(id,name->c_str(),sampler->c_str());
    Check(s<14);
    auto* p=args[s];
    p[0]=Stage(s,0);p[1]=Stage(s,1);
    units[s]={0,p,p+Count(s),p+2};
    *out={P(units+s),P(samplers+s)};
    return out;
}
static void __stdcall Select(U lib,U id) { Check(lib==P(&shader));Event({30,id}); }
static void __stdcall Sampler(U stage,U* sample) { Event({31,stage,U(sample-samplers)}); }
static void __stdcall Projection(const void* matrix) { Bytes(matrix,64); }
static Pair* __thiscall Request(U,Pair* out,const char* name,U watcher,U fallback) {
    Check(!watcher && (fallback&255));
    auto id=Path(name);
    *out={P(sheets+id-1),0};
    return out;
}
static Pair* __thiscall Texture(Sheet* sheet,Pair* out) {
    Event({32,sheet->id});
    *out={P(sheet),0};
    return out;
}
static U __thiscall IsReady(Sheet* sheet) { return Ready(sheet->id); }
static void __thiscall TextureBind(Sheet* sheet,U stage) { Event({33,sheet->id,stage}); }
static void __thiscall Unbind(U,U stage) { Event({33,0,stage}); }
static Pair* __thiscall Target(U,Pair* out,U* c) {
    Check(c[1]==1280 && c[2]==720 && c[3]==2 && (c[4]&255)==1);
    static U next=0;
    Event({34,c[1],c[2],c[3]});
    *out={1+(next++%2),0};
    return out;
}
static Pair* __thiscall Format(U,Pair* out,U type) {
    Event({35,type});
    *out={type,0};
    return out;
}
static Pair* __thiscall Vertex(U,Pair* out,U* c) {
    Check(c[1]==1 && c[2]==1 && !(c[5]&255));
    buffers.push_back({mem,Buffer(2,c[3],c[4])});
    *out={P(&buffers.back()),0};
    return out;
}
static Pair* __thiscall Index(U,Pair* out,U* c) {
    Check((c[1]==1 || c[1]==2) && c[3]==1 && !(c[4]&255));
    buffers.push_back({mem,Buffer(1,c[2],c[1]*2)});
    *out={P(&buffers.back()),0};
    return out;
}
static void* __thiscall Lock(Mem* b,U p,U n,U f) { return b->data.Lock(p,n,f); }
static void __thiscall Unlock(Mem* b) { b->data.Unlock(); }
static void __thiscall Output(U,U* c) { Event({36,c[4],c[6],c[8],c[10],c[11]}); }
static void __thiscall Clear(U,U a,U b,U c,U color,U z,U mask) {
    Event({37,a&255,b&255,c&255,color,z,mask});
}
static U __thiscall Layout(U,Pair format) { Event({38,format.first});return 1; }
static void __thiscall Indices(U,Pair p) { Check(p.first); Event({39}); }
static void __thiscall Vertices(U,U stream,Pair p,U freq,U start) {
    Check(p.first);Event({40,stream,freq,start});
}
static void __thiscall Draw(U,U* c) { Event({41,c[1],c[2],c[3],c[4],c[5],c[6]}); }

static void Install() {
    Prepare();
    calendar32::Prepare();
    calendar32::fileTime=116444736000000000ULL+10000000;
    SetImport(0x10c55a8,reinterpret_cast<void*>(Millis));
    HookJump(0xefdfec,reinterpret_cast<void*>(Ignore));
    HookJump(0x460900,reinterpret_cast<void*>(Compile));
    HookJump(0x460f20,reinterpret_cast<void*>(Bind));
    HookJump(0x4612a0,reinterpret_cast<void*>(Select));
    HookJump(0x4613e0,reinterpret_cast<void*>(Sampler));
    HookJump(0x45fa00,reinterpret_cast<void*>(Projection));
    Call(0x10630c0);
    Word(0x18f3238)=P(&graphicsDevice);
    *reinterpret_cast<unsigned char*>(0x15268b6)=1;
    heads[11]=0x98;
    service[6]=Fn(Width);service[7]=Fn(Height);service[15]=Fn(Shaders);
    device[10]=device[11]=Fn(Request);
    tex[4]=Fn(IsReady);tex[5]=Fn(Texture);
    tex[2]=tex[6]=Fn(TextureBind);
    mem[2]=Fn(Lock);mem[3]=Fn(Unlock);
    gpu[2]=Fn(Context);gpu[11]=Fn(Target);gpu[14]=Fn(Format);
    gpu[15]=Fn(Vertex);gpu[16]=Fn(Index);
    gpu[40]=Fn(Output);gpu[42]=Fn(Clear);gpu[44]=Fn(Unbind);
    gpu[46]=Fn(Layout);gpu[47]=Fn(Vertices);gpu[48]=Fn(Indices);gpu[56]=Fn(Draw);
}
struct Original {
    const Sample& sample;
    geo32::Tree tree{40,12,10};
    geo32::Node node{{{-3,-1,-3},{3,1,3}},1,1,0,8,0,8};
    U pass[60]{};
    Original(const Sample& s):sample(s) {
        tree.root=&node;
        tree.vertices=s.vertices.data();
        tree.stride=sizeof(groundmesh::Vertex);
        tree.indices=s.indices.data();
        trees[1]=1;
        trees[2]=P(&tree);
        data[2]=P(s.vertices.data());
    }
    ~Original() {
        Call(0x9cf1c0);
        tree.root=nullptr;
        buffers.clear();
    }
    void Update(const std::vector<Decal>& items,std::vector<U>& removed,int tick) {
        std::vector<Info> added(items.size());
        for (U i=0;i<items.size();++i) {
            auto& item=items[i];
            auto& info=added[i];
            info.position=item.pos;info.size=sample.size;info.rotation=sample.rotation;
            info.order=item.order;info.expires=item.expires;info.id=item.id;
            info.type.capacity=15;
            info.textures[0].capacity=info.textures[1].capacity=15;
            if (item.mask&1) { info.textures[0].size=5; std::strcpy(info.textures[0].small,"D.DDS"); }
            if (item.mask&2) { info.textures[1].size=5; std::strcpy(info.textures[1].small,"N.dds"); }
        }
        if (!added.empty()) {
            auto* a=added.data();
            Vector<Info> input{0,a,a+added.size(),a+added.size()};
            Call(0x9cf3f0,{},{P(&input)});
        }
        if (!removed.empty()) {
            auto* p=removed.data();
            Vector<U> out{0,p,p+removed.size(),p+removed.size()};
            Call(0x9cff10,{},{P(&out)});
        }
        Call(0x9cffd0,{},{U(tick)});
    }
    U Project(gpg::Plane* planes,U* owner=nullptr) {
        struct Camera { U words[0x360/4]{};planes32::Frustum world; } camera;
        camera.world.planes.InsertRange(camera.world.planes.mStart,planes,planes+6);
        camera.world.Rebuild();
        camera.words[0x9c/4]=trial;
        Pair depth{3,0};
        return Call(0xa1a630,{0,P(&camera),0,0,P(owner?owner:pass)},{0,P(&depth)})&255;
    }
};
} // namespace groundpass
