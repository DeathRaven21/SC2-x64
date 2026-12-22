#pragma once
#include "CustomAIEnums.h"
#include "UIMap.h"
#include <map>
#include <vector>

namespace Moho::UICustomAI {
using ui::CheckMapSize;
template<std::size_t bytes,class Map>
auto& OptionSlot(Map& items,const typename Map::key_type& key) {
    return ui::MapSlot<bytes>(items,key);
}

struct OptionRanges {
    OptionRanges()=default;                                                    // 0xc31dd0
    OptionRanges(const OptionRanges&);                                          // 0xc379e0
    OptionRanges(OptionRanges&&) noexcept=default;
    OptionRanges& operator=(const OptionRanges&)=default;
    OptionRanges& operator=(OptionRanges&&) noexcept=default;
    float minimum=0,maximum=0,value=0;
    std::map<ECustomAIDiff,float> defaults;
    void Set(float number);                                                     // 0xc31e60
    void SetBounds(float lo,float hi) { minimum=lo;maximum=hi; }                 // 0xc31e80
    void SetDefault(ECustomAIDiff level,float n) { OptionSlot<8>(defaults,level)=n; }         // 0xc31ea0
    float Default(ECustomAIDiff level) const;                                   // 0xc31ec0
};

struct OptionSelection {                                                       // 0xc31f00
    std::vector<std::string> names,values;
    std::string selected;
    std::map<ECustomAIDiff,int> defaults;
    void AddName(std::string name);                                             // 0xc32020
    void AddValue(std::string value);                                           // 0xc32090
    int FindValue(const std::string& value) const;                              // 0xc32100
    void Select(const std::string& name);                                       // 0xc321c0
    std::string Selected() const { return selected; }                           // 0xc32260
    int SelectedIndex() const;                                                  // 0xc322d0
    void SetDefault(ECustomAIDiff level,int index) { OptionSlot<8>(defaults,level)=index; }   // 0xc32320
    int Default(ECustomAIDiff level) const;                                     // 0xc32340
};
} // namespace Moho::UICustomAI