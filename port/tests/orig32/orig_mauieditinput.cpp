#include "entity_catch.h"
#include "maui_edit.h"
#include "../mauieditinput_fixture.h"

namespace mauitest {
using namespace maui32;
static U __stdcall Alloc(U f,U bytes) { return clip.Allocate(f,bytes); }
static U __stdcall Free(U h) { return clip.Release(h); }
static wchar_t* __stdcall Lock(U h) { return clip.Lock(h); }
static U __stdcall Unlock(U h) { return clip.Unlock(h); }
static U __stdcall Has(U f) { return clip.Has(f); }
static U __stdcall Begin(U h) { return clip.Begin(h); }
static U __stdcall Close() { return clip.End(); }
static U __stdcall Data(U f) { return clip.Get(f); }
static U __stdcall Empty() { return clip.Clear(); }
static U __stdcall Set(U f,U h) { return clip.Publish(f,h); }
template<class T> static void* Fn(T fn) { return reinterpret_cast<void*>(fn); }
static void BindClipboard() {
    SetImport(0x10c54ec,Fn(Alloc));
    SetImport(0x10c54dc,Fn(Free));
    SetImport(0x10c54f8,Fn(Lock));
    SetImport(0x10c54e0,Fn(Unlock));
    SetImport(0x10c58b4,Fn(Has));
    SetImport(0x10c58c8,Fn(Begin));
    SetImport(0x10c58b0,Fn(Close));
    SetImport(0x10c58bc,Fn(Data));
    SetImport(0x10c58c0,Fn(Empty));
    SetImport(0x10c58d4,Fn(Set));
}
struct Original : Edit {
    void Probe() {
        stats32::Text empty{};
        stats32::Init(empty,"");
        Call(0x990140,{P(&empty),P(&empty),0,0,Self()});
        stats32::Take(empty);
        Check((Call(0x990260,{0,Self()},{28})&255)==1);
    }
    void Event(Input ev) {
        int before=vm.Top();
        U event[15]{ev.type,0,Bits(ev.x),0,0,0,ev.key,ev.key+7,ev.mods};
        event[14]=14;
        // Exercise the no-window capture path.
        Word(Self()+0x100)=0;
        Check(!(Call(0x990110,{0,Self()},{P(event)})&255));
        Word(Self()+0x100)=P(root);
        Check(vm.Top()==before);
    }
    void Move(float x,bool up) {
        U event[15]{up?7u:1u,0,Bits(x)};
        Check(Call(0x98d560)==Self()+0x130 && Word(0x18ca53c)==301);
        Call(up?0x991130:0x991020,{0,Self()+0x130},{P(event)});
    }
    void Drop() {
        Call(0x98d580,{},{0});
        Check(!Call(0x98d560) && !Word(0x18ca53c));
    }
    void Enabled(bool on) { Call(0x98efc0,{U(on),Self()}); }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareEdit();
    entitycatch32::CheckHandler(0x145a9c0,0x995524,0x995534);
    entitycatch32::CheckHandler(0x144fa14,0x9957b4,0x99577c);
    entitycatch32::CheckHandler(0x144f9a4,0x9959d6,0x99599c,-24);
    mauitest::BindClipboard();
    Call(0x1090050);
    int r=mauitest::InputCases<mauitest::Original>(argc,argv);
    Call(0x10bf9c0);
    maui32::FinishEdit();
    return r;
}
