#pragma once
#include "gpg/Geometry.h"
#include "gpg/managed_fastvector.h"
#include <string>

namespace Moho {
// Placement belongs to the user view. A command takes a separate copy before
// issuing orders, since one of those orders can change the view's template.
struct BuildTemplate {
    struct Entry {
        gpg::Vector3 offset;
        unsigned index;
        std::string name;
    };
    using Entries=gpg::managed_fastvector_n<Entry,16>;
    Entries mTemplate;                                                         // view +0x108
    float mWidth=0,mHeight=0;                                                  // +0x3d8, +0x3dc

    void Add(const Entry& entry) {
        mTemplate.InsertRange(mTemplate.end(),&entry,&entry+1);
    }
    void ClearTemplate() {                                                      // 0xa8cd90
        mTemplate.ResetStorage();                                               // 0xa23040, 0xa230b0, 0xa23110
        mWidth=mHeight=0;
    }
};
void SortTemplate(BuildTemplate::Entries&);                                    // 0xa935b0
} // namespace Moho
