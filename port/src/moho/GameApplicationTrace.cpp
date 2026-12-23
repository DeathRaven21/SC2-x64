#include "GameApplicationTrace.h"
#include "GraphTable.h"
#include "gpg/Str.h"
#include <algorithm>
#include <array>

namespace Moho {
GameApplicationSites::GameApplicationSites() {
    starts.assign(9,entries.end());                                             // 0xca4080
}
unsigned GameApplicationSites::Bucket(std::uint32_t id) const {
    return graph_detail::Hash(int(id))&(BucketCount()-1);
}
GameApplicationSites::Iterator GameApplicationSites::Locate(unsigned bucket,std::uint32_t id) {
    auto where=starts[bucket+1];
    while (where!=starts[bucket] && *std::prev(where)>=id) --where;
    return where;
}
void GameApplicationSites::Mark(unsigned bucket,Iterator where,Iterator node) {
    // Empty buckets preceding this one share the same head.
    while (starts[bucket]==where) {
        starts[bucket]=node;
        if (!bucket) break;
        --bucket;
    }
}
void GameApplicationSites::Rehash(unsigned count) {
    starts.assign(std::size_t(count)+1,entries.end());
    while (entries.begin()!=starts[0]) {
        auto node=entries.begin();
        auto bucket=Bucket(*node);
        auto where=Locate(bucket,*node);
        entries.splice(where,entries,node);                                     // 0xca3a20
        Mark(bucket,where,node);
    }
}
bool GameApplicationSites::Insert(std::uint32_t id) {
    auto bucket=Bucket(id);
    auto where=Locate(bucket,id);
    if (where!=starts[bucket+1] && *where==id) return false;
    if (entries.size()>=0x3fffffffu) throw std::length_error("list<T> too long");
    auto node=entries.insert(where,id);
    Mark(bucket,where,node);
    unsigned count=BucketCount();
    if (Load()>MaxLoad && count<0x1fffffffu) {
        for (int n=0;n<3 && count<0x1fffffffu;++n) count*=2;
        Rehash(count);
    }
    return true;
}

GameApplicationTrace::GameApplicationTrace(Services services):host(std::move(services)) {}
GameApplicationTrace::~GameApplicationTrace() { Close(); }

bool GameApplicationTrace::Open(const char* path) {
    std::scoped_lock guard(lock);
    if (active || !host.open || !host.write || !host.open(path,"wb")) return false;
    Write(host.frequency?host.frequency():std::int64_t{});
    active=true;
    return true;
}

void GameApplicationTrace::Close() {
    std::scoped_lock guard(lock);
    if (!active) return;
    active=false;
    if (host.close) host.close();
}

void GameApplicationTrace::Record(std::uint32_t release,std::uint32_t bytes,std::uint32_t id) {
    std::scoped_lock guard(lock);
    // Formatting a first-seen site may itself allocate. Nested records are
    // suppressed until the current event and its terminating zero are out.
    if (!active || writing) return;
    struct End { bool& writing;~End() { writing=false; } } end{writing};
    writing=true;
    Write(host.thread?host.thread():0u);
    Write(host.now?host.now():std::int64_t{});
    Write(release);
    Write(bytes);
    Write(id);
    std::array<std::uint32_t,64> frames{};
    unsigned count=host.capture?host.capture(unsigned(frames.size()),frames.data()):0;
    for (unsigned i=0;i<std::min(count,unsigned(frames.size()));++i) {
        auto frame=frames[i];
        Write(frame);
        if (!sites.Insert(frame)) continue;
        StackSymbol info;
        std::string text;
        if (host.resolve && host.resolve(frame,info))
            text=gpg::STR_Printf("%s + %d bytes (%s(%d) + %d bytes)",info.name.c_str(),
                 int(info.displacement),info.file.c_str(),int(info.line),int(info.lineOffset));
        host.write(text.c_str(),text.size()+1);
    }
    Write(0u);
}
} // namespace Moho
