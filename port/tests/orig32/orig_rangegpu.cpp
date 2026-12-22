#include "range_renderer.h"
#include "shader_library.h"
#include "../rangegpu_fixture.h"

namespace rangegpu {
using range32::Word;
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
struct Ref { U token,control; };
struct Control { U table,strong,weak,id; };
static U services[24],slots[17],*renderer=slots,lookup[7],*resources=lookup;
static U sheetTable[9],*sheet=sheetTable,streamTable[4],*stream=streamTable;
static U bufferTable[4],buffers[34][2],owners[3],layout;
static U stages[4],preset[4];
static Control refs[9];
static sh32::Node sentinel,node;

static U __thiscall GetLibrary(U) { return P(&sh32::library); }
static U __thiscall Width(U,U head) { Check(head==data.head);return data.width; }
static U __thiscall Height(U,U head) { Check(head==data.head);return data.height; }
static U __thiscall Resources(U) { return P(&resources); }
static Ref* __thiscall Format(U,Ref* out,U id) {
    Check(id==16);
    *out={P(&layout),0};
    return out;
}
static Ref* __thiscall Vertex(U,Ref* out,U* info) {
    U i=data.Buffer(info[1],info[2],info[3],info[4],info[5]);
    Check(i<33);
    *out={P(buffers[i]),0};
    return out;
}
static Ref* __thiscall Index(U,Ref* out,U* info) {
    U i=data.Buffer(info[1],info[3],info[2],0,info[4]);
    Check(i==33);
    *out={P(buffers[i]),0};
    return out;
}
static void* __thiscall Lock(U* self,U offset,U count,U flags) {
    return data.Lock(self[1],offset,count,flags);
}
static void __thiscall Unlock(U* self) { data.Unlock(self[1]); }
static U __thiscall GetFormat(U,U type) { Check(type==3);return data.missing?0:P(&layout); }
static U __thiscall Create(U,U mode,U n,U format) {
    Check(!mode && n==4 && format==P(&layout));
    return P(&sheet);
}
static U __thiscall Count(U) { return 4; }
static void __thiscall Free(U) { Release(); }
static U __thiscall GetStream(U,U i) { Check(!i);return P(&stream); }
static void* __thiscall StreamLock(U,U first,U count,U overwrite,U discard) {
    return data.Lock(2,first,count,2*(overwrite&255)+(discard&255));
}
static void __thiscall StreamUnlock(U) { data.Unlock(2); }
static void __thiscall Submit(U,U* v,U* args) {
    Check(v[0]==P(&sheet));
    Draw(v[2],v[3],v[1],*args);
}
static void __thiscall Dispose(Control* c) { Tombstone(c->id); }
static void __thiscall Destroy(Control* c) { Check(!c->strong && !c->weak); }
static Ref Owner(U i) {
    refs[i]={P(owners),1,1,i};
    return {P(&refs[i].id),P(refs+i)};
}
static Ref* __thiscall Allocate(U,Ref* out,U* info) {
    *out=Owner(data.Allocate(info[1],info[2],info[3],info[4]));
    return out;
}
static int __stdcall Compile(U lib,sh32::Text* path,sh32::Text* name,
                              sh32::Vector<sh32::Define>* defs,sh32::Text* state,U flags,U opt,U global) {
    Check(lib==P(&sh32::library));
    std::printf("Program %s %s %s %u %u %u",path->c_str(),name->c_str(),state->c_str(),flags,opt,global);
    for (auto p=defs->begin;p!=defs->end;++p) std::printf(" %s=%s",p->key.c_str(),p->value.c_str());
    std::puts("");
    return data.Token(name->c_str());
}
static U* __thiscall Binding(U id,U lib,U* out,sh32::Text* name,sh32::Text* sampler) {
    Check(lib==P(&sh32::library));
    std::printf("Bind %u %s %s\n",id,name->c_str(),sampler->c_str());
    out[0]=P(stages);
    out[1]=0;
    return out;
}
static void __stdcall Select(U lib,U id) { Check(lib==P(&sh32::library));Apply(id); }
static void __stdcall SetState(U* p) { Check(*p==P(preset));State(); }
static void Install() {
    range32::Prepare();
    HookJump(0xf05a6b,(void*)&_stricmp);
    HookJump(0x460900,(void*)Compile);
    HookJump(0x460f20,(void*)Binding);
    HookJump(0x4612a0,(void*)Select);
    HookJump(0x461550,(void*)SetState);
    Word(0x1937314)=1;
    Word(0x18f9760)=P(services);
    Word(0x18f3238)=P(&renderer);
    services[6]=Fn(Width); services[7]=Fn(Height);
    services[14]=Fn(Resources); services[15]=Fn(GetLibrary); services[20]=Fn(Submit);
    slots[11]=Fn(Allocate); slots[14]=Fn(Format); slots[15]=Fn(Vertex); slots[16]=Fn(Index);
    lookup[5]=Fn(GetFormat); lookup[6]=Fn(Create);
    sheetTable[1]=Fn(Free); sheetTable[5]=Fn(Count); sheetTable[8]=Fn(GetStream);
    streamTable[2]=Fn(StreamLock); streamTable[3]=Fn(StreamUnlock);
    bufferTable[2]=Fn(Lock); bufferTable[3]=Fn(Unlock);
    for (U i=0;i<34;++i) {
        buffers[i][0]=P(bufferTable);
        buffers[i][1]=i==0?0:i==33?1:3;
    }
    owners[1]=Fn(Dispose);owners[2]=Fn(Destroy);
    sh32::library.renderStates={0,P(&sentinel),1};
    sentinel.left=sentinel.parent=sentinel.right=P(&node);
    sentinel.nil=1;
    node.left=node.parent=node.right=P(&sentinel);
    stats32::Init(node.key,"Present");
    node.data=P(preset);
}

struct Original : range32::Renderer {
    void Range() {
        Word(address+0x44)=23;
        Call(0x9f0690,{},{address});
        for (U i=0;i<32;++i) Check(Word(address+0x48+i*8)==P(buffers[i+1]));
        Check(Word(address+0x2c)==P(&layout) && Word(address+0x34)==P(buffers[0]) &&
              Word(address+0x3c)==P(buffers[33]) && Word(address+0x16c)==P(stages));
        U quad=address+0x158;
        std::printf("Range %u %u %u %d %d %d %d\n",Word(address+36),Word(address+32),
                    Word(address+68),int(Word(quad+8)),int(Word(quad+12)),int(Word(quad+16)),
                    int(Word(quad+4)));
        Check(bool(Word(quad))!=data.missing);
        if (Word(quad)) {
            Call(0x9fddf0,{quad});
            for (auto* name:{"Absent","Present"}) {
                sh32::Temp state(name);
                Call(0x9fdd20,{0,0,0,0,0,state.Get()},{quad});
            }
        }
        if (data.flags&64) {
            Call((data.flags&128)?0x9fd9c0:0x9fdd00,{0,0,0,0,quad});
            Check(!Word(quad));
        }
    }
    void Bloom() {
        U post[0x398/4]{};
        U p=P(post);
        Check(Call(0x9fdf10,{0,p})==p);
        Call(0x9f7b70,{0,data.head},{p});
        std::printf("Post %u %u %u %u %u %d\n",post[8],post[9],post[10],post[11],post[12],
                    int(Word(p+0x68)));
        U palette[96];
        std::memcpy(palette,post+0x218/4,sizeof palette);
        Print(palette);
        for (U i=0;i<6;++i) {
            Ref ref{};
            Call(0x9fe1d0,{P(&ref),i},{p});
            std::printf("%u %u ",Word(ref.token),Word(ref.control+4));
            Call(0x432e60,{0,P(&ref)});
        }
        std::puts("");
        for (U i=0;i<3;++i) {
            auto& name=*reinterpret_cast<sh32::Text*>(p+0x1ac+i*28);
            stats32::Init(name,"a long texture sheet reference");
            *reinterpret_cast<Ref*>(p+0x200+i*8)=Owner(i+6);
        }
        auto refresh=[&] {
            Call(0x9fc720,{0,p},{0});
            for (U i=0;i<3;++i) Check(!Word(p+0x200+i*8) && !Word(p+0x1c0+i*28));
        };
        if (data.flags&4) refresh();
        if (data.flags&16) {
            Call(0x9f9910,{0,0,0,0,p});
            Check(!Word(p+0x64));
            for (U i=0;i<6;++i) Check(!Word(p+0x34+i*8));
            if (data.flags&32) refresh();
        }
        Call(0x9fe000,{0,p});
        for (auto& c:refs) Check(!c.strong && !c.weak);
    }
};
} // namespace rangegpu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    rangegpu::Install();
    return rangegpu::Run<rangegpu::Original>(argc,argv);
}