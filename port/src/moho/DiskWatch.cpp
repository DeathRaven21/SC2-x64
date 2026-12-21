#include "DiskWatch.h"
#include "gpg/Str.h"
#include "gpg/Time.h"
#include <algorithm>
#include <array>
#include <cstring>

namespace Moho {
namespace {
// FILE_NOTIFY_INFORMATION has three DWORDs followed by FileNameLength
// bytes of UTF-16. Offsets are relative to the start of the current record.
struct Change {
    uint32_t next,action,length;
};
static_assert(sizeof(Change)==12);

std::string FileName(const char* bytes,uint32_t length) {                         // 0x4806d0, 0x482860
    std::wstring text;
    text.reserve(length/2);
    for (uint32_t i=0;i+1<length;i+=2) {
        uint16_t ch;
        std::memcpy(&ch,bytes+i,2);
        text.push_back(wchar_t(ch));
    }
    return gpg::STR_WideToUtf8(text.c_str());
}
} // namespace

struct CDiskWatchService::Directory {
    CDiskWatchService& owner;
    std::vector<SDiskWatchEvent> pending;
    std::string path;
    std::array<uint32_t,1024> buffer{};
    std::unique_ptr<DiskWatchSource> source;

    Directory(CDiskWatchService& watch,const char* name)
        : owner(watch),path(gpg::STR_ChopLast(name,'/')) {                       // 0x47e670
        if (owner.mCalls.open) source=owner.mCalls.open(path.c_str());
        if (!source) return;
        if (owner.mCalls.log) owner.mCalls.log(name);
        Start();
    }
    ~Directory() { if (source) source->Cancel(); }                               // 0x47e770

    void Start() {                                                               // 0x47ee80
        if (!source->Start(buffer.data(),sizeof buffer)) source.reset();
    }

    void Collect(uint32_t count) {
        if (count>sizeof buffer) return;
        const char* cursor=reinterpret_cast<const char*>(buffer.data());
        std::vector<SDiskWatchEvent> changes;
        changes.reserve(3);
        while (count>=sizeof(Change)) {
            Change record;
            std::memcpy(&record,cursor,sizeof record);
            if (record.length>count-sizeof record) break;
            auto name=FileName(cursor+sizeof record,record.length);
            auto full=gpg::STR_Printf("%s\\%s",path.c_str(),name.c_str());
            const auto action=record.action<=5 ? record.action : 0u;
            const auto ticks=owner.mCalls.ticks();
            // Duplicates are coalesced only within this completed read.
            auto same=[&](const auto& e) { return e.path==full && e.action==action; };
            if (std::none_of(changes.begin(),changes.end(),same))
                changes.push_back({std::move(full),action,uint64_t(ticks)});
            if (!record.next || record.next>count || record.next<sizeof record+record.length) break;
            count-=record.next;
            cursor+=record.next;
        }
        pending.insert(pending.end(),changes.begin(),changes.end());
    }

    void Poll() {                                                                // 0x47e800
        while (source) {
            uint32_t bytes=0;
            const auto result=source->Check(bytes);
            if (result==DiskWatchSource::Result::Pending) break;
            if (result==DiskWatchSource::Result::Changed) Collect(bytes);
            Start();
        }
        // The x86 loop stays on the same record until its 250 ms delay has
        // expired. A sharing violation discards a modification at this point.
        while (!pending.empty()) {
            const auto& event=pending.front();
            if (owner.MillisecondsSince(int64_t(event.value))<250.0) {
                if (owner.mCalls.idle) owner.mCalls.idle();
                continue;
            }
            const char* file=event.path.c_str();
            if (event.action!=3 || !owner.mCalls.available || owner.mCalls.available(file)) {
                if (owner.mCalls.invalidate) owner.mCalls.invalidate(file);
                owner.mHost.Notify(event);
            }
            pending.erase(pending.begin());
        }
    }
};

bool CDiskWatchService::CheckAccess(DiskWatchCalls::AccessPolicy authorize) {
    // The original asks the process for three privileges. Hosts can supply
    // a policy for those requests. The default does not alter the token.
    if (!authorize) return false;
    bool ok=true;
    for (auto* name:{"SeBackupPrivilege","SeRestorePrivilege","SeChangeNotifyPrivilege"})
        if (!authorize(name)) ok=false;                                          // 0x47f8b0
    return ok;
}

CDiskWatchService::CDiskWatchService(DiskWatchCalls calls) : mCalls(calls) {
    if (!mCalls.ticks) mCalls.ticks=gpg::time::GetTicks;
    CheckAccess(mCalls.authorize);
}

CDiskWatchService::~CDiskWatchService() {
    while (!mDirectories.empty()) mDirectories.erase(mDirectories.begin());
}

bool CDiskWatchService::Add(const char* name) {
    if (!name) return false;
    std::lock_guard guard(mHost.mMutex);
    auto key=gpg::STR_ToLower(name);
    if (mDirectories.find(key)!=mDirectories.end()) return false;
    auto directory=std::make_shared<Directory>(*this,key.c_str());
    if (!directory->source) return false;
    return mDirectories.emplace(std::move(key),std::move(directory)).second;
}

bool CDiskWatchService::Remove(const char* name) {
    if (!name) return false;
    std::lock_guard guard(mHost.mMutex);
    return mDirectories.erase(gpg::STR_ToLower(name))!=0;
}

double CDiskWatchService::MillisecondsSince(int64_t start) const {
    return gpg::time::TicksToMilliseconds(int64_t(uint64_t(mCalls.ticks())-uint64_t(start)));
}

void CDiskWatchService::Poll() {
    std::lock_guard guard(mHost.mMutex);
    // A listener can unregister a watch during its own callback.
    for (auto i=mDirectories.begin();i!=mDirectories.end();) {
        const auto name=i->first;
        auto directory=i->second;
        directory->Poll();
        i=mDirectories.upper_bound(name);
    }
}

} // namespace Moho
