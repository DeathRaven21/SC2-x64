#include "NetStats.h"
#include <limits>
#include <stdexcept>

namespace Moho {

void NetHistory::Record(unsigned direction,uint64_t time,int bytes) {
    if (direction>1) throw std::invalid_argument("invalid network traffic direction");
    const unsigned next=(mNext+1)%Capacity;
    if (next==mFirst) mFirst=(mFirst+1)%Capacity;
    mSamples[mNext]={direction,time,bytes};                                  // 0x4a5620
    mNext=next;
}

NetStats NetHistory::GetStats(uint64_t now,uint64_t duration) const {
    NetStats result;
    result.begin=now-duration;
    result.end=now;
    const unsigned size=(mNext+Capacity-mFirst)%Capacity;
    auto sample=[&](unsigned i)->const NetSample& { return mSamples[(mFirst+i)%Capacity]; };

    // Search the ordered logical range, including when it spans the wrap.
    // The x86 code treats both the subtraction and the comparison as unsigned.
    unsigned first=0,last=size;
    while (first<last) {
        const unsigned mid=(first+last)/2;
        if (sample(mid).time<result.begin) first=mid+1;
        else last=mid;
    }
    result.entries.reserve(size-first);
    for (unsigned i=first;i<size;++i) result.entries.push_back(sample(i));
    return result;
}

void NetStats::Rates(std::vector<NetRate>& out,int count,uint64_t from,
                     uint64_t to,uint64_t window) const {
    if (count<=0) {
        out.clear();
        return;
    }
    out.resize(count);
    const uint64_t step=(to-from)/uint64_t(count);
    const float scale=window ? float(1000000.0L/static_cast<long double>(window))
                             : std::numeric_limits<float>::infinity();
    uint32_t bytes[2]={};
    auto sum=[&](const NetSample& entry)->uint32_t& {
        if (entry.direction>1) throw std::invalid_argument("invalid network traffic direction");
        return bytes[entry.direction];
    };

    // Each interval includes its lower timestamp and excludes the upper.
    // Use wrapping 32-bit sums, then interpret the result as signed for CVTSI2SS.
    auto first=entries.begin();
    while (first!=entries.end() && first->time<from-window) ++first;
    auto last=first;
    for (int i=0;i<count;++i) {
        const uint64_t t=from+uint64_t(i)*step;
        while (last!=entries.end() && last->time<t) {
            sum(*last)+=uint32_t(last->bytes);
            ++last;
        }
        while (first!=last && first->time<t-window) {
            sum(*first)-=uint32_t(first->bytes);
            ++first;
        }
        out[i]={float(int32_t(bytes[0]))*scale,float(int32_t(bytes[1]))*scale};
    }

    if (count<3) return;
    NetRate previous=out[0];
    const int unrolled=(count-2)/4*4;
    for (int i=1;i<count-1;++i) {
        const NetRate current=out[i],next=out[i+1];
        // 0x4a4ea0 unrolls four samples. Only the first lane and scalar
        // remainder add the previous sent rate before the current one.
        const bool prevFirst=i>unrolled || (i-1)%4==0;
        const float sent=prevFirst ? (next.sent+previous.sent)+current.sent
                                   : (next.sent+current.sent)+previous.sent;
        const float received=(next.received+current.received)+previous.received;
        out[i]={sent*(1.0f/3.0f),received*(1.0f/3.0f)};
        previous=current;
    }
}

} // namespace Moho
