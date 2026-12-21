#pragma once
#include "ScrBreakpoint.h"
#include <map>
#include <mutex>
#include <utility>
#include <vector>

namespace Moho {

// Narrow preference service used by Options.Debug.Breakpoints. A host
// without a backing file still receives all updates in memory.
struct ScrBreakpointPreferences {
    virtual ~ScrBreakpointPreferences()=default;
    virtual std::vector<std::string> ReadList(const std::string& key,
        const std::vector<std::string>& fallback)=0;
    virtual void WriteList(const std::string& key,const std::vector<std::string>& values)=0;
    virtual bool HasFile() const=0;
    virtual void Save()=0;
};

class ScrBreakpoints {
public:
    explicit ScrBreakpoints(ScrBreakpointPreferences& options) : mOptions(options) {}

    void Add(const ScrBreakpoint&);                                             // 0x4e8dc0
    void Enable(const ScrBreakpoint&,bool);                                     // 0x4e8e50
    void EnableAll(bool);                                                       // 0x4e8ee0
    void Remove(const ScrBreakpoint&);                                          // 0x4e8fc0
    void Clear();                                                               // 0x4e9050
    void ForSource(const std::string&,std::vector<ScrBreakpoint>& out) const;   // 0x4e9100
    void Load();                                                                // 0x4e9e70
    void Save() const;                                                          // 0x4ea040
    bool AnyEnabled() const;
    std::size_t Size() const;

private:
    void Refresh();                                                             // 0x4e8d80
    ScrBreakpointPreferences& mOptions;
    mutable std::recursive_mutex mMutex;
    // The comparator sorts by signed line first and ignores enabled state.
    std::map<std::pair<int,std::string>,bool> mEntries;
    bool mEnabled=false;
};

} // namespace Moho
