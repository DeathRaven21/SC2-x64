#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace Moho {
class CLeaderboardHandle;

struct LeaderboardInfo {
    LeaderboardInfo()=default;
    explicit LeaderboardInfo(const char* name) : name(name) {}                 // 0xaff040
    LeaderboardInfo(const char* group,unsigned display,const char* suffix);    // 0xafef90

    // The game stores the original category pointer separately from the
    // assembled name. Category strings are borrowed from the owning catalog.
    const char* category=nullptr;
    std::string name;
    unsigned order=2,display=1,upload=2;
};

struct LeaderboardEntry {
    std::uint64_t user=0;                                                      // 0xaff180
    int rank=0,score=0,details=0;
};

// Pending result handles and the one-time update flags belong to the same
// profile. The provider outlives each handle it registers.
struct LeaderboardService {
    using ID=std::uint64_t;
    std::function<ID()> user;
    std::function<ID(const char*,unsigned,unsigned)> find;
    std::function<std::string(ID)> name;
    std::function<ID(ID,int,int,int)> download;
    std::function<void(ID,int,LeaderboardEntry&)> read;
    std::function<void(ID,unsigned,int)> write;
    std::function<void(CLeaderboardHandle&,unsigned,ID,bool)> listen;
    std::function<void(const std::string&)> log;
    bool bread=false,patch=false,extra=false,custom=false;
    bool dlcAvailable=false;
    std::string customName;
};

class CLeaderboardHandle {
public:
    using ID=LeaderboardService::ID;
    enum Result : unsigned { Find=0x450, Download=0x451 };
    explicit CLeaderboardHandle(LeaderboardService& owner) : service(owner) {} // 0xaff090
    ~CLeaderboardHandle();                                                    // 0xb0aba0
    CLeaderboardHandle(const CLeaderboardHandle&)=delete;
    CLeaderboardHandle& operator=(const CLeaderboardHandle&)=delete;

    void Request(const LeaderboardInfo&);                                     // 0xb0af20
    bool Ready() const { return ready; }                                      // 0xb0b060
    LeaderboardEntry Entry() const { return entry; }                          // 0xb0b070
    const char* Name() const { return info.name.c_str(); }                     // 0xb0b170
    void Write(int);                                                          // 0xb0b0a0
    void Increment();                                                         // 0xb0b0f0

    static unsigned ResultSize(Result kind) { return kind==Find?16:24; }       // 0xb0c2c0,0xb0c3d0
    ID Pending(Result kind) const { return kind==Find?finding:downloading; }
    ID Board() const { return board; }
    void Found(ID board,bool found);                                          // 0xb0c260
    void Found(ID board,bool found,bool error,ID call);                       // 0xb0c280
    void Scores(ID data,int count);                                           // 0xb0c370
    void Scores(ID data,int count,bool error,ID call);                        // 0xb0c390
private:
    LeaderboardService& service;
    LeaderboardInfo info;
    LeaderboardEntry entry;
    ID finding=0,downloading=0,board=0;
    bool ready=false;
    void Listen(Result,ID);                                                   // 0xb0c1e0,0xb0c2f0
    void OnFind(ID,bool,bool);                                                // 0xb0ac10
    void OnScores(ID,int);                                                    // 0xb0aca0
};
} // namespace Moho
