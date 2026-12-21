#include "shader_library.h"
#include "vfs.h"
#include "../shadercache_fixture.h"
#include <d3dx9.h>

namespace cachetest {
using namespace sh32;
static void __thiscall ReadPreset(Text* name,Library* self) {
    Expect(self==&library);
    Preset(name->c_str());
}
static U __stdcall Rebuild(Library* self,Variant* v,U cache) {
    Expect(self==&library);
    Compile(v->path.c_str(),v->technique.c_str(),cache);
    return 0;
}
static void Exercise(const char* root) {
    vfs32::Paths names=real ? vfs32::Paths{{"gamedata/lua.scd","/"},{"gamedata/effects.scd","/"}}
                            : vfs32::Paths{{"effects","/effects"}};
    vfs32::Vfs files(names,root);
    library={};
    Temp key(global);
    Call(0x45fd90,{0,key.Get()},{P(&library)});
    Call(0x461de0,{},{P(&library)});
    const auto& list=library.variants;
    Header(library.digest,list.begin ? U(list.end-list.begin) : 0);
    for (auto* v=list.begin;v!=list.end;++v) {
        auto& defs=v->defines;
        Record(v->path.c_str(),v->technique.c_str(),v->flags,v->option,v->digest,
               defs.begin ? U(defs.end-defs.begin) : 0);
        for (auto* d=defs.begin;d!=defs.end;++d) { Name(d->key.c_str()); Name(d->value.c_str()); }
        for (auto ptr:{v->vertexCode,v->pixelCode}) {
            auto* b=reinterpret_cast<ID3DXBuffer*>(ptr);
            if (b) Data(b->GetBufferPointer(),b->GetBufferSize());
            else Data(nullptr,0);
        }
    }
    sh32::Finish();
}
} // namespace cachetest
#include "../shadercache_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    auto dll=LoadLibraryExW(L"d3dx9_42.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto create=dll ? GetProcAddress(dll,"D3DXCreateBuffer") : nullptr;
    if (!create) return 3;
    vfs32::Prepare(nullptr);
    HookJump(0x4641f0,reinterpret_cast<void*>(cachetest::ReadPreset));
    HookJump(0x462d80,reinterpret_cast<void*>(cachetest::Rebuild));
    SetImport(0x10c5a5c,reinterpret_cast<void*>(create));
    int status=cachetest::Run(argc,argv);
    disk32::Finish();
    FreeLibrary(dll);
    return status;
}
