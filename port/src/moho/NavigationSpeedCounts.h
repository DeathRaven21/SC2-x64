#pragma once
#include "../gpg/FloatMath.h"
#include <iterator>
#include <map>

namespace Moho::detail {
// 0xb40240 and 0xb40280 walk the float tree in different directions.
// An unordered lookup reaches the first entry. A direct duplicate insert
// reaches the last. A NaN inserted into an empty table stays its only key.
struct NavigationSpeedCounts {
    struct Less {
        bool operator()(float a,float b) const {
            if (std::isnan(a)) return !std::isnan(b);
            return a<b;
        }
    };
    using Table=std::map<float,unsigned,Less>;
    Table values;
    bool Unordered(float speed) const {
        return !values.empty() && (std::isnan(speed) || std::isnan(values.begin()->first));
    }
    Table::iterator Find(float speed) {
        return Unordered(speed) ? values.begin():values.find(speed);
    }
    Table::iterator Insert(float speed,unsigned count) {
        if (Unordered(speed)) return std::prev(values.end());
        return values.emplace(gpg::LoadX87(speed),count).first;
    }
    void Count(float speed) {
        auto it=Find(speed);
        if (it!=values.end()) ++it->second;
        else Insert(speed,1);
    }
};
} // namespace Moho::detail
