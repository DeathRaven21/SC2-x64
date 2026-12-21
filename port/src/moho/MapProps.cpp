#include "MapProps.h"
#include "MapSection.h"
#include "../gpg/FloatMath.h"

namespace Moho {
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
} // namespace Moho
