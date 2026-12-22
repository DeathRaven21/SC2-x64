#include "CameraClock.h"
#include "CameraImpl.h"
#include "GameTime.h"
#include "SimulationTime.h"
#include <utility>

namespace Moho {
double SystemTimeSource::Time() const { return GameSeconds(); }

GameTimeSource::GameTimeSource(Sample sample) : mSample(std::move(sample)) {}
double GameTimeSource::Time() const {
    if (!mSample) return 0;
    const auto frame=mSample();
    return (float(frame.tick)+frame.fraction)*SecondsPerTick;
}

void CameraImpl::InstallClocks(GameTimeSource::Sample sample) {                // 0x9bbd2e..0x9bbd86
    auto system=std::make_unique<SystemTimeSource>();
    auto game=std::make_unique<GameTimeSource>(std::move(sample));
    clocks[0]=std::move(system);
    clocks[1]=std::move(game);
}
double CameraImpl::MotionTime() const {
    if (tracking.clock) return tracking.clock();
    const auto& source=clocks[gameClock==1];
    return source?source->Time():tracking.elapsed;
}
} // namespace Moho
