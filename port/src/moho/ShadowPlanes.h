#pragma once
#include "Frustum.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <vector>

namespace Moho::draw::shadow {
using Planes=std::vector<gpg::Plane>;
template<class T> using Casters=gpg::fastvector_n<const T*,1>;

// The plane vector uses a different growth rule from the two caster lists.
// Each relocated plane passes through four float loads on the x87.
inline gpg::Plane CopyPlane(const gpg::Plane& p) {
    const auto& n=p.normal;
    return {{gpg::LoadX87(n.x),gpg::LoadX87(n.y),gpg::LoadX87(n.z)},gpg::LoadX87(p.distance)};
}
inline void InsertPlane(Planes& planes,std::size_t index,gpg::Plane value) {  // 0xa10190
    if (index>planes.size()) throw std::out_of_range("shadow plane index");
    std::size_t first=index;
    if (planes.size()==planes.capacity()) {
        planes.reserve(SimVectorAppendCapacity<16>(planes.size()));
        first=0;
    }
    planes.insert(planes.begin()+index,value);
    for (auto i=first;i<planes.size();++i) planes[i]=CopyPlane(planes[i]);
}

inline void SetVolume(Frustum& volume,const Planes& planes) {                   // 0xa11e30
    volume.Reset();
    volume.planes.resize(planes.size(),{});
    std::copy(planes.begin(),planes.end(),volume.planes.begin());
    volume.Rebuild();
}

template<class T> void AppendCaster(Casters<T>& list,const T* item) {         // 0xa0f6a0
    list.InsertRange(list.end(),&item,&item+1);
}
} // namespace Moho::draw::shadow
