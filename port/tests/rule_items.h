#pragma once
#include "rule_bindings.h"

namespace bindtest {
struct Items : Session {
    using Session::Session;
    template<class T> std::string Entries(const BlueprintIndex<T>& index) const {
        auto result=bpdata::U32(unsigned(index.size()));
        for (const auto& [key,value]:index) {
            Check(value && value->mSpec==rules.get());
            result+=bpdata::Text(key)+bpdata::U32(value->mBlueprintOrdinal);
        }
        return result;
    }
    std::string Catalog() const {
        auto count=rules->NextBlueprintOrdinal();
        auto result=bpdata::U32(unsigned(count));
        for (int i=0;i<count;++i) {
            auto obj=rules->AtOrdinal(i);
            Check(obj && obj->mSpec==rules.get());
            result+=Snapshot(obj);
        }
        return result+Global("__blueprints");
    }
};
} // namespace bindtest
