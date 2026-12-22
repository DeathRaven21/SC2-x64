#pragma once
#include <cstddef>
#include <deque>
#include <stdexcept>

namespace Moho {
class INetConnection;

// Poll collects expired peers before disconnecting them. Disconnect callbacks
// can mutate the live pending list. Keep its original four-pointer block
// accounting even when the native deque uses a different block size.
class GSMDeferredPeers {
public:
    bool empty() const { return mPeers.empty(); }
    std::size_t size() const { return mPeers.size(); }
    INetConnection* front() const { return mPeers.front(); }                 // 0xaf5aa0
    void push_back(INetConnection* peer) {                                   // 0xaf3ba0
        const auto n=static_cast<unsigned>(mPeers.size());
        unsigned blocks=mBlocks;
        if ((mFirst+n)%4==0 && blocks<=(n+4)/4) blocks=Grow(blocks);
        mPeers.push_back(peer);
        mBlocks=blocks;
    }
    void pop_front() {                                                     // 0xaf2550
        if (empty()) return;
        mPeers.pop_front();
        if (++mFirst==4*mBlocks || empty()) mFirst=0;
    }
    void clear() {                                                         // 0xaf3c20
        mPeers.clear();
        mBlocks=mFirst=0;
    }
    unsigned BlockCount() const { return mBlocks; }
    unsigned FirstOffset() const { return mFirst; }
    static unsigned Grow(unsigned blocks) {                                 // 0xaf4e60
        constexpr unsigned limit=0x0fffffff;
        if (blocks>=limit) throw std::length_error("deque<T> too long");     // 0xaf5900
        const unsigned extra=blocks/2<8?8:blocks/2;
        return blocks+(extra<=limit-blocks?extra:1);
    }

private:
    std::deque<INetConnection*> mPeers;
    unsigned mBlocks=0,mFirst=0;
};
} // namespace Moho
