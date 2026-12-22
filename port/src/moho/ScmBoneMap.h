#pragma once
#include "ScmResource.h"
#include <algorithm>
#include <cstring>

namespace Moho {
// SCM upload retains the first-use order of weighted bones. Secondary
// levels use the first case-sensitive match in the primary skeleton.
template<class Visit>
void MapUsedBones(const RScmResource& geometry,const RScmResource* primary,Visit visit) {
    const auto& used=geometry.UsedBones();
    if (!primary || primary==&geometry) {
        for (std::size_t i=0;i<used.size();++i) visit(i,used[i]);
        return;
    }
    auto names=geometry.BoneNames();
    auto skeleton=primary->BoneNames();
    for (std::size_t i=0;i<used.size();++i) {
        auto name=names[used[i]];
        auto match=std::find_if(skeleton.begin(),skeleton.end(),[name](const char* p) {
            return std::strcmp(p,name)==0;                                     // 0x9ee330
        });
        visit(i,match==skeleton.end()?0u:unsigned(match-skeleton.begin()));
    }
}
} // namespace Moho
