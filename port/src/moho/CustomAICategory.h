#pragma once
#include "CustomAIOption.h"
#include "SimVectorCount.h"
#include <vector>

namespace Moho::UICustomAI {
struct CategoryControls;
using OptionList=std::vector<AIOptionBase*>;

inline void InsertOption(OptionList& options,std::size_t position,AIOptionBase* item) {
    if (options.size()==options.capacity())
        options.reserve(SimVectorAppendCapacity<4>(options.size()));
    options.insert(options.begin()+position,item);                              // 0xc3f3f0
}
inline void AddOption(OptionList& options,AIOptionBase* item) {                // 0xc3bf10
    InsertOption(options,options.size(),item);
}

// The category owns the name and pointer storage. The menu releases the
// individual options and controls before clearing its categories.
struct OptionCategory {
    std::string name;
    OptionList options;
    CategoryControls* controls=nullptr;

    OptionCategory()=default;                                                   // 0xc32420
    OptionCategory(const OptionCategory&)=default;                               // 0xc375b0
    OptionCategory& operator=(const OptionCategory&)=default;
};
using Categories=std::vector<OptionCategory>;

inline void InsertCategory(Categories& categories,std::size_t position,const OptionCategory& item) {
    if (categories.size()==categories.capacity()) {                             // 0xc3f6f0
        // Copy each nested pointer range at its live size. The input may
        // itself be in the vector and stays valid until the swap.
        Categories next;
        next.reserve(SimVectorAppendCapacity<48>(categories.size()));
        auto split=categories.begin()+position;
        next.insert(next.end(),categories.begin(),split);
        next.push_back(item);
        next.insert(next.end(),split,categories.end());
        categories.swap(next);
    } else {
        categories.insert(categories.begin()+position,item);
    }
}
inline void AddCategory(Categories& categories,const OptionCategory& item) {   // 0xc3bfe0
    InsertCategory(categories,categories.size(),item);
}
} // namespace Moho::UICustomAI