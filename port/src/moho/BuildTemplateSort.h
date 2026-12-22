#pragma once
#include "BuildTemplate.h"
#include "GameSort.h"

namespace Moho::detail {
struct TemplateOrder {
    // The executable branches on signed comparisons of the index.
    bool operator()(const BuildTemplate::Entry& a,const BuildTemplate::Entry& b) const {
        return (a.index^0x80000000u)<(b.index^0x80000000u);
    }
};

struct TemplateMoves {
    using Entry=BuildTemplate::Entry;
    static void Copy(Entry* dest,const Entry& value) {
        *dest=value;
        dest->QuietOffset();
    }
    static void Shift(Entry* first,Entry* last,Entry* dest) {                   // 0xa4a7a0
        while (first!=last) Copy(--dest,*--last);
    }
    // 0xa94490 uses x87 for the entry copied into ECX, then restores the
    // saved entry with MOVSS. Only the former quiets a signaling NaN.
    static void Swap(Entry* a,Entry* b,bool reverse=false) {
        if (a==b) return;
        if (reverse) std::swap(a,b);
        auto saved=*a;
        Copy(a,*b);
        *b=saved;
    }
};
using TemplateSorter=GameSorter<BuildTemplate::Entry*,TemplateOrder,TemplateMoves>;
} // namespace Moho::detail
