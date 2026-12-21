#include "d3dpool_probe.h"

namespace pool {
struct Item { U* vt; U number,ctx[21]; Control ctrl; };
static Item images[64];
static U imageSlots[2];
static U loan,vertices[3],indices[3];
static Ref colors[3],depths[3],textures[6];
static U* __thiscall GetContext(Item* item) { return item->ctx; }
static Ref* Make(Ref* out,U n,const U* desc,U words) {
    if (!n) { *out={}; return out; }
    Check(n<std::size(images));
    auto& image=images[n];
    image.vt=imageSlots;
    image.number=n;
    std::memcpy(image.ctx,desc,4*words);
    image.ctrl={0,1,1};
    *out=Retain({&image,&image.ctrl});
    return out;
}
static Ref* __thiscall Color(void*,Ref* out,U* c) {
    return Make(out,Image('C',c[1],c[2],c[3],0,0,c[5],c[6],0,c[7],c[4]&255),c,8);
}
static Ref* __thiscall Depth(void*,Ref* out,U* c) {
    return Make(out,Image('D',c[1],c[2],c[3],0,0,c[5],c[6],c[8],c[7],c[4]&255),c,9);
}
static Ref* __thiscall Texture(void*,Ref* out,U* c) {
    return Make(out,Image('T',c[18],c[19],c[15],c[1],c[13],c[14],c[16],c[17],c[20],false),c,21);
}
static U Number(Ref& item) { return item.ptr ? static_cast<Item*>(item.ptr)->number : 0; }
static void __thiscall Readback(void*,Ref* a,Ref* b) { Trace('R',Number(*a),Number(*b)); }
static void __thiscall Update(void*,Ref* a,Ref* b) { Trace('P',Number(*a),Number(*b)); }
static void Start() {
    SetUp();
    using device_test::slots;
    slots[0x28/4]=Address(Texture);
    slots[0x2c/4]=Address(Color);
    slots[0x34/4]=Address(Depth);
    slots[0x48/4]=Address(Readback);
    slots[0x54/4]=Address(Update);
    imageSlots[1]=Address(GetContext);
}
static void BuildGeometry(U type,U count,U usage) {
    U layout=Pool(0x14,{type});
    Check(layout==Pool(0x14,{type}));
    loan=Pool(0x20,{usage,1,count,layout});
    U shared[]{0,loan};
    vertices[0]=Pool(0x18,{0,count,layout});
    vertices[1]=Pool(0x18,{1,count+5,layout});
    vertices[2]=Pool(0x24,{0,count,layout,P(shared)});
    indices[0]=Pool(0x1c,{0,count});
    indices[1]=Pool(0x1c,{1,count+6});
    indices[2]=Pool(0x1c,{usage,count+9});
}
static void BuildTargets(U w,U h,U fmt) {
    Pool(8,{P(colors),w,h,fmt});
    Pool(12,{P(colors+1),0x1340200,w+1,h+2,fmt,0,3,6,1});
    Pool(16,{P(depths),w,h,fmt});
    Pool(16,{P(depths+1),w+2,h+1,fmt});
    fail=true;
    Pool(8,{P(colors+2),16,32,fmt});
    Pool(16,{P(depths+2),17,32,fmt});
    fail=false;
    Trace('A',bool(colors[2].ptr),bool(depths[2].ptr));
}
static void BuildTextures(U w,U h,U fmt,U usage,bool alt) {
    Pool(0x40,{P(textures),w,h,fmt});
    Pool(0x40,{P(textures+1),w+1,h,fmt});
    Pool(0x44,{P(textures+2),w,h,fmt});
    Pool(0x48,{P(textures+3),w,h,fmt});
    Pool(0x4c,{P(textures+4),w+3,h+3,fmt,usage,alt});
    fail=true;
    Pool(0x44,{P(textures+5),w,h,fmt});
    fail=false;
}
static U Underlying(Ref r,U slot) {
    if (!r.ptr) return 0;
    Ref item{};
    Virtual(P(r.ptr),slot,{P(&item)});
    auto n=Number(item);
    Drop(item);
    return n;
}
static U Buffer(U p,U slot) {
    Ref item{};
    if (p) Virtual(p,slot,{P(&item)});
    auto n=sheets::Id(item);
    Drop(item);
    return n;
}
static void Inspect() {
    for (auto& c:colors) Trace('c',Underlying(c,8));
    for (auto& d:depths) Trace('d',Underlying(d,8));
    for (auto& t:textures) Trace('t',Underlying(t,20));
    for (U v:vertices) for (U i:{0u,1u}) Trace('v',v ? Buffer(Virtual(v,32,{i}),4) : 0);
    for (U i:indices) Trace('i',Buffer(i,16));
}
static void Transfer(U mode) {
    Ref src=Retain(textures[0]),dst=Retain(textures[2]);
    Pool(0x50,{P(src.ptr),P(src.control),P(dst.ptr),P(dst.control)});
    Ref arg=Retain(textures[2]);
    U ok=Pool(0x54,{mode,~mode,P(arg.ptr),P(arg.control)})&255;
    Trace('q',ok,arg.control->count,Pool(0x54,{0,0,0,0})&255);
    Ref previous=mode==0 ? Ref{} : Retain(textures[mode==1 ? 2 : 4]);
    Ref out{};
    Pool(0x58,{P(&out),P(colors[0].ptr),P(previous.ptr),P(previous.control)});
    Trace('r',out.ptr==previous.ptr,Underlying(out,20));
    Drop(out);
}
static void Lose() { Call(0x4454d0,{},{P(resources)}); }
static void Restore(bool initial) { Call(0x445390,{},{P(resources),U(initial)}); }
static void RemoveOne() {
    Drop(colors[1]); Drop(depths[1]); Drop(textures[1]);
    Virtual(vertices[1],4); Virtual(indices[1],4);
    vertices[1]=indices[1]=0;
}
static void End() {
    for (U v:vertices) if (v) Virtual(v,4);
    for (U i:indices) if (i) Virtual(i,4);
    Virtual(loan,0,{1});
    Close();
    for (auto& c:colors) Drop(c);
    for (auto& d:depths) Drop(d);
    for (auto& t:textures) Drop(t);
    sheets::CheckReferences();
    for (U k=1;k<=id;++k) Check(images[k].ctrl.count==1);
}
static void Stop() { sheets::Stop(); }
} // namespace pool
#include "../d3dpool_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pool::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}
