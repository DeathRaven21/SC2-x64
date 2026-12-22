#pragma once
#include "BackgroundTask.h"
#include <chrono>
#include <exception>
#include <thread>
#include <utility>

namespace Moho {
// Each auxiliary worker borrows data from the request. Complete cleanup
// before its owner can leave this function, including on cancellation.
class WldLoadTask {
    std::exception_ptr mError;
    CBackgroundTask mTask;
    bool mJoined=false;
public:
    template<class Work>
    WldLoadTask(const char* name,Work work)
        : mTask(name,[this,work=std::move(work)](CBackgroundTaskControl& task) {
            try {
                work(task);
                return true;
            } catch (const XBackgroundTaskAborted&) {
                throw;
            } catch (...) {
                mError=std::current_exception();
                return false;
            }
        }) { mTask.Start(); }

    ~WldLoadTask() {
        if (!mJoined) {
            mTask.Abort();
            mTask.StartAndWait();
        }
    }

    void Finish(const std::function<void(unsigned)>& wait) {
        for (;;) {
            auto status=mTask.Status();
            if (status==BackgroundStatus::Completed) break;
            if (status==BackgroundStatus::Aborted) throw XBackgroundTaskAborted();
            if (wait) wait(33);
            else std::this_thread::sleep_for(std::chrono::milliseconds(33));
        }
        mTask.StartAndWait();
        mJoined=true;
        if (mError) std::rethrow_exception(mError);
    }
};
} // namespace Moho
