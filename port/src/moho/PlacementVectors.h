#pragma once
#include "ScopedWeakPtr.h"
#include "SimVectorCount.h"
#include <memory>

namespace Moho {
class RUnitBlueprint;
namespace draw {
// The placement renderer maintains parallel arrays of mesh instances and
// unit blueprints and a separate array of retained SCM resources. Both
// kinds of shared handle occupy eight bytes in the reference vectors.
template<class T> struct PlacementHandles {
    using Handle=std::shared_ptr<T>;
    std::vector<Handle> items;
    ~PlacementHandles() { Clear(); }                                         // 0xa54980, 0xa54de0
    void Clear() {
        for (auto& h:items) h.reset();                                       // 0xa57bb0, 0xa57b30
        items.clear();
    }
    void Reserve(std::size_t n) { items.reserve(SimVectorCount<8>(n)); }        // 0xa54e20
    void Insert(std::size_t at,std::size_t count,const Handle& value) {
        InsertWeakRecords<0x1fffffffu>(items,at,count,value);                 // 0xa55d30, 0xa56700
    }
    void Append(const Handle& value) {                                       // 0xa54a00, 0xa54f30
        if (items.size()<items.capacity()) items.push_back(value);
        else Insert(items.size(),1,value);
    }
    void Erase(std::size_t first,std::size_t last) {                          // 0xa55250, 0xa559d0
        if (first==last) return;
        auto tail=std::copy(items.begin()+last,items.end(),items.begin()+first);
        for (auto it=tail;it!=items.end();++it) it->reset();
        items.erase(tail,items.end());
    }
    void Resize(std::size_t n,Handle value={}) {                              // 0xa55160
        if (n>items.size()) Insert(items.size(),n-items.size(),value);
        else if (n<items.size()) Erase(n,items.size());
    }
};

using PlacementTypes=std::vector<const RUnitBlueprint*>;
inline void InsertPlacementTypes(PlacementTypes& v,std::size_t at,std::size_t count,
                                 const RUnitBlueprint* value) {              // 0xa56110
    InsertWeakRecords<0x3fffffffu>(v,at,count,value);
}
inline void ErasePlacementTypes(PlacementTypes& v,std::size_t first,std::size_t last) { // 0xa55480
    v.erase(v.begin()+first,v.begin()+last);
}
} // namespace draw
} // namespace Moho