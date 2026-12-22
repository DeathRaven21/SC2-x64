#pragma once
#include "gpg/Geometry.h"
#include "../gpg/FloatMath.h"
#include "gpg/managed_fastvector.h"
#include <string>

namespace Moho {
class UserOrderContext;
// Placement belongs to the user view. A command takes a separate copy before
// issuing orders, since one of those orders can change the view's template.
struct BuildTemplate {
    struct Entry {
        gpg::Vector3 offset;
        unsigned index;
        std::string name;
        void QuietOffset() {
            offset={gpg::LoadX87(offset.x),gpg::LoadX87(offset.y),gpg::LoadX87(offset.z)};
        }
    };
    using Entries=gpg::managed_fastvector_n<Entry,16>;
    Entries mTemplate;                                                         // view +0x108
    float mWidth=0,mHeight=0;                                                  // +0x3d8, +0x3dc

    BuildTemplate()=default;
    // Taking the placement snapshot loads the two spacings through x87.
    // The setter receives their original bits on the stack.
    BuildTemplate(const BuildTemplate& other)                                    // 0xa8cdf0
        : mTemplate(other.mTemplate),mWidth(gpg::LoadX87(other.mWidth)),
          mHeight(gpg::LoadX87(other.mHeight)) { QuietOffsets(0); }
    BuildTemplate& operator=(const BuildTemplate& other) {                      // 0xa8ce20
        if (this!=&other) {
            mTemplate=other.mTemplate;                                          // 0xa90e20
            QuietOffsets(0);
            mWidth=other.mWidth;
            mHeight=other.mHeight;
        }
        return *this;
    }
    void Insert(std::size_t at,const Entry* first,const Entry* last) {           // 0xa47700
        if (at>mTemplate.size()) throw std::out_of_range("template insertion");
        if (first==last) return;
        const bool grow=std::size_t(last-first)>mTemplate.capacity()-mTemplate.size();
        mTemplate.InsertRange(mTemplate.begin()+at,first,last);
        QuietOffsets(grow?0:at);
    }
    void Add(const Entry& entry) { Insert(mTemplate.size(),&entry,&entry+1); } // 0xa47130
    void GenerateFromSelection(UserOrderContext&);                              // 0xa8ce90
    void Erase(std::size_t first,std::size_t last) {                           // 0xa91db0
        if (first>last || last>mTemplate.size()) throw std::out_of_range("template erase");
        if (first==last) return;
        mTemplate.EraseRange(mTemplate.begin()+first,mTemplate.begin()+last);
        QuietOffsets(first);
    }
    void ClearTemplate() {                                                      // 0xa8cd90
        mTemplate.ResetStorage();                                               // 0xa23040, 0xa230b0, 0xa23110
        mWidth=mHeight=0;
    }
private:
    void QuietOffsets(std::size_t first) {
        for (std::size_t i=first;i<mTemplate.size();++i) mTemplate[i].QuietOffset();
    }
};
void SortTemplate(BuildTemplate::Entries&);                                    // 0xa935b0
} // namespace Moho
