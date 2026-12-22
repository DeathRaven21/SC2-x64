#pragma once
#include "bdf.h"
#include "spatial_entities.h"
#include "statvalues.h"
#include "bvser.h"
#include "vector_length.h"
#include "../scenestack_fixture.h"

namespace scenestack {
using bvser32::Word;
constexpr U stack=0x18f2430;
unsigned char& Byte(U addr) { return *reinterpret_cast<unsigned char*>(addr); }
Memory* current;
Case config;
void __cdecl Resource() {}
stats32::Text* __thiscall Resolve(U,stats32::Text* out,const char* key,U flags) {
    Check(!flags);
    stats32::Init(*out,Backing(key).c_str());
    return out;
}
U __thiscall Width(U,U head) { Check(!head);return config.Width(); }
U __thiscall Height(U,U head) { Check(!head);return config.Height(); }
void __thiscall Update(U item,float seconds) { Tick(Word(Word(item+0x48)+28),seconds); }
void* __thiscall Alloc(U,size_t size) { return current->Alloc(size); }
void __thiscall Free(U,void* value) { current->Free(value); }
void* __thiscall AllocSection(U,U n,U size) { return current->AllocSection(n,size); }
void __thiscall FreeSection(U,U n,void* value) { current->FreeSection(n,value); }
void (*opened)(const char*)=nullptr;
void* __thiscall Open(U,const char* name) {
    if (opened) opened(name);
    else Check(!std::strcmp(name,"fixture/file"));
    return current->Open(name);
}
void __thiscall Close(U,void* handle) { current->Close(handle); }
bool __thiscall Read(U,void* handle,void* data,U size) { return current->Read(handle,data,size); }
template<class T> U Address(T f) { return P(reinterpret_cast<void*>(f)); }
void Prepare() {
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    spatial32::Prepare();
    bvser32::Redirect();
    HookJump(0x47b920,reinterpret_cast<void*>(Resource));
    HookJump(0xb17830,reinterpret_cast<void*>(Update));
    static U files[]={Address(Alloc),Address(Free),Address(AllocSection),Address(FreeSection),
                      Address(Open),Address(Close),Address(Read)};
    static U screen[8]{},vfs[4]{},manager[23]{},resolver[]{P(vfs)};
    screen[6]=Address(Width);screen[7]=Address(Height);
    vfs[3]=Address(Resolve);
    manager[22]=P(resolver);
    Word(0x18ca488)=P(manager);
    Word(0x1527ca0)=P(files);
    Word(0x1937314)=1;
    Word(0x18f9760)=P(screen);
}
} // namespace scenestack