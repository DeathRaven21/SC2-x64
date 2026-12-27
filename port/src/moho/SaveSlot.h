#pragma once
#include <string>

namespace Moho {
// Only plain names inside the player's current directory. Internal spaces
// are part of the name. Never accept a Windows device or trimmed alias.
inline bool ValidSaveStem(std::string stem,bool spaces=false) {
    if (stem.empty() || stem.size()>64 || stem.front()==' ' || stem.back()==' ') return false;
    for (char& c:stem) {
        if (spaces && c==' ') continue;
        if (c>='a' && c<='z') c=char(c-'a'+'A');
        if (!(c>='A' && c<='Z') && !(c>='0' && c<='9') && c!='-' && c!='_') return false;
    }
    if (stem=="AUX" || stem=="CON" || stem=="PRN" || stem=="NUL") return false;
    return !(stem.size()==4 && stem[3]>='0' && stem[3]<='9' &&
             (stem.compare(0,3,"COM")==0 || stem.compare(0,3,"LPT")==0));
}
inline bool ValidSaveSlot(const std::string& name) {
    return name.size()>4 && name.size()<=68 && !name.compare(name.size()-4,4,".sav") &&
           ValidSaveStem(name.substr(0,name.size()-4),true);
}
} // namespace Moho
