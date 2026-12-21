#pragma once
#include "ScopedWeakPtr.h"
#include "STISnapshot.h"

namespace Moho {
class CAniPose;
struct STISceneRequest;
using QueuedEntityPose=std::pair<EntId,std::shared_ptr<CAniPose>>;

// The frame vectors and pose queue use the same insertion order as weak
// records. Their original slot widths, including x86 padding, set the limits.
constexpr std::size_t FrameSlotWidth(const SSTIEntityConstantData*) { return 0x10; }
constexpr std::size_t FrameSlotWidth(const STIEntityUpdate*) { return 0x128; }
constexpr std::size_t FrameSlotWidth(const EntId*) { return 4; }
constexpr std::size_t FrameSlotWidth(const std::pair<EntId,EntId>*) { return 8; } // 0x7d9c50
constexpr std::size_t FrameSlotWidth(const STISceneRequest*) { return 0x10; } // 0x7dbba0
constexpr std::size_t FrameSlotWidth(const QueuedEntityPose*) { return 0xc; }  // 0x76b8b0

template<class Record>
auto InsertFrameRecords(std::vector<Record>& v,std::size_t index,std::size_t count,
                        const Record& value) {                                 // 0x764410, 0x764630, 0x7649c0
    constexpr auto width=FrameSlotWidth(static_cast<const Record*>(nullptr));
    return InsertWeakRecords<0xffffffffu/width>(v,index,count,value);
}

template<class Record>
Record& AppendFrameRecord(std::vector<Record>& v,const Record& value) {        // 0x7625a0, 0x762600, 0x7626a0
    if (v.size()<v.capacity()) return v.emplace_back(value);
    return *InsertFrameRecords(v,v.size(),1,value);
}
} // namespace Moho
