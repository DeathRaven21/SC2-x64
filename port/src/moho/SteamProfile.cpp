#include "SteamProfile.h"
#include <cstring>
#include <utility>

namespace Moho {
SteamProfileCallback::SteamProfileCallback(Event event,Watch watch,Handler handler)
    : mEvent(event),mWatch(std::move(watch)),mHandler(std::move(handler)) {
    if (mEvent!=Received) Register();
}

SteamProfileCallback::~SteamProfileCallback() {
    auto request=Pending();
    if ((request || mRegistered) && mWatch) mWatch(*this,request,false);
}

unsigned SteamProfileCallback::Size() const {
    if (mEvent==Received) return 24;
    if (mEvent==Stored) return 16;
    return 152;
}

void SteamProfileCallback::Set(Request request) {
    if (mEvent!=Received) return;
    if (auto old=Pending();old && mWatch) mWatch(*this,old,false);
    mRequest=request;
    if (request && mWatch) mWatch(*this,request,true);
}

void SteamProfileCallback::Register() {
    if (mEvent==Received || !mWatch || !mHandler) return;
    if (mRegistered) mWatch(*this,0,false);
    mRegistered=false;
    mWatch(*this,0,true);
    mRegistered=true;
}

void SteamProfileCallback::Run(const void* data) {
    if (mEvent==Received) mRequest=0;
    if (mHandler) mHandler(data,false);
}

void SteamProfileCallback::Run(const void* data,bool failed,Request request) {
    if (mEvent==Received && !mRequest.compare_exchange_strong(request,0)) return;
    if (mHandler) mHandler(data,mEvent==Received && failed);
}

SteamStatsResult::SteamStatsResult(const void* data) {
    if (!data) return;
    std::memcpy(&game,data,sizeof game);
    std::memcpy(&result,static_cast<const char*>(data)+8,sizeof result);
}

bool SteamProfileServices::CanRequest(bool checkEnabled) const {
    return (!checkEnabled || (enabled && enabled())) && hasStats && hasStats() && hasUser && hasUser()
        && loggedOn && loggedOn() && currentUser && request;
}
} // namespace Moho
