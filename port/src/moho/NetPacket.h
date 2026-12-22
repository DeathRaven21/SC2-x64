#pragma once
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>

namespace Moho {

// Wire layout is independent of the native size of a linked list node.
// Multi-byte fields on this little-endian target start at odd byte offsets.
template<uint32_t Version> struct NetPacket {
    enum Kind : uint8_t { Connect=0, Answer=1, Data=4, Ack=5, Ping=6, Disconnect=7 };
    static constexpr unsigned Header=15,Capacity=1200;
    static constexpr unsigned MaxData=Version==3 ? 1185 : 1183;               // 0x4b62f0, 0x4ac2d0
    static constexpr uint32_t Protocol=Version;
    using Ptr=std::unique_ptr<NetPacket>;

    int64_t time=0;
    int tries=0;
    unsigned size=0;
    std::array<char,Capacity> bytes{};

    template<class T> T Get(unsigned offset) const {
        T result;
        std::memcpy(&result,bytes.data()+offset,sizeof result);
        return result;
    }
    template<class T> void Put(unsigned offset,T value) {
        std::memcpy(bytes.data()+offset,&value,sizeof value);
    }
    uint8_t Type() const { return uint8_t(bytes[0]); }
    uint32_t Mask() const { return Get<uint32_t>(1); }
    uint16_t Sequence() const { return Get<uint16_t>(5); }
    uint16_t AckNumber() const { return Get<uint16_t>(7); }
    uint16_t DataNumber() const { return Get<uint16_t>(9); }
    uint16_t Expected() const { return Get<uint16_t>(11); }
    uint16_t Length() const { return Get<uint16_t>(13); }
    char* Payload() { return bytes.data()+Header; }
    const char* Payload() const { return bytes.data()+Header; }
};

using SteamPacket=NetPacket<14>;
using UDPPacket=NetPacket<3>;

// A cumulative acknowledgement stops just before expected. Bits 0..31
// refer to the next 32 packets beyond that gap, even across sequence wrap.
inline bool NetAcksData(uint16_t data,uint16_t expected,uint32_t mask) {
    int distance=int16_t(data-expected);
    return distance<0 || (distance>0 && distance<=32 && (mask&(1u<<(distance-1))));
}

// 0x4aec80..0x4aed9f. Both protocols use a 25-slot ring with one spare.
// The sorted element at count/2 is the upper median for even sample counts.
class NetLatencyWindow {
    std::array<float,25> mValues{};
    unsigned mFirst=0,mNext=0;
    static unsigned Next(unsigned i) { return (i+1)%25; }
    float Select(bool absolute,float center) const {
        std::array<float,24> temp{};
        unsigned n=0;
        for (unsigned i=mFirst;i!=mNext;i=Next(i))
            temp[n++]=absolute ? std::fabs(mValues[i]-center) : mValues[i];
        std::sort(temp.begin(),temp.begin()+n);
        return temp[n/2];
    }
public:
    void Push(float value) {
        mValues[mNext]=value;
        mNext=Next(mNext);
        if (mNext==mFirst) mFirst=Next(mFirst);
    }
    float Median() const { return Select(false,0.f); }
    float Maximum() const {                                                   // 0x86e820
        float maximum=-FLT_MAX;
        for (unsigned i=mFirst;i!=mNext;i=Next(i))
            if (mValues[i]>maximum) maximum=mValues[i];
        return maximum;
    }
    float Jitter(float median) const { return Select(true,median); }
    unsigned Size() const { return (mNext+25-mFirst)%25; }
    unsigned BeginIndex() const { return mFirst; }
    unsigned EndIndex() const { return mNext; }
    void Clear() { mFirst=mNext=0; }                                          // 0x4af120
};

// 0x4aba70 uses the single-precision product and rounds to the current
// mode before applying the two bounds, maximum first.
inline int64_t NetRetryDelay(float latency,int tries,float multiplier,int bias,int minimum,int maximum) {
    auto scale=int32_t(1u<<(unsigned(std::min(tries,3))&31));
    float base=latency*multiplier+float(bias);
    auto rounded=std::nearbyint(base*float(scale));
    int delay=rounded>=-2147483648.f && rounded<2147483648.f ? int(rounded) : INT32_MIN;
    return int64_t(std::max(std::min(delay,maximum),minimum))*1000;
}

// 0x4abb60 uses the single-precision factor at 0x133f1c8 in the x87
// product. A positive estimate leaves the stored baseline unchanged.
inline int NetBacklog(int& backlog,int64_t elapsedMicros,int maxSendRate) {
    if (!backlog) return 0;
    double sent=double(elapsedMicros)*maxSendRate*double(1.e-6f);
    double remaining=double(backlog)-sent;
    // The reference CRT helper at 0xf07940 falls back to FISTP qword
    // and returns the low word of the truncated integer in EAX.
    if (remaining>=-0x1p63 && remaining<0x1p63) {
        int32_t result=int32_t(uint32_t(int64_t(remaining)));
        if (result>0) return result;
    }
    backlog=0;
    return 0;
}

// Both transports keep up to twenty detached packets in FIFO order.
template<class Packet> class NetPacketPool {
    using Ptr=typename Packet::Ptr;
    std::array<Ptr,20> mFree{};
    unsigned mFirst=0,mCount=0;
public:
    Ptr Allocate() {
        if (!mCount) return std::make_unique<Packet>();
        auto packet=std::move(mFree[mFirst]);
        mFirst=(mFirst+1)%mFree.size();
        --mCount;
        return packet;
    }
    void Recycle(Ptr packet) {
        if (!packet || mCount==mFree.size()) return;
        mFree[(mFirst+mCount)%mFree.size()]=std::move(packet);
        ++mCount;
    }
    unsigned Size() const { return mCount; }
};

} // namespace Moho
