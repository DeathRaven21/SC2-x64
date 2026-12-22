#include "steam_owner.h"

namespace steamowner32 {
inline const char* __thiscall Language(void*) { return t->Language(); }
inline void __thiscall Overlay(void*,const char* name) { Trial::Overlay(name); }
inline void __thiscall UserOverlay(void*,const char* name,Id id) { Trial::UserOverlay(name,id); }
inline void Overlays() {
    apps[4]=Func(Language);
    friends[19]=Func(Overlay);
    friends[20]=Func(UserOverlay);
    friends[21]=Func(Overlay);
}
struct Original : Runtime {
    using Runtime::Runtime;
    void Overlay(Id id) {
        Call(0xb03d20,{platform});
        Call(0xb03d40,{platform});
        Call(0xb03d60,{},{platform});
        Call(0xb03e40,{platform});
        Call(0xb03e80,{platform},{U(id),U(id>>32)});
    }
    void Show() {
        Check((Call(0xaffd00,{platform})&255) && !(Call(0xb02dc0,{0,0,0,0,platform})&255));
        U name=0,id=0;
        Call(0xb02e40,{platform,P(&name)});
        Call(0xb03040,{0,P(&id)},{platform});
        std::printf(" state%u.%u.%llx.%s.%s",Call(0xaffcf0,{platform})&255,U(B(0x18f2341)),
                    Wide(gamefinder32::WideAt(platform+0x30)),reinterpret_cast<char*>(name),
                    reinterpret_cast<char*>(id));
        std::free(reinterpret_cast<void*>(name));
        std::free(reinterpret_cast<void*>(id));
    }
};
} // namespace steamowner32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamowner32::Prepare();
    steamowner32::Overlays();
    return steamowner::Run<steamowner32::Original>(argc,argv);
}
