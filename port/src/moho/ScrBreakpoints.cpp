#include "ScrBreakpoints.h"

namespace Moho {
namespace {
constexpr char Key[]="Options.Debug.Breakpoints";
}

void ScrBreakpoints::Refresh() {
    mEnabled=false;
    for (const auto& entry:mEntries) mEnabled|=entry.second;
}

bool ScrBreakpoints::AnyEnabled() const {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    return mEnabled;
}

std::size_t ScrBreakpoints::Size() const {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    return mEntries.size();
}

void ScrBreakpoints::Add(const ScrBreakpoint& point) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    if (mEntries.emplace(std::make_pair(point.mLine,point.mSource),point.mEnabled).second) {
        Refresh();
        Save();
    }
}

void ScrBreakpoints::Enable(const ScrBreakpoint& point,bool enabled) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    auto it=mEntries.find({point.mLine,point.mSource});
    if (it==mEntries.end()) return;
    it->second=enabled;
    Refresh();
    Save();
}

void ScrBreakpoints::EnableAll(bool enabled) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    for (auto& entry:mEntries) entry.second=enabled;
    Refresh();
    Save();
}

void ScrBreakpoints::Remove(const ScrBreakpoint& point) {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    if (mEntries.erase({point.mLine,point.mSource})) {
        Refresh();
        Save();
    }
}

void ScrBreakpoints::Clear() {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    mEntries.clear();
    Refresh();
    Save();
}

void ScrBreakpoints::ForSource(const std::string& source,std::vector<ScrBreakpoint>& out) const {
    out.clear();
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    // An all-disabled set yields no markers. Once any entry is enabled,
    // even one in a different file, this returns disabled markers as well.
    if (!mEnabled) return;
    for (const auto& [key,enabled]:mEntries) {
        if (key.second!=source) continue;
        out.emplace_back(key.second,key.first);
        out.back().mEnabled=enabled;
    }
}

void ScrBreakpoints::Load() {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    for (const auto& text:mOptions.ReadList(Key,{})) {
        ScrBreakpoint point(text);
        mEntries.emplace(std::make_pair(point.mLine,point.mSource),point.mEnabled);
    }
    Refresh();
}

void ScrBreakpoints::Save() const {
    std::lock_guard<std::recursive_mutex> lock(mMutex);
    std::vector<std::string> values;
    values.reserve(mEntries.size());
    for (const auto& [key,enabled]:mEntries) {
        ScrBreakpoint point(key.second,key.first);
        point.mEnabled=enabled;
        values.push_back(point.Format());
    }
    mOptions.WriteList(Key,values);
    if (mOptions.HasFile()) mOptions.Save();
}

} // namespace Moho
