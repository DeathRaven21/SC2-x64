#include "../moho/MovieAudioPump.h"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <thread>
#include <system_error>
#include <utility>

namespace Moho {
namespace {
class MoviePump final : public MovieAudioPump {
    std::thread mThread;
    std::atomic<bool> mStop{false};
public:
    ~MoviePump() override { Stop(); }
    bool Start(int priority,unsigned delay,std::function<void()> tick) override {
        Stop();
        mStop=false;
        try {
            mThread=std::thread([this,priority,delay,tick=std::move(tick)] {
                SetThreadPriority(GetCurrentThread(),priority);
                while (!mStop) {
                    tick();
                    Sleep(delay);
                }
            });
        } catch (const std::system_error&) { return false; }
        return true;
    }
    void Stop() override {
        mStop=true;
        if (mThread.joinable()) mThread.join();
    }
};
} // namespace
std::unique_ptr<MovieAudioPump> MovieAudioPump::Create() { return std::make_unique<MoviePump>(); }
} // namespace Moho
