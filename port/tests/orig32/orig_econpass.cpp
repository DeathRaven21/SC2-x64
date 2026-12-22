#include "econ_text.h"
#include "prim_batch.h"
#include "../econpass_fixture.h"
#include <vector>

namespace econpass {
using maui32::Word;
using maui32::Byte;
using mauitest::Bits;
static batch32::Raw parts[4]{};
static U __cdecl File(U out,const char* name,U border) {
    U slot=name[0]-'0';
    Check(slot>=1 && slot<=3 && border==1);
    auto& file=parts[slot];
    file.table=slot;file.width=2+4*slot;file.height=30;
    Word(out)=P(&file);Word(out+4)=0;
    return out;
}
static void __stdcall Bind(const batch32::Shared<batch32::Raw>* ref) {
    const auto& t=*ref->ptr;
    if (t.table>=1 && t.table<=3) Texture(t.table,t.width,t.height);
    else mauitest::Texture(ref);
}
static void __stdcall Select(U,const char* name) { Technique(name); }
static void __stdcall Flush(U) { std::printf("f "); }
static U __thiscall Camera(U* self) { return self[1]; }
static U __thiscall Visible(U* self) { return P(self+2); }
struct Original : mauitest::TextRoot {
    U ops[4]{0,0,0,P(reinterpret_cast<void*>(mauitest::Frames))},frame{},manager[13]{};
    U raw[Count][0x720/4]{},mesh[Count][32]{},visible[2*Count+2]{};
    U world[4]{},vtable[46]{},camera[0x564/4]{};
    Original() {
        Run(script);
        Build();
        mauitest::state=P(vm.wrapper);
        frame=P(root);
        manager[0]=P(ops);
        manager[2]=P(&frame);
        manager[3]=P(&frame)+4;
        manager[12]=mauitest::state;
        Word(0x18ca5d0)=P(manager);
        Word(0x18cebbc)=0x7fc00000;
        Byte(0x18ca5d5)=0;
        Call(0xa5c080);
        vtable[2]=P(reinterpret_cast<void*>(Camera));
        vtable[0xb4/4]=P(reinterpret_cast<void*>(Visible));
        world[0]=P(vtable);
        world[1]=P(camera);
        world[2]=P(visible);
        for (U j=0;j<4;++j) camera[0x9c/4+5*j]=Bits(1.f);
        for (U j=0;j<Count;++j) {
            U p=P(raw[j]);
            visible[2*j]=p+8;
            Word(p)=0x13a094c;
            Word(p+0x1c0)=0x13a09e4;
            Word(p+0x1a8)=j;
            Word(p+0x70)=Word(p+0x8c)=Word(p+0xa8)=Bits(1.f);
            Word(p+0x1a0)=Bits(-1.f);
        }
    }
    void Render(const Sample& s) {
        Byte(0x15266df)=s.hide;
        Byte(0x18ca5d4)=s.floating;
        Word(0x1526758)=Bits(s.duration);
        camera[0x55c/4]=Bits(s.w);camera[0x560/4]=Bits(s.h);
        std::memcpy(camera+0x534/4,&s.scaled,16);
        world[3]=P(visible+2*Count+(s.floating?0:2));
        for (U j=0;j<Count;++j) {
            auto& u=s.units[j];
            U p=P(raw[j]);
            Byte(p+0x15d)=u.dead;
            Word(p+0x50)=u.mesh?P(mesh[j]):0;
            mesh[j][0x70/4]=Bits(u.limit);
            std::memcpy(raw[j]+0x80/4,&u.position,12);
            std::memcpy(raw[j]+0x9c/4,&u.prev,12);
            std::memcpy(raw[j]+0x2d8/4,u.production,8);
            std::memcpy(raw[j]+0x2f0/4,u.request,8);
        }
        prim32::Geometry batch;
        int top=vm.Top();
        Call(0xa5ac80,{0,P(world)},{P(&batch),Bits(s.fraction)});
        Check(vm.Top()==top);
        Run(Byte(0x18ca5d5)?"assert(imports==1)":"assert(imports==0)");
        Print(batch.view);Print(batch.projection);
        for (U j=0;j<Count;++j) {
            U key=P(raw[j]),it=0;
            Call(0xa5bfd0,{0,0,0,0,P(&key),P(&it)});
            if (it==Word(0x18efecc)) std::printf("-");
            else {
                Check(Word(it+24)==key);
                Print(Word(it+16));Print(Word(it+20));
            }
        }
        for (U c=Next(P(root));c;c=Next(c)) {
            Check(Word(c)==0x138f34c);
            auto& text=*reinterpret_cast<stats32::Text*>(c+0x134);
            gpg::Vector3 pos{};
            std::memcpy(&pos,reinterpret_cast<void*>(c+0x1ac),12);
            CaptureLabel(Word(c+0x150),text.c_str(),pos);
        }
    }
    U Next(U c) { return Call(0x983d70,{0,c,P(root)}); }
    void End() {
        std::vector<U> children;
        for (U c=Next(P(root));c;c=Next(c)) children.push_back(c);
        Call(0x983dc0,{0,P(root)});
        for (U c:children) { Check(Byte(c+0xec));Delete(c,true); }
        Delete(P(root));
        Call(0x10bce70);
        Call(0x10bce40);
        Call(0x10bce10);
        for (U p:{0x18efeac,0x18efeb4,0x18efebc}) Word(p)=0;
        Word(0x18ca5d0)=0;
    }
};
} // namespace econpass
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return mauitest::WithCamera([&] {
        HookJump(0x44e090,reinterpret_cast<void*>(econpass::File));
        HookJump(0x43a590,reinterpret_cast<void*>(econpass::Select));
        HookJump(0x43a9d0,reinterpret_cast<void*>(econpass::Bind));
        HookJump(0x43c680,reinterpret_cast<void*>(econpass::Flush));
        return econpass::Cases<econpass::Original>(argc,argv);
    });
}
