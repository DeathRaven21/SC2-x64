#pragma once
#include "UIMap.h"
#include <map>
#include <string>
#include <utility>

namespace Moho {
struct OptionsKeyRows {
    struct Label { std::string binding,action; };                               // 0xc64870, 0xc648c0, 0xc64940
    std::multimap<int,Label> rows;
    auto Add(int position,Label label) {                                      // 0xc66c20, 0xc67a60
        // Multiple actions may share the same category and order.
        ui::CheckMapSize<60>(rows.size());
        return rows.emplace(position,std::move(label));
    }
};
} // namespace Moho
