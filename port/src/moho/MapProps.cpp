#include "MapProps.h"
#include "MapSection.h"
#include "BackgroundTask.h"
#include "DrawBounds.h"
#include "RotationMath.h"
#include "gpg/Stream.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include "../gpg/FloatMath.h"

namespace Moho {
SimInitialProp::SimInitialProp(std::string source,VTransform pose,float size,bool visible)
    : name(std::move(source)),transform(VTransform::Load(pose)),scale(gpg::LoadX87(size)),flag(visible) {}

// The generated vector copies also transfer the eight scalars through x87.
// In particular, these loads quiet signalling NaNs in a source transform.
SimInitialProp::SimInitialProp(const SimInitialProp& other)                       // 0xa87a60
    : SimInitialProp(other.name,other.transform,other.scale,other.flag) {}

SimInitialProp& SimInitialProp::operator=(const SimInitialProp& other) {          // 0xa87d60, 0xa87f70
    name=other.name;
    transform=VTransform::Load(other.transform);
    scale=gpg::LoadX87(other.scale);
    flag=other.flag;
    return *this;
}

bool IgnoreMapProp(unsigned index) {
    switch (WLD_IgnorePropsWhenLoading) {
        case 1: return !(index&3);
        case 2: return !(index&1);
        case 3: return (index&3)!=0;
        case 4: return true;
        default: return false;
    }
}

bool ReadMapProps(const MapSection& data,std::vector<SimInitialProp>& result) {
    if (!data.base || data.size<28 || data.Read(data.base)!=4) return false;
    unsigned count=data.Read(data.base+4);
    auto* records=data.Array(data.base+8,count,44);
    if (count && !records) return false;

    // The density option selects by the original file index, independent of
    // previous skips. The scalar-first pose is followed by a separate scale.
    std::vector<SimInitialProp> props(count);
    unsigned kept=0;
    for (unsigned i=0;i<count;++i) {
        if (IgnoreMapProp(i)) continue;
        auto* record=records+44*i;
        auto* name=data.String(record+32);
        if (!name) return false;
        auto& item=props[kept++];
        item.name=name;
        VTransform pose;
        std::memcpy(&pose,record,28);
        item.transform=VTransform::Load(pose);                                 // 0xa86530
        std::memcpy(&item.scale,record+28,4);
        item.scale=gpg::LoadX87(item.scale);
        item.flag=!(record[40]&1);
    }
    props.resize(kept);
    result.swap(props);
    return true;
}
// The stream variant stores a position, three basis vectors and three
// unused scale values. It has no per-prop visibility bit.
bool ReadMapProps(gpg::Stream& stream,std::vector<SimInitialProp>& props,
                  CBackgroundTaskControl& task) {
    std::uint32_t count=0;
    if (!stream.ReadUInt32(count)) return false;
    constexpr std::size_t limit=0x03ffffffu;                                  // 64 bytes on Win32
    if (count>limit) throw std::length_error("vector<T> too long");             // 0xa879a0
    if (count>props.capacity()) {
        auto capacity=props.capacity();
        if (capacity<=limit-capacity/2) capacity+=capacity/2;
        props.reserve(std::max<std::size_t>(capacity,count));
    }
    props.resize(count);
    unsigned kept=0;
    for (unsigned i=0;i<count;++i) {
        auto name=stream.ReadCString();
        float fields[15];
        for (float& value:fields)
            if (stream.ReadBlock(reinterpret_cast<char*>(&value),4)!=4) return false;
        VAxes3 axes;
        std::memcpy(&axes,fields+3,sizeof axes);
        auto q=draw::ToRotation(axes);
        // This inline path adds squared components Z first in float,
        // then uses an extended-precision square root before division.
        const float sum=q.z*q.z+q.y*q.y+q.x*q.x+q.w*q.w;
        const auto length=std::sqrt(static_cast<long double>(sum));
        if (length>1.e-6f) {
            const float factor=1.f/float(length);
            q={q.w*factor,q.x*factor,q.y*factor,q.z*factor};
        } else q={};
        if (!IgnoreMapProp(i))
            props[kept++]={std::move(name),{q,{fields[0],fields[1],fields[2]}},1.f,true};
        task.Checkpoint();
    }
    props.resize(kept);
    return true;
}

bool WriteMapProps(gpg::Stream& stream,const std::vector<SimInitialProp>& props) {
    stream.WriteUInt32(std::uint32_t(props.size()));
    auto scalar=[&](const float& v) { stream.WriteBlock(reinterpret_cast<const char*>(&v),4); };
    for (const auto& prop:props) {
        stream.WriteBlock(prop.name.c_str(),unsigned(prop.name.size()+1));
        const auto axes=draw::RotationAxes(prop.transform.rotation);
        for (int j=0;j<3;++j) scalar(prop.transform.position[j]);
        for (auto& row:axes.row) for (int j=0;j<3;++j) scalar(row[j]);
        for (int j=0;j<3;++j) scalar(1.f);
    }
    return true;
}
} // namespace Moho
