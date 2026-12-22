#pragma once
#include "SimFrame.h"
#include <deque>
#include <memory>
#include <stdexcept>

namespace Moho {
// The driver owns each frame until its recipient takes it. All access to
// the queue is serialized by the driver's command lock.
class SimFrameQueue {
public:
    using Frame=std::unique_ptr<SimFrame>;
    bool Empty() const { return mFrames.empty(); }                             // 0x86e810
    std::size_t Size() const { return mFrames.size(); }                        // 0x86e800
    const SimFrame& Front() const { return *mFrames.front(); }                 // 0x86f2b0
    void Push(Frame frame) {                                                   // 0x86e6a0
        if (!frame) throw std::invalid_argument("Null pointer in 'push_back()'");
        // Four pointer slots per block. The original grows the block map
        // when the last block starts, leaving room for a wrapped front.
        if (mFrames.size()>=4u*(0xfffffffu-1)) throw std::length_error("deque<T> too long");
        mFrames.push_back(std::move(frame));
    }
    Frame Pop() {                                                              // 0x86e720
        auto frame=std::move(mFrames.front());
        mFrames.pop_front();
        return frame;
    }
private:
    std::deque<Frame> mFrames;
};
} // namespace Moho
