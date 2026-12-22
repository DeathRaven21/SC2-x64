#pragma once
#include "CustomAIOption.h"

namespace Moho::ui { struct Element; }
namespace Moho::UICustomAI {
// Both indexes borrow options from the menu. Multiple controls may route
// to the same option. Repeated reload names replace the prior binding.
struct OptionIndex {
    std::map<ui::Element*,AIOptionBase*> elements;                              // +0x38
    std::map<std::string,AIOptionBase*> requests;                               // +0x7c

    AIOptionBase*& ByElement(ui::Element* p) { return OptionSlot<8>(elements,p); } // 0xc3c0e0
    AIOptionBase*& ByRequest(const std::string& name) { return OptionSlot<32>(requests,name); }
    AIOptionBase* Find(ui::Element* p) const {                                 // 0xc3c1d0
        auto it=elements.find(p);
        return it==elements.end()?nullptr:it->second;
    }
    AIOptionBase* Find(const std::string& name) const {                         // 0xc3c3b0
        auto it=requests.find(name);
        return it==requests.end()?nullptr:it->second;
    }
    void Clear() { elements.clear();requests.clear(); }
};
} // namespace Moho::UICustomAI