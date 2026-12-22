#pragma once
#include <functional>

namespace Moho {
struct ITimeSource {
    virtual double Time() const=0;
    virtual ~ITimeSource()=default;                                           // 0x9b9430
};
struct SystemTimeSource final : ITimeSource {
    double Time() const override;                                              // 0x51b820
};
struct GameTimeSource final : ITimeSource {
    struct Frame {
        int tick;
        float fraction;
    };
    // Read both session fields together. A camera can outlive its session.
    using Sample=std::function<Frame()>;
    explicit GameTimeSource(Sample);
    double Time() const override;                                              // 0x9b97b0
private:
    Sample mSample;
};
} // namespace Moho
