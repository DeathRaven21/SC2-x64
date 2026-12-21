#include "world_click.h"
#include "camera.h"
#include "../worlddrag_fixture.h"

namespace worldselect {
struct Drag : Click {
    using Click::Click;
    camera32::Camera cam;
    U visual[3][0x150/4]{},camProxy[2]{P(vtCamera),P(&cam)},object=0;
    static U __thiscall GetCamera(U* self) { return self[1]; }
    static U __thiscall Consume(U* self,U) { Show(0xdd);return self[1]; }
    void Init(const DragPlan& p) {
        Word(0x18ca63c)=view.Address();
        SetCamera(cam,p.n);
        vtCamera[2]=P(reinterpret_cast<void*>(GetCamera));
        for (U j=0;j<3;++j) {
            U u=units[j].Address(),bp=Word(u+0x1ac);
            Word(bp+0x688)=p.Priority(j);
            for (U k=0;k<3;++k) Word(bp+0x128+4*k)=AsBits(p.Scale(j,k));
            Word(u+0x2c)=p.Visual(j)?P(visual[j]):0;
            float raw[15];
            p.Box(raw,j);
            std::memcpy(visual[j]+0x114/4,raw,sizeof raw);
        }
    }
    void Display(U s) {
        U mask=0,head=Word(s+4);
        for (U pos=Word(head);pos!=head;Call(0x74dd60,{0,0,P(&pos)}))
            for (U j=0;j<3;++j) if (Word(pos+16)==units[j].Address()+8) mask|=1u<<j;
        Show(mask);Show(Word(s+8));
    }
    void BeginDrag(Pixel p) {
        U event[15]{5,0,AsBits(p.x),AsBits(p.y),0,0,1};
        Word(view.Address()+0x528)=event[2];
        Word(view.Address()+0x52c)=event[3];
        object=Call(0xc107f0,{},{0,view.Address(),P(event),P(camProxy)});
        VerifyInput(object && Call(0x98d560)==object && Call(0x98d570)==1);
        Show(Word(object+0x18));Show(Word(object+0x20));
        Display(0x18ed4a0);
    }
    void Update(Pixel p) {
        U event[15]{1,0,AsBits(p.x),AsBits(p.y)};
        Call(0xc0fe40,{0,object},{P(event)});
        Show(Call(0xc0fe30,{0,object})&255);
        Display(0x18ed4a0);
    }
    void Cancel() {
        Call(0x98d580,{},{0});
        VerifyInput(!Call(0x98d560) && !Call(0x98d570) && !Word(0x18ed4a8));
        object=0;
    }
    void Release(Pixel p,U mods) {
        U event[15]{7,0,AsBits(p.x),AsBits(p.y),0,0,1,0,mods};
        Call(0xc0f470,{0,object},{P(event)});
        Cancel();
        Display(Selection());
    }
    void Pad(bool consume) {
        Byte(0x18ca540)=1;
        BeginDrag({300,100});
        Update({600,200});
        U vtable[13]{},ctrl[16]{P(vtable),consume};
        vtable[12]=P(reinterpret_cast<void*>(Consume));
        U event[15]{16,0,AsBits(640),AsBits(240),0,0,1,0,512,P(ctrl),0,0,0,0,2};
        Call(0xc0f470,{0,object},{P(event)});
        Cancel();
        Display(Selection());
        Byte(0x18ca540)=0;
    }
    void End() {
        for (auto& u:units) Word(u.Address()+0x2c)=0;
        Click::End();
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::clickUnits,[](auto rules,unsigned n) {
        auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        auto multiply=dll ? GetProcAddress(dll,"D3DXMatrixMultiply") : nullptr;
        auto inverse=dll ? GetProcAddress(dll,"D3DXMatrixInverse") : nullptr;
        worldselect::VerifyInput(multiply && inverse);
        SetImport(0x10c5a64,reinterpret_cast<void*>(multiply));
        SetImport(0x10c5a78,reinterpret_cast<void*>(inverse));
        Call(0x9c5d40,{0,0,0,0,0x18ed4a0});
        worldselect::Drags<worldselect::Drag>(rules,n);
        Call(0x9c2560,{0x18ed4a0});
        FreeLibrary(dll);
    });
}
