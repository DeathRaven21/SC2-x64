#pragma once
#include "UIMap.h"
#include "gpg/ByteString.h"
#include <set>
#include <utility>

namespace Moho {
// Distinct localized changes are announced in byte order, even when
// several restriction keys translate to the same string.
using ExclusionMessages=std::set<gpg::ByteString>;
inline auto AddExclusionMessage(ExclusionMessages& messages,gpg::ByteString message) { // 0xc6c870
    auto it=messages.lower_bound(message);
    if (it!=messages.end() && !(message<*it)) return std::make_pair(it,false);
    ui::CheckMapSize<4>(messages.size());                                      // 0xc6ca80
    return std::make_pair(messages.emplace_hint(it,std::move(message)),true);
}
} // namespace Moho
