#pragma once
#include "UIManager.h"
#include "SimVectorCount.h"
#include <algorithm>

namespace Moho::ui {
// The temporary queues in FlushEvents are vectors of borrowed handlers,
// grouped by client. Each x86 handler is four bytes, each list sixteen.
struct EventQueues {
    using List=std::vector<UIWindow::Handler>;
    std::vector<List> heads;
    void Reserve(std::size_t n) { heads.reserve(SimVectorCount<16>(n)); }       // 0xa4e950
    static void InsertHandler(List& v,std::size_t at,UIWindow::Handler h) {    // 0xa4f1b0
        if (v.size()==v.capacity()) v.reserve(SimVectorAppendCapacity<4>(v.size()));
        v.insert(v.begin()+at,h);
    }
    static void Assign(List& v,const List& source) {                           // 0xa4ff20
        if (&v==&source) return;
        if (SimVectorCount<4>(source.size())>v.capacity()) List(source).swap(v);
        else v.assign(source.begin(),source.end());
    }
    void Erase(std::size_t first,std::size_t last) {                          // 0xa4ed40
        if (first==last) return;
        // Unlike insertion the erase path assigns the surviving lists.
        // Each destination keeps any usable spare capacity.
        for (std::size_t i=last;i<heads.size();++i) Assign(heads[first++],heads[i]);
        heads.resize(first);
    }
    void Insert(std::size_t at,std::size_t count,const List& value) {           // 0xa4eda0
        if (!count) return;
        const auto old=heads.size(),cap=heads.capacity();
        constexpr std::size_t limit=0xffffffffu/16;
        if (SimVectorCount<16>(count)>limit-old) throw std::length_error("vector<T> too long");
        const auto size=old+count;
        if (size>cap) {
            EventQueues next;
            auto growth=cap+cap/2;
            next.Reserve(growth>limit ? size:std::max(growth,size));
            next.heads.resize(size);
            for (std::size_t i=at;i<at+count;++i) Assign(next.heads[i],value);
            for (std::size_t i=0;i<old;++i) next.heads[i<at?i:i+count].swap(heads[i]);
            heads.swap(next.heads);
        } else {
            List saved(value);
            heads.resize(size);
            for (auto i=old;i>at;--i) heads[i-1+count].swap(heads[i-1]);       // 0xa4f840
            for (std::size_t i=at;i<at+count;++i) Assign(heads[i],saved);
        }
    }
    void Resize(std::size_t count,const List& value={}) {                       // 0xa4e8d0
        if (count<heads.size()) Erase(count,heads.size());
        else if (count>heads.size()) Insert(heads.size(),count-heads.size(),value);
    }
};
} // namespace Moho::ui