#pragma once
#include "statvalues.h"
#include "bvser.h"
#include "../gameapplicationstats_fixture.h"

namespace appstats {
using bvser32::Word;
inline std::vector<Region> snapshot;
inline U cursor,offset;
// Supply only records from the private fixture. No process memory query.
inline U __stdcall RegionAt(U key,U* dst,U size) {
    Check(size==28 && offset==key && cursor<snapshot.size());
    auto region=snapshot[cursor++];
    dst[0]=key;
    dst[1]=region.allocation;
    dst[2]=0;
    dst[3]=region.bytes;
    dst[4]=region.state;
    dst[5]=dst[6]=0;
    offset+=region.bytes;
    return size;
}
inline void Prepare() {
    stats32::PrepareValues();
    SetImport(0x10c5344,reinterpret_cast<void*>(RegionAt));
}
inline void Select(std::vector<Region> regions) {
    snapshot=std::move(regions);
    offset=cursor=0;
}
inline void Dump(U index) {
    auto* n=stats32::Lookup(stats32::Get(),names[index],false);
    Check(n && Word(0x18f9620+index*4)==P(n));
    Item(n->mType,n->mMode,n->mValue,n->mString.c_str());
    if (!trial) stats32::SetMode(*n,1);
}
} // namespace appstats
