#pragma once
#include "SimVectorCount.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Moho {
using SpecialFileNames=std::vector<std::string>;
using SpecialFileIndex=std::map<std::string,SpecialFileNames>;

// 0xacd970 limits insertion using the original 44-byte key/value pair.
inline void CheckSpecialFileCount(std::size_t count) {
    if (count>=0xffffffffu/44u-1) throw std::length_error("map/set<T> too long");
}

// 0xacd400. Create a profile entry only when a match was enumerated.
// The map orders profile names. A profile's files stay in device order.
inline void AddSpecialFile(SpecialFileIndex& files,const std::string& profile,std::string name) {
    auto it=files.lower_bound(profile);
    if (it==files.end() || profile<it->first) {
        CheckSpecialFileCount(files.size());
        it=files.emplace_hint(it,profile,SpecialFileNames{});
    }
    auto& names=it->second;
    SimVectorCount<28>(names.size()+1);
    names.push_back(std::move(name));
}
} // namespace Moho