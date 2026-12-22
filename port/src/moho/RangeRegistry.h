#pragma once
#include "RangeExtractor.h"
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

namespace Moho {
class RangeRegistry {
public:
    using Entries=std::map<std::string,std::unique_ptr<RangeExtractor>>;

    RangeRegistry();                                                           // 0x9efa60
    ~RangeRegistry();                                                          // 0x9f0060
    static const RangeRegistry& Get();                                         // 0x1088a70
    const RangeExtractor* Find(const std::string&) const;                      // 0x9f0100
    const Entries& All() const { return entries; }

    static void CheckSize(std::size_t size) {                                  // 0x9f4a40
        if (size>=0x7fffffeu) throw std::length_error("map/set<T> too long");
    }
    static std::unique_ptr<RangeExtractor>& Slot(Entries&,const std::string&);   // 0x9f2ff0
private:
    Entries entries;
};
} // namespace Moho
