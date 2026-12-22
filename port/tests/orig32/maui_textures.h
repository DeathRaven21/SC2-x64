#pragma once
#include "maui_control.h"
#include "batchtex.h"

namespace maui32 {
static batch32::Shared<batch32::Data>* __cdecl LoadTexture(
        batch32::Shared<batch32::Data>* result,const char* name) {
    *result={};
    if (std::strcmp(name,"missing.dds")) {
        unsigned char pixels[256]{};
        batch32::Shared<batch32::Raw> raw{};
        Call(0x44dc10,{0,16},{P(&raw),16,P(pixels)});
        *result=raw.ptr->data;
        ++result->control->strong;
        Call(0x44e880,{P(&raw)});
    }
    return result;
}
static void __cdecl Warning(const char*,...) {}
inline void PrepareTextures() {
    Prepare(true);
    HookJump(0x4538c0,reinterpret_cast<void*>(&LoadTexture));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&Warning));
    Call(0x1063ec0);
    Call(0x1063f00);
    Call(0x1065f10);
}
inline void FinishTextures() {
    Call(0x109b920);
    Call(0x1099ce0);
    Call(0x1099ca0);
    Call(0x1099c60);
    Finish();
}

struct TextureState : State {
    U frame[0x140/4]{},storage[29]{};
    U root=P(frame);
    static U __thiscall Class(void*) { return 0x18ea5f8; }
    static U __thiscall Ref(void* self,U* out) {
        out[0]=P(self);
        out[1]=Class(self);
        return P(out);
    }
    TextureState() {
        Bind();
        Run("root={}");
        Construct(root,"root");
        Root(root);
        // Preserve the complete object locator for the original RTTI cast.
        std::memcpy(storage,reinterpret_cast<void*>(Word(root)-4),sizeof(storage));
        storage[1]=P(reinterpret_cast<void*>(&Class));
        storage[2]=P(reinterpret_cast<void*>(&Ref));
        Word(root)=P(storage+1);
    }
    U FirstChild() const { return Word(root+0x44)-0x34; }
    ~TextureState() { Delete(root); }
};
} // namespace maui32
