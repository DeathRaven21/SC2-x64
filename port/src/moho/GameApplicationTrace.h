#pragma once
#include "Callstack.h"
#include "GraphBuckets.h"
#include <cstdint>
#include <functional>
#include <list>
#include <mutex>

namespace Moho {

// Call sites are the 32-bit identities used by the profiling stream.
// The host maps locations to identities and resolves their descriptions.
// The stream never contains a truncated native pointer.
class GameApplicationSites {
public:
    using List=std::list<std::uint32_t>;
    GameApplicationSites();                                                    // 0xca2a60, 0xca2e50
    ~GameApplicationSites()=default;                                           // 0xca2aa0
    GameApplicationSites(const GameApplicationSites&)=delete;
    GameApplicationSites& operator=(const GameApplicationSites&)=delete;
    bool Insert(std::uint32_t id);                                             // 0xca2b10, 0xca2f30
    unsigned Bucket(std::uint32_t id) const;                                   // 0xca3540
    unsigned BucketCount() const { return unsigned(starts.size()-1); }
    static constexpr unsigned MaxLoad=4;                                       // 0xca3530
    double Load() const { return double(entries.size())/double(BucketCount()); } // 0xca3500
    const List& Entries() const { return entries; }
private:
    using Iterator=List::iterator;
    List entries;
    GraphBuckets<Iterator> starts;                                              // 0x18f75f0
    void Rehash(unsigned count);                                               // 0xca35c0
    Iterator Locate(unsigned bucket,std::uint32_t id);
    void Mark(unsigned bucket,Iterator where,Iterator node);
};

class GameApplicationTrace {
public:
    struct Services {
        using Id=std::uint32_t;
        std::function<bool(const char* path,const char* mode)> open;
        std::function<void(const void*,std::size_t)> write;
        std::function<void()> close;
        std::function<Id()> thread;
        std::function<std::int64_t()> frequency,now;
        std::function<unsigned(unsigned maxFrames,Id* sites)> capture;
        std::function<bool(Id site,StackSymbol&)> resolve;
    };
    explicit GameApplicationTrace(Services);
    ~GameApplicationTrace();
    bool Open(const char* path);                                               // 0xc9ee10
    void Close();                                                              // 0xc9ede0
    void Record(std::uint32_t release,std::uint32_t bytes,std::uint32_t id);    // 0xc9eb20
    const GameApplicationSites& Sites() const { return sites; }
private:
    Services host;
    GameApplicationSites sites;
    std::recursive_mutex lock;
    bool active=false,writing=false;
    template<class T> void Write(T value) { host.write(&value,sizeof(value)); }
};
} // namespace Moho
