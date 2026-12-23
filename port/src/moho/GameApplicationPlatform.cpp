#include "GameApplicationPlatform.h"
#include "CommandLine.h"

namespace Moho {
void GameApplicationPlatform::ApplyKeys(bool restore) const {
    if (!apply) return;
    auto set=[&](Word action,const auto& saved) {
        if (restore) {
            apply(action,sizeof(saved),saved.data());
        } else if (!(saved[1]&1u)) {
            auto current=saved;
            current[1]&=~0xcu;
            apply(action,sizeof(current),current.data());
        }
    };
    set(0x3b,sticky);
    set(0x35,toggle);
    set(0x33,filter);
}

bool GameApplicationPlatform::ReturnToMediaCenter(const CommandLine& command) const {
    if (!command.Find("/mediacenter") || !metric || !metric(0x57)) return false;
    wchar_t path[260]{};
    if (!expand || !expand(L"%SystemRoot%\\ehome\\ehshell.exe",path,260)) return false;
    if (!attributes || attributes(path)==~Word{}) return false;
    return open && open(L"open",path,1)>32;
}
} // namespace Moho
