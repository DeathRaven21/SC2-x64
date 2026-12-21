#pragma once
#include "DiskWatchListener.h"
#include <map>
#include <memory>

namespace Moho {

// Exactly one outstanding directory read per source. The caller keeps the
// aligned buffer alive until a result is returned or Cancel has finished.
struct DiskWatchSource {
    enum class Result { Changed, Pending, Failed };
    virtual ~DiskWatchSource()=default;
    virtual bool Start(void* destination,uint32_t capacity)=0;
    virtual Result Check(uint32_t& bytes)=0;
    virtual void Cancel()=0;
};

struct DiskWatchCalls {
    using AccessPolicy=bool (*)(const char*);
    std::unique_ptr<DiskWatchSource> (*open)(const char*)=nullptr;
    bool (*available)(const char*)=nullptr;
    void (*invalidate)(const char*)=nullptr;
    void (*log)(const char*)=nullptr;
    int64_t (*ticks)()=nullptr;
    void (*idle)()=nullptr;
    AccessPolicy authorize=nullptr;
    static DiskWatchCalls System();
};

class CDiskWatchService {
public:
    explicit CDiskWatchService(DiskWatchCalls);                                  // 0x47eed0
    ~CDiskWatchService();                                                         // 0x47efd0
    CDiskWatchService(const CDiskWatchService&)=delete;
    CDiskWatchService& operator=(const CDiskWatchService&)=delete;
    static CDiskWatchService& Instance();                                         // 0x47f950
    static bool CheckAccess(DiskWatchCalls::AccessPolicy);                         // 0x47f6d0

    CDiskWatchHost& Host() { return mHost; }
    bool Add(const char* directory);                                             // 0x47f230
    bool Remove(const char* directory);                                          // 0x47f540
    void Poll();                                                                 // 0x47f0b0
    double MillisecondsSince(int64_t start) const;                               // 0x482800
private:
    struct Directory;
    DiskWatchCalls mCalls;
    CDiskWatchHost mHost;
    std::map<std::string,std::shared_ptr<Directory>> mDirectories;
};

} // namespace Moho
