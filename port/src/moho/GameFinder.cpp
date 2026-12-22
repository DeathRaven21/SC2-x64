#include "GameFinder.h"
#include "gpg/Log.h"
#include <utility>

namespace Moho {
GameFinder::GameFinder(Services provider)
    :AsyncThreadedNetworkCall(std::move(provider.worker)),mProvider(std::move(provider)) {
    if (mProvider.watchData) mProvider.watchData(*this,true);
}
GameFinder::~GameFinder() {
    if (mProvider.watchData) mProvider.watchData(*this,false);
    Stop();
    if (mRequest && mProvider.watchList) mProvider.watchList(*this,mRequest,false);
}
void GameFinder::NameThread() { SetThreadName("GameFinder"); }
unsigned GameFinder::Listed() const { std::lock_guard lock(mMutex);return mListed; }
unsigned GameFinder::Pending() const { std::lock_guard lock(mMutex);return mPending; }
GameFinder::Id GameFinder::CurrentRequest() const { std::lock_guard lock(mMutex);return mRequest; }
void GameFinder::StartRequest() {
    std::lock_guard lock(mMutex);
    Start();
}
void GameFinder::Search(unsigned flags,unsigned distance) {
    if (Current()==Status::Running) Stop();
    std::lock_guard lock(mMutex);
    mFlags=flags;
    mDistance=distance;
    StartRequest();
}
void GameFinder::ResetResults() {
    std::lock_guard lock(mMutex);
    mReceived=false;
    mListed=0;
    mPending=0;
    mKnown.clear();
    mGames.clear();
}
void GameFinder::ClearResults() {
    if (Current()==Status::Running) Stop();
    std::lock_guard lock(mMutex);
    ResetResults();
}
void GameFinder::SetTerms(std::vector<std::string> terms) {
    std::lock_guard lock(mMutex);
    mTerms=std::move(terms);
}
std::vector<std::string> GameFinder::Terms() const {
    std::lock_guard lock(mMutex);
    return mTerms;
}
void GameFinder::ClearFilters() {
    if (Current()==Status::Running) Stop();
    std::lock_guard lock(mMutex);
    mFilters.clear();
    mTerms.clear();
}
void GameFinder::StringFilter(std::string key,std::string value) {
    std::lock_guard lock(mMutex);
    mFilters.emplace(std::move(key),Filter{Filter::String,std::move(value)});
}
void GameFinder::NumericFilter(std::string key,int value,int comparison) {
    std::lock_guard lock(mMutex);
    mFilters.emplace(std::move(key),Filter{Filter::Numeric,{},value,comparison});
}
void GameFinder::NearFilter(std::string key,int value) {
    std::lock_guard lock(mMutex);
    mFilters.emplace(std::move(key),Filter{Filter::Near,{},value});
}

void GameFinder::SetRequest(Id next) {
    if (mRequest && mProvider.watchList) mProvider.watchList(*this,mRequest,false);
    mRequest=next;
    if (mRequest && mProvider.watchList) mProvider.watchList(*this,mRequest,true);
}

void GameFinder::Execute() {
    std::lock_guard lock(mMutex);
    ResetResults();
    for (const auto& [key,f]:mFilters) {
        switch (f.kind) {
        case Filter::String:
            if (mProvider.stringFilter) mProvider.stringFilter(key,f.text,0);
            break;
        case Filter::Numeric:
            if (mProvider.numericFilter) mProvider.numericFilter(key,f.number,f.comparison);
            break;
        case Filter::Near:
            if (mProvider.nearFilter) mProvider.nearFilter(key,f.number);
            break;
        }
    }
    mFilters.clear();
    if (mProvider.resultLimit) mProvider.resultLimit(200);
    if (mProvider.distance) mProvider.distance(mDistance);
    auto user=mProvider.localUser?mProvider.localUser():0;
    if (mProvider.stringFilter) {
        mProvider.stringFilter("OwnerId",std::to_string(user),3);
        const bool enabled=mProvider.allowMultiplayer && mProvider.allowMultiplayer();
        mProvider.stringFilter("aucorum",enabled?"noimcl":"iamachtr",0);
        if (!mProvider.findMismatchedBuilds || !mProvider.findMismatchedBuilds())
            mProvider.stringFilter("BuildVersion","Supreme Commander v0.0.1040.000000",0);
    }
    SetRequest(mProvider.request?mProvider.request():0);
    mInterval=50;
    if (!mProvider.request) mStatus=Status::Failed;
}

void GameFinder::AcceptCount(unsigned count,bool failed) {
    if (failed) {
        mStatus=Status::Failed;
        return;
    }
    mPending=mTotal=count;
    mReceived=true;
}
void GameFinder::ListResult(Id request,unsigned count,bool failed) {
    std::lock_guard lock(mMutex);
    if (request!=mRequest) return;
    mRequest=0;
    AcceptCount(count,failed);
}
void GameFinder::ListResult(unsigned count) {
    std::lock_guard lock(mMutex);
    mRequest=0;
    AcceptCount(count,false);
}

void GameFinder::Poll() {
    if (mProvider.runCallbacks) mProvider.runCallbacks();
    std::lock_guard lock(mMutex);
    if (!mReceived) return;
    if (mPending) {
        // The list is consumed backwards, one entry per poll. Missing names
        // trigger a separate data request without holding up the next result.
        auto lobby=mProvider.at?mProvider.at(mPending-1):0;
        if (IsValidSteamId(lobby)) {
            mKnown.insert(lobby);
            if (mProvider.data && !mProvider.data(lobby,"name").empty()) AddLobby(lobby);
            else if (mProvider.requestData) mProvider.requestData(lobby);
        } else {
            gpg::LOG_Printf("Invalid lobby[%llu] returned by Steam. What does this mean?",
                            static_cast<unsigned long long>(lobby));
        }
        --mPending;
    }
    if (!mPending) mStatus=Status::Complete;
}
void GameFinder::Cancelled() {
    std::lock_guard lock(mMutex);
    mListed=0;
    mPending=0;
    mFilters.clear();
    mGames.clear();
    if (mDone) mDone(false);
}
void GameFinder::Completed() {
    std::lock_guard lock(mMutex);
    if (mDone) mDone(true);
}
} // namespace Moho
