#pragma once
#include "gpg/Str.h"
#include <cstring>
#include <functional>
#include <string>

namespace Moho::ui {
inline std::string SceneWindowSuffix() { return ".win"; }                     // 0xb27800

// The HD controller layout is optional. Only that candidate is tested
// before the scene loader attempts the chosen file.
inline std::string ScenePath(const char* name,const char* suffix="",           // 0xb27830
                             bool controller=false,unsigned width=0,unsigned height=0,
                             const std::function<bool(const char*)>& exists={}) {
    // Some HUD callers pass a complete virtual BDF path directly to
    // 0xb26ad0. The file system checks that file before the .win variant.
    if (name && std::strncmp(name,"/ui/scenes/",11)==0 && gpg::STR_EndsWithNoCase(name,".bdf"))
        return name;
    if (!controller) return gpg::STR_Printf("/ui/scenes/%s/pc_%s%s.bdf",name,name,suffix);
    if (width>=1280 && height>=720) {
        auto hd=gpg::STR_Printf("/ui/scenes/%s/360_hd_%s%s.bdf",name,name,suffix);
        if (!hd.empty() && exists && exists(hd.c_str())) return hd;
    }
    return gpg::STR_Printf("/ui/scenes/%s/360_sd_%s%s.bdf",name,name,suffix);
}
} // namespace Moho::ui
