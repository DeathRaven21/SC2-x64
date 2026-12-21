#pragma once
#include <string>

namespace Moho {
// Player sessions run in a private working directory. Accept plain .sav
// names only. Never interpret a path from a save slot as a directory.
inline bool ValidSaveSlot(const std::string& name) {
    if (name.size()<=4 || name.size()>68 || name.compare(name.size()-4,4,".sav")) return false;
    auto stem=name.substr(0,name.size()-4);
    for (char& c:stem) {
        if (c>='a' && c<='z') c=char(c-'a'+'A');
        if (!(c>='A' && c<='Z') && !(c>='0' && c<='9') && c!='-' && c!='_') return false;
    }
    if (stem=="AUX" || stem=="CON" || stem=="PRN" || stem=="NUL") return false;
    return !(stem.size()==4 && stem[3]>='0' && stem[3]<='9' &&
             (stem.compare(0,3,"COM")==0 || stem.compare(0,3,"LPT")==0));
}
} // namespace Moho
