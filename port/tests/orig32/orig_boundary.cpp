#include "shader_library.h"
#include "../boundary_fixture.h"

namespace boundary {
using sh32::Word;
template<class F> U Fn(F f) { return P(reinterpret_cast<void*>(f)); }
struct Ref { U token,control; };
struct Control { U table,strong,weak,id; };
static U services[24],slots[57],*renderer=slots,lookup[7],*resources=lookup;
static U sheetTable[9],*sheet=sheetTable,streamTable[4],*stream=streamTable;
static U bufferTable[4],buffers[3][2],owners[3],layout,states[2];
static Control refs[4];
static sh32::Node sentinel,back,frame;
static Ref Handle(U token,U id) {
    Check(!refs[id].strong && !refs[id].weak);
    refs[id]={P(owners),1,1,id};
    return {token,P(refs+id)};
}
static void __thiscall Dispose(Control* c) { Drop(c->id); }
static void __thiscall Destroy(Control* c) { Check(!c->strong && !c->weak); }
static U __thiscall GetLibrary(U) { return P(&sh32::library); }
static U __thiscall Resources(U) { return P(&resources); }
static Ref* __thiscall Format(U,Ref* out,U id) {
    Check(id==16);
    *out=Handle(P(&layout),3);
    return out;
}
static Ref* __thiscall Vertex(U,Ref* out,U* info) {
    U i=data.Create(info[1],info[2],info[3],info[4],info[5]);
    Check(i<2);
    *out=Handle(P(buffers[i]),i);
    return out;
}
static Ref* __thiscall Index(U,Ref* out,U* info) {
    U i=data.Create(info[1],info[3],info[2],0,info[4]);
    Check(i==2);
    *out=Handle(P(buffers[i]),i);
    return out;
}
static void* __thiscall Lock(U* self,U offset,U count,U flags) {
    return data.Lock(self[1],offset,count,flags);
}
static void __thiscall Unlock(U* self) { data.Unlock(self[1]); }
static U __thiscall GetFormat(U,U type) { Check(type==3);return P(&layout); }
static U __thiscall Create(U,U mode,U n,U format) {
    Check(!mode && n==4 && format==P(&layout));
    return P(&sheet);
}
static U __thiscall Count(U) { return 4; }
static void __thiscall Free(U) { Drop(4); }
static U __thiscall GetStream(U,U i) { Check(!i);return P(&stream); }
static void* __thiscall StreamLock(U,U first,U count,U overwrite,U discard) {
    return data.Lock(3,first,count,2*(overwrite&255)+(discard&255));
}
static void __thiscall StreamUnlock(U) { data.Unlock(3); }
static void __thiscall Quad(U,U* v,U* args) {
    Check(v[0]==P(&sheet));
    Submit(v[1],v[2],v[3],*args);
}
static U __thiscall Pipeline(U self) { std::puts("Pipeline");return self; }
static void __thiscall Clear(U,U color,U z,U stencil,U argb,float d,U mask) {
    Check(!color && !z && stencil && argb==~0u && d==1 && !mask);
    std::puts("Clear");
}
static void __stdcall Color(float (*v)[4]) { Print(*v); }
static void __stdcall Matrix(float (*v)[16]) { Print(*v); }
static U __thiscall Layout(U,U token,U c) {
    Check(token==P(&layout) && c==P(refs+3));
    Ref ref{token,c};
    Call(0x432e60,{0,P(&ref)});
    std::puts("Layout");
    return 1;
}
static void __thiscall IndexBind(U,U token,U c) {
    Check(token==P(buffers[2]) && c==P(refs+2));
    Ref ref{token,c};
    Call(0x432e60,{0,P(&ref)});
    std::puts("Indices");
}
static void __thiscall VertexBind(U,U stream,U token,U c,U frequency,U offset) {
    Check(c==P(refs+stream));
    Stream(stream,Word(token+4),frequency,offset);
    Ref ref{token,c};
    Call(0x432e60,{0,P(&ref)});
}
static void __thiscall DrawIndexed(U,U* v) {
    Check(!v[2] && !v[5] && !v[6]);
    Indexed(v[1],v[3],v[4]);
}
static int __stdcall Compile(U lib,sh32::Text* path,sh32::Text* name,
                              sh32::Vector<sh32::Define>* defs,sh32::Text* state,U flags,U opt,U global) {
    Check(lib==P(&sh32::library));
    Check(defs->begin==defs->end);
    return data.Compile(path->c_str(),name->c_str(),state->c_str(),flags,opt,global);
}
static void __stdcall Use(U lib,U id) { Check(lib==P(&sh32::library));Select(id); }
static void __stdcall Apply(U* p) {
    Check(*p==P(states) || *p==P(states+1));
    State(*p==P(states+1));
}
static void Install() {
    HookJump(0xf05a6b,(void*)&_stricmp);
    HookJump(0x460900,(void*)Compile);
    HookJump(0x4612a0,(void*)Use);
    HookJump(0x461550,(void*)Apply);
    HookJump(0x45f760,(void*)Color);
    HookJump(0x45fa00,(void*)Matrix);
    Word(0x1937314)=1;
    Word(0x18f9760)=P(services);
    Word(0x18f3238)=P(&renderer);
    services[14]=Fn(Resources); services[15]=Fn(GetLibrary); services[20]=Fn(Quad);
    slots[2]=Fn(Pipeline); slots[14]=Fn(Format); slots[15]=Fn(Vertex); slots[16]=Fn(Index);
    slots[42]=Fn(Clear); slots[46]=Fn(Layout); slots[47]=Fn(VertexBind);
    slots[48]=Fn(IndexBind); slots[56]=Fn(DrawIndexed);
    lookup[5]=Fn(GetFormat); lookup[6]=Fn(Create);
    sheetTable[1]=Fn(Free); sheetTable[5]=Fn(Count); sheetTable[8]=Fn(GetStream);
    streamTable[2]=Fn(StreamLock); streamTable[3]=Fn(StreamUnlock);
    bufferTable[2]=Fn(Lock); bufferTable[3]=Fn(Unlock);
    for (U i=0;i<3;++i) {
        buffers[i][0]=P(bufferTable);
        buffers[i][1]=i;
    }
    owners[1]=Fn(Dispose);owners[2]=Fn(Destroy);
    stats32::Init(back.key,"RangeBackState");
    stats32::Init(frame.key,"BoundaryFrameState");
    back.data=P(states);
    frame.data=P(states+1);
}
struct Original {
    alignas(16) U storage[0x3c/4]{};
    U p=P(storage),camera[0x9c/4+16]{},view[14]{},world[14]{},terrain[2]{},map[6]{};
    Original() {
        Check(Call(0x9ce240,{p})==p && storage[0]==0x13944b0 && storage[1]==0x13944f8);
        U separate[12]{};
        Check(Call(0x9ce490,{P(separate)})==P(separate));
        Call(0x9ce4c0,{0,P(separate)},{0});
        view[13]=P(world);world[13]=P(terrain);terrain[1]=P(map);
        bool a=data.flags&4,b=data.flags&8;
        U nil=P(&sentinel),head=a?P(&back):b?P(&frame):nil;
        sentinel.parent=sentinel.right=head;
        sentinel.left=b?P(&frame):head;
        sentinel.nil=1;
        back.parent=back.right=nil;
        back.left=sentinel.left==P(&frame)?P(&frame):nil;
        frame.parent=a?P(&back):nil;
        frame.left=frame.right=nil;
        sh32::library.renderStates={0,nil,U(a)+b};
    }
    ~Original() {
        Call(0x9ce270,{0,p},{0});
        for (auto& c:refs) Check(!c.strong && !c.weak);
    }
    void Initialize() {
        data.created=0;
        Call(0x9ce2f0,{p});
        Check(data.created==3 && !storage[8] && storage[13]==P(&sheet));
    }
    void Boundary() {
        std::memcpy(map+2,data.area,sizeof data.area);
        std::memcpy(camera+0x9c/4,data.vp,sizeof data.vp);
        Call(0x9ce350,{0,p},{P(view),P(camera)});
    }
    void Box() {
        std::memcpy(camera+0x9c/4,data.vp,sizeof data.vp);
        Call(0x9ceb80,{P(data.bounds),p+4},{P(camera)});
    }
    void Probe() { Result(storage[8],int(storage[11]),int(storage[14]),storage[12]!=0); }
    void Reset() {
        Call(0x9ce310,{0,0,0,0,p});
        for (U i:{2u,4u,6u,9u,13u}) Check(!storage[i]);
    }
};
} // namespace boundary
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    boundary::Install();
    int result=boundary::Run<boundary::Original>(argc,argv);
    stats32::Take(boundary::frame.key);
    stats32::Take(boundary::back.key);
    return result;
}
