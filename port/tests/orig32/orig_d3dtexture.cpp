#include "cd3d_probe.h"
#include "../d3dtexture_fixture.h"

namespace texture_test {
using device_test::Ref;
using device_test::Control;
using device_test::Address;
struct Context {
    U vt,source,proxy,text[4],length,capacity;
    Ref owner;
    const char* begin;
    const char* end;
    U type,usage,format,levels,skip,w,h,opt;
};
static_assert(sizeof(Context)==0x54);
struct Texture {
    U* vt;
    U id;
    Context c;
    Control ctrl;
};
static U textureSlots[6];
static Texture objects[5];
static Context* __thiscall GetContext(Texture* t) { return &t->c; }
static Lock* __thiscall LockRegion(Texture* t,Lock* out,U level,const Box* r,U flags) {
    *out=Map(t->id,level,*r,flags);
    return out;
}
static bool __thiscall Unlock(Texture* t,U level) { return Unmap(t->id,level); }
static void __thiscall ToDDS(Texture* t,U* out) {
    Trace('d',t->id);
    out[0]=out[1]=0;
    out[2]=P(payload);
    out[3]=out[2]+length;
}
static Ref* __thiscall CreateTexture(void*,Ref* out,const Context* c) {
    auto id=Created(c->source,c->type,c->usage,c->format,c->levels,c->skip,c->w,c->h,
                    c->opt,c->begin,P(c->end)-P(c->begin));
    if (!id) { *out={}; return out; }
    Check(id<std::size(objects));
    auto& t=objects[id];
    t.vt=textureSlots;
    t.id=id;
    t.c=*c;
    t.c.w^=8;
    t.c.opt=option;
    t.ctrl={0,1,1};
    *out=device_test::Retain({&t,&t.ctrl});
    return out;
}
static U streamSlots[8];
struct Stream {
    U* vt=streamSlots;
    char *start,*read,*end,*begin,*write,*limit;
    IO io;
    explicit Stream(U n) {
        start=read=begin=write=io.data;
        end=limit=io.data+n;
    }
};
static U __thiscall ReadData(Stream* s,char* dest,U n) { return s->io.Read(s->read,dest,n); }
static bool __thiscall WriteData(Stream* s,const char* p,U n) { return s->io.Write(s->write,p,n); }
static U sheet[0x70/4];
static U Invoke(U slot,std::initializer_list<U> args={}) {
    return Call(reinterpret_cast<U*>(sheet[0])[slot],{0,P(sheet)},args);
}
static void Start() {
    device_test::Prepare();
    device_test::Initialize();
    textureSlots[1]=Address(GetContext);
    textureSlots[2]=Address(LockRegion);
    textureSlots[3]=Address(Unlock);
    textureSlots[5]=Address(ToDDS);
    streamSlots[3]=Address(ReadData);
    streamSlots[7]=Address(WriteData);
    device_test::slots[0x28/4]=Address(CreateTexture);
}
static void Stop() { device_test::Finish(); }
static void Recreate() { Trace('c',Call(0x447470,{0,0,0,0,0,P(sheet)})&255); }
static void Begin(U w,U h,U f,U usage,bool alt) {
    Call(0x441a60,{P(sheet),0,U(alt)},{P(device_test::device),w,h,f,usage});
    Trace('s',sheet[3]==P(device_test::device),sheet[0x6c/4]&255);
    Recreate();
}
static void Inspect(const Box& b) {
    U pair[2]{};
    Invoke(2,{P(pair)});
    Ref t{};
    Invoke(5,{P(&t)});
    Trace('g',pair[0],pair[1],Invoke(4)&255,bool(t.ptr));
    if (t.ptr) {
        float size[3];
        Invoke(1,{P(size)});
        floats::Print(size);
        Trace('o',Invoke(3),t.control->count-1);
    }
    U pitch=0xeaeaeaea;
    void* dest=payload;
    bool mapped=Invoke(6,{P(&pitch),P(&dest)})&255;
    Observe(mapped,pitch,dest);
    if (mapped) Trace('u',Invoke(8)&255);
    dest=payload;
    pitch=0x77777777;
    mapped=Invoke(7,{P(&b),P(&pitch),P(&dest)})&255;
    Observe(mapped,pitch,dest);
    if (mapped) Trace('u',Invoke(8)&255);
    Call(0x4478f0,{P(&t)});
}
static void Read(U available) {
    Stream stream(available);
    stream.io.Fill();
    bool ok=Invoke(9,{P(&stream)})&255;
    stream.io.Result(ok,stream.read);
}
static void Write(U available,bool prefix,bool fail) {
    Stream stream(available);
    stream.io.denyWrite=fail;
    bool ok=Invoke(10,{P(&stream),prefix})&255;
    stream.io.Result(ok,stream.write);
}
static void Transfer(U available) {
    Stream stream(available);
    U wrapper{};
    Call(0x441d50,{P(&wrapper),P(&stream)});
    Call(0x441d60,{P(&wrapper),P(payload),0,0,0,length});
    char data[260]{};
    Call(0x441d10,{P(&wrapper),P(&stream)});
    Call(0x441d20,{P(&wrapper),P(data),0,0,0,length});
    Dump(data,length);
    Stream words(available);
    U view=P(&words);
    Call(0x44b2c0,{P(&view),0,P(&option)});
    U value=Call(0x44b280,{P(&view)});
    Trace('w',value,U(words.write-words.begin),U(words.read-words.start));
    Stream copy(available);
    copy.io.Fill();
    Trace('b',Call(0x44cb60,{0,P(data),0,0,P(&copy),length+4}));
    Dump(data,length+4);
}
static void Clear() {
    Call(0x447520,{P(sheet)});
    for (U i=1; i<=number; ++i) Check(objects[i].ctrl.count==1);
}
static void End() {
    Invoke(0,{0});
    for (U i=1; i<=number; ++i) Check(objects[i].ctrl.count==1);
}
} // namespace texture_test
#include "../d3dtexture_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return texture_test::Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
