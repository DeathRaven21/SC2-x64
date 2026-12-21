#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace Moho {

// Times are measured in microseconds. The original sample is 24 bytes
// because the timestamp is aligned to eight bytes.
struct NetSample {
    unsigned direction;  // 0 sent, 1 received
    uint64_t time;
    int bytes;
};
struct NetRate {
    float sent;
    float received;
};

struct NetStats {
    std::vector<NetSample> entries;
    uint64_t begin = 0;
    uint64_t end = 0;

    void Rates(std::vector<NetRate>& out,int count,uint64_t from,
               uint64_t to,uint64_t window) const;                           // 0x4a4c10
};

// Each producer appends in timestamp order. One slot is always empty.
class NetHistory {
public:
    void Record(unsigned direction,uint64_t time,int bytes);                  // 0x4a50b0
    NetStats GetStats(uint64_t now,uint64_t duration) const;                  // 0x4a5120
    void Clear() { mFirst=mNext=0; }                                         // 0x4a59a0
private:
    static constexpr unsigned Capacity = 4096;
    std::array<NetSample,Capacity> mSamples;
    unsigned mFirst = 0;
    unsigned mNext = 0;
};

} // namespace Moho
