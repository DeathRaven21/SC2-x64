#include "save_load_files.h"
#include "frontend_scene.h"
#include "blueprint.h"
#include "../saveloadmanager_fixture.h"
#include <shellapi.h>

namespace saveloadmanager {
using frontend32::Byte;
static U actions[2];
static void __stdcall Message(const char* text,const char* label,U a,const char* alt,U b,
                              U third,U c,U tutorial,U wait,U pause) {
    Check(!third && !c && !tutorial && wait<=1 && pause==1);
    actions[0]=a;
    actions[1]=b;
    Check((!a || a==0xc90d40 || a==0xc90d50 || a==0xc90d60) && (!b || b==0xc90d60));
    Dialog(text,label,alt,a,b,wait);
}
static void __stdcall Hide(U show) { Check(!show);Hidden(); }
static void __thiscall Close(U self,U show) { Check(self==menu && !show);Closed(); }
static void __stdcall Populate(U self) { Check(self==menu);Refresh(); }
static int __stdcall ProbePath(const wchar_t* name,U how,WIN32_FILE_ATTRIBUTE_DATA* data) {
    Check(!how);
    Stamp value{};
    if (!Inspect(std::string(name,name+std::wcslen(name)),value)) return 0;
    *data={};
    data->ftLastWriteTime={U(value),U(value>>32)};
    return 1;
}
static int __stdcall Shell(SHFILEOPSTRUCTW* request) {
    Check(!request->hwnd && !request->pTo);
    return Remove(request->wFunc,request->pFrom,request->fFlags);
}
static void __cdecl Log(const char* fmt,const char* value) {
    char text[256];
    std::snprintf(text,sizeof text,fmt,value);
    Warning(text);
}
static U __cdecl TrySave(Text* name) { return SaveRequest(name->c_str()); }
static U __cdecl TryLoad(Text* path,Text* error,Text* detail) {
    std::string code,info;
    auto ok=LoadRequest(path->c_str(),code,info);
    Check(!error->size && !detail->size);
    stats32::Init(*error,code.c_str());
    stats32::Init(*detail,info.c_str());
    return ok;
}
static void __thiscall Sync(U self,U show) {
    Check(self==Word(Word(0x18ca63c)+0x564));
    Stats(show);
}
static void ResetFocus(U which) { Check(!which);Focus(); }
static Text& At(U offset) { return *reinterpret_cast<Text*>(menu+offset); }
struct Original : OriginalServices {
    script32::State vm;
    U world[0x568/4]{},vt[0x80/4]{},session=P(vt);
    Original() {
        Begin();
        frontend32::Prepare();
        frontend32::localize=Localized;
        frontend32::focus=ResetFocus;
        Word(0x18ca654)=P(vm.wrapper);
        Word(0x18ca63c)=P(world);
        Byte(0x18f3b2c)=0;
        Byte(0x18ca540)=0;
        vt[0x7c/4]=P(reinterpret_cast<void*>(Sync));
        if (Manager()) world[0x564/4]=P(&session);
        HookJump(0xc88080,reinterpret_cast<void*>(Message));
        HookJump(0xc87f20,reinterpret_cast<void*>(Hide));
        HookJump(0xc8c6b0,reinterpret_cast<void*>(Close));
        HookJump(0xc8e200,reinterpret_cast<void*>(Populate));
        HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
        HookJump(0xa79c10,reinterpret_cast<void*>(TrySave));
        HookJump(0xa7a020,reinterpret_cast<void*>(TryLoad));
        SetImport(0x10c554c,reinterpret_cast<void*>(ProbePath));
        SetImport(0x10c561c,reinterpret_cast<void*>(Shell));
        stats32::Init(At(8),"");
        stats32::Init(At(0x34),"");
        blueprint32::Run(vm,script);
        blueprint32::Get(P(vm.wrapper),world+0x460/4,"scenario");
        if (HasCaption()) {
            Text result{};
            Call(0xc8f800,{},{menu,P(&result)});
            stats32::Take(result);
        }
        actions[0]=actions[1]=0;
    }
    ~Original() {
        blueprint32::Release(world+0x460/4);
        stats32::Take(At(8));
        stats32::Take(At(0x34));
        Word(0x18ca654)=Word(0x18ca63c)=0;
    }
    void Invoke(U entry,const char* name) {
        Text value{};
        stats32::Init(value,name);
        if (entry==0xc8cb90) Call(entry,{0,P(&value)});
        else Call(entry,{},{P(&value)});
        stats32::Take(value);
    }
    void Save(const char* name) { Invoke(0xc8cb90,name); }
    void Load(const char* name) { Invoke(0xc8d9d0,name); }
    void Delete(const char* name) {
        Byte(0x18ca540)=Controller();
        Invoke(0xc8de90,name);
        Byte(0x18ca540)=0;
    }
    void Finished(bool ok) { Call(0xc90d70,{},{U(ok)}); }
    void Reply(U n) {
        U fn=actions[n];
        actions[0]=actions[1]=0;
        if (fn) Call(fn);
        std::printf(" pending[%s]",At(8).c_str());
    }
    void Continue() {
        Byte(menu+0x52)=0;
        Call(0xc8f6a0);
        Check(Byte(menu+0x52));
    }
    void Dump() {
        Check(!vm.Top());
        std::printf(" %u %s\n",Byte(0x18f3b2c),blueprint32::Result(vm).c_str());
    }
};
} // namespace saveloadmanager
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return saveloadmanager::Run<saveloadmanager::Original>(argc,argv);
}
