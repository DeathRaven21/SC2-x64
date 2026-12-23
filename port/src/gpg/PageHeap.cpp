#include "gpg/PageHeap.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace gpg {
namespace {
using Byte=std::byte;
constexpr std::size_t page=PageHeap::PageSize;
constexpr std::size_t reservation=512u*1024*1024;
constexpr std::size_t cacheLimit=2u*1024*1024;
constexpr unsigned batch=16;
constexpr unsigned sizes[]={
    4,8,12,16,20,24,28,32,40,48,56,64,80,96,112,128,160,192,224,256,320,384,
    448,512,640,768,896,1024,1280,1536,1792,2048,2560,3072,3584,4096,5120,
    6144,7168,8192,10240,12288,14336,16384
};
static_assert(std::size(sizes)==PageHeap::ClassCount);
constexpr unsigned descriptor=8,threadState=24;
static_assert(sizes[descriptor]==40 && sizes[threadState]==640);
constexpr std::size_t maximum=std::numeric_limits<std::size_t>::max();
std::size_t Pages(std::size_t n) { return n/page+(n%page!=0); }

// A four-byte block can't hold a native pointer. Keep the free links
// alongside their span, preserving the original LIFO order and low mark.
struct Bin {
    std::vector<Byte*> blocks;
    std::size_t low=0;
    void Push(Byte* p) { blocks.push_back(p); }
    void PushRange(Byte* p,std::size_t n,unsigned stride) {                     // 0xbbc040
        blocks.reserve(blocks.size()+n);
        for (std::size_t i=0;i<n;++i) Push(p+i*stride);
    }
    Byte* Pop() {
        if (blocks.empty()) return nullptr;
        auto p=blocks.back();
        blocks.pop_back();
        low=std::min(low,blocks.size());
        return p;
    }
};

struct Span;
struct Region {
    Byte* base;
    std::vector<Span*> pages;
    std::size_t provided=0;
    explicit Region(std::size_t n)
        : base(nullptr),pages(n) {
        base=static_cast<Byte*>(VirtualAlloc(nullptr,n*page,MEM_RESERVE,PAGE_READWRITE));
    }
    ~Region() { if (base) VirtualFree(base,0,MEM_RELEASE); }
    bool Contains(const void* p) const {
        auto offset=reinterpret_cast<std::uintptr_t>(p)-reinterpret_cast<std::uintptr_t>(base);
        return offset/page<provided;
    }
    Span* At(const Byte* p) const {
        return Contains(p)?pages[(p-base)/page]:nullptr;
    }
    void Mark(Byte* p,std::size_t n,Span* owner) {
        std::fill_n(pages.begin()+(p-base)/page,n,owner);
    }
};

struct Span {
    enum Kind { Idle, Small, Large } kind=Idle;
    Region* region=nullptr;
    Byte* token=nullptr;
    Byte* first=nullptr;
    std::size_t pages=0;
    unsigned index=0;
    Bin free;
    Span* next=nullptr;
    Span** link=nullptr;
    void Insert(Span*& head) {
        next=head;
        if (head) head->link=&next;
        link=&head;
        head=this;
    }
    void Remove() {                                                           // 0xbbcb00
        if (next) next->link=link;
        *link=next;
        next=nullptr;
        link=nullptr;
    }
    void Queue(Span*& head) {                                                  // 0xbbc450
        auto** at=&head;
        if (pages>=256) while (*at && (*at)->pages<pages) at=&(*at)->next;
        Insert(*at);
    }
};

struct Heap;
struct Cache {
    std::array<Bin,PageHeap::ClassCount> bins;
    std::size_t bytes=0;
    Byte* token=nullptr;
    bool detached=false;
    ~Cache();
};

struct Heap {
    std::recursive_mutex lock;
    std::atomic<PageHeap::Observer> observer{nullptr};
    PageHeap::Statistics stats{};
    std::vector<std::unique_ptr<Region>> regions;
    std::map<Byte*,Span> descriptors;
    Span* idle[256]{};
    Span* available[PageHeap::ClassCount]{};
    Span* full[PageHeap::ClassCount]{};
    Span* large=nullptr;
    Byte* spare=nullptr;

    Heap() {                                                                   // 0xbbc560
        if (Reserve(reservation/page)) spare=One(descriptor,true);
    }
    Region* Reserve(std::size_t pages) {
        if (!pages || pages>maximum/page) return nullptr;
        auto r=std::make_unique<Region>(pages);
        if (!r->base) return nullptr;
        regions.push_back(std::move(r));
        stats.reserved+=pages*page;
        return regions.back().get();
    }
    Span* Find(const void* p) const {
        for (auto& r:regions)
            if (auto* s=r->At(static_cast<const Byte*>(p))) return s;
        return nullptr;
    }
    Span& Create(Byte* token,Region& region,Byte* start,std::size_t pages) {      // 0xbbbfa0
        auto& s=descriptors.try_emplace(token).first->second;
        s.token=token;s.region=&region;s.first=start;s.pages=pages;
        region.Mark(start,pages,&s);
        return s;
    }
    bool Grow(std::size_t);
    Span* Commit(std::size_t,bool);
    void Split(Span&,std::size_t);
    void Return(Span&);
    void Refill(Bin&,unsigned,unsigned,bool);
    Byte* One(unsigned,bool);
    void Release(Byte*,unsigned);
    void Flush(Cache&,bool);
    void* Large(std::size_t);
};

Heap& Global() {
    static Heap heap;
    return heap;
}

bool Heap::Grow(std::size_t need) {                                             // 0xbbbae0
    Byte* meta=One(descriptor,false);
    if (!meta) ++need;
    std::size_t pages=stats.provided ? std::min<std::size_t>(stats.provided/page,8192):16384;
    pages=std::max(pages,need);
    Region* r=regions.empty()?nullptr:regions.front().get();
    if (!r || pages>r->pages.size()-r->provided) {
        while (!(r=Reserve(pages)) && pages>need) pages=std::max(need,pages/2);
        if (!r) {
            if (meta) Release(meta,descriptor);
            return false;
        }
    }
    auto* start=r->base+r->provided*page;
    r->provided+=pages;
    stats.provided+=pages*page;
    if (meta) {
        Return(Create(meta,*r,start,pages));
        return true;
    }

    // The first descriptor comes from the last slot of its own page.
    // Its charge remains in the initial page's available-byte count.
    if (!VirtualAlloc(start,page,MEM_COMMIT,PAGE_READWRITE)) {
        r->provided-=pages;stats.provided-=pages*page;
        return false;
    }
    auto size=sizes[descriptor];
    meta=start+(page/size-1)*size;
    auto& s=Create(meta,*r,start,pages);
    s.kind=Span::Small;s.index=descriptor;
    s.free.PushRange(start,page/size-1,size);
    s.Insert(available[descriptor]);
    stats.committed+=page;
    stats.available+=page;
    Split(s,1);
    return true;
}

Span* Heap::Commit(std::size_t n,bool grow) {                                   // 0xbbbd60
    for (;;) {
        for (auto i=PageHeap::FreeBin(n);i<std::size(idle);++i) {
            auto* s=idle[i];
            while (s && s->pages<n) s=s->next;
            if (!s) continue;
            if (!VirtualAlloc(s->first,n*page,MEM_COMMIT,PAGE_READWRITE)) return nullptr;
            s->Remove();
            stats.committed+=n*page;
            return s;
        }
        if (!grow || !Grow(n)) return nullptr;
        grow=false;
    }
}

void Heap::Split(Span& s,std::size_t n) {                                      // 0xbbbee0
    if (s.pages<=n) return;
    Byte* meta=One(descriptor,false);
    if (!meta) meta=std::exchange(spare,nullptr);
    if (!meta) throw std::bad_alloc();
    auto& rest=Create(meta,*s.region,s.first+n*page,s.pages-n);
    rest.Queue(idle[PageHeap::FreeBin(rest.pages)]);
    s.pages=n;
    if (!spare) spare=One(descriptor,true);
}

void Heap::Return(Span& s) {                                                   // 0xbbc350
    VirtualFree(s.first,s.pages*page,MEM_DECOMMIT);
    s.kind=Span::Idle;
    auto& r=*s.region;
    Byte* tokens[2]{};
    auto merge=[&](Span* other,unsigned i) {
        if (!other || other->kind!=Span::Idle) return;
        other->Remove();
        tokens[i]=other->token;
        s.pages+=other->pages;
        r.Mark(other->first,other->pages,&s);
        if (i==1) s.first=other->first;
    };
    merge(r.At(s.first+s.pages*page),0);
    if (s.first!=r.base) merge(r.At(s.first-page),1);
    s.Queue(idle[PageHeap::FreeBin(s.pages)]);
    for (auto* token:tokens) if (token) {
        descriptors.erase(token);
        Release(token,descriptor);
    }
}

void Heap::Refill(Bin& dest,unsigned index,unsigned count,bool grow) {            // 0xbbc070
    const unsigned size=sizes[index];
    while (count) {
        while (auto* s=available[index]) {
            while (auto* p=s->free.Pop()) {
                dest.Push(p);
                stats.available-=size;stats.used+=size;
                if (!--count) return;
            }
            s->Remove();
            s->Insert(full[index]);
        }
        auto pages=Pages(size*32u);
        auto* s=Commit(pages,grow);
        if (!s) return;
        s->kind=Span::Small;s->index=index;
        s->free.blocks.clear();s->free.low=0;
        auto bytes=pages*page;
        auto n=std::min<std::size_t>(count,bytes/size);
        dest.PushRange(s->first,n,size);
        s->free.PushRange(s->first+n*size,bytes/size-n,size);
        stats.available+=bytes-n*size;stats.used+=n*size;
        count-=unsigned(n);
        s->Insert(available[index]);
        Split(*s,pages);
    }
}

Byte* Heap::One(unsigned index,bool grow) {                                    // 0xbbc250
    Bin b;
    Refill(b,index,1,grow);
    return b.Pop();
}

void Heap::Release(Byte* p,unsigned index) {                                  // 0xbbc290
    auto* s=Find(p);
    if (!s || s->kind!=Span::Small) return;
    if (s->free.blocks.empty()) {
        s->Remove();
        s->Insert(available[index]);
    }
    s->free.Push(p);
    const auto size=sizes[index];
    stats.used-=size;stats.available+=size;
    auto bytes=s->pages*page;
    if (s->free.blocks.size()==bytes/size) {
        s->Remove();
        Return(*s);
        stats.committed-=bytes;stats.available-=bytes;
    }
}

void Heap::Flush(Cache& c,bool all) {                                          // 0xbbc4d0
    for (unsigned i=0;i<PageHeap::ClassCount;++i) {
        auto& b=c.bins[i];
        auto count=all?b.blocks.size():(b.low+1)/2;
        for (std::size_t j=0;j<count;++j) Release(b.Pop(),i);
        c.bytes-=count*sizes[i];
        b.low=b.blocks.size();
    }
}

void* Heap::Large(std::size_t bytes) {                                        // 0xbbbfe0
    auto n=Pages(bytes);
    auto* s=Commit(n,true);
    if (!s) return nullptr;
    Split(*s,n);
    s->kind=Span::Large;
    s->Insert(large);
    stats.used+=n*page;
    return s->first;
}

Cache& Local() {
    thread_local Cache cache;
    return cache;
}

Cache& Current(Heap& h) {                                                     // 0xbbc600
    auto& c=Local();
    if (!c.token && !c.detached) {
        std::lock_guard guard(h.lock);
        c.token=h.One(threadState,true);
    }
    return c;
}

void Detach(Cache& c) {
    if (!c.token) return;
    auto& h=Global();
    std::lock_guard guard(h.lock);
    h.Flush(c,true);
    h.Release(c.token,threadState);
    c.token=nullptr;c.detached=true;
}
Cache::~Cache() { Detach(*this); }
} // namespace

unsigned PageHeap::ClassIndex(int bytes) {
    if (bytes<=0) return 0;
    return unsigned(std::lower_bound(std::begin(sizes),std::end(sizes),unsigned(bytes))-sizes);
}
unsigned PageHeap::ClassSize(unsigned i) { return i<ClassCount?sizes[i]:0; }
std::size_t PageHeap::FreeBin(std::size_t pages) {
    return pages>=256?255:pages?pages-1:0xffffffffu;
}
void PageHeap::Observe(Observer observer) { Global().observer=observer; }
PageHeap::Statistics PageHeap::Stats() {
    auto& h=Global();
    Current(h);
    std::lock_guard guard(h.lock);
    return h.stats;
}
std::size_t PageHeap::CachedBytes() { return Local().bytes; }
void PageHeap::DetachThread() { Detach(Local()); }

void* PageHeap::Allocate(std::size_t bytes) {
    auto& h=Global();
    auto& c=Current(h);
    void* p=nullptr;
    if (bytes>sizes[ClassCount-1]) {
        if (bytes>maximum-page+1) return nullptr;
        std::lock_guard guard(h.lock);
        p=h.Large(bytes);
    } else {
        auto i=ClassIndex(int(bytes));
        if (!c.token) {
            std::lock_guard guard(h.lock);
            p=h.One(i,true);
        } else {
            auto& b=c.bins[i];
            if (b.blocks.empty()) {
                std::lock_guard guard(h.lock);
                h.Refill(b,i,batch,true);
                c.bytes+=sizes[i]*b.blocks.size();
                if (c.bytes>=cacheLimit) h.Flush(c,false);
            }
            p=b.Pop();
            if (p) c.bytes-=sizes[i];
        }
    }
    if (auto notify=h.observer.load()) notify(false,bytes,p);
    return p;
}

void PageHeap::Free(void* p) {
    if (!p) return;
    auto& h=Global();
    auto* ptr=static_cast<Byte*>(p);
    unsigned index;
    {
        std::lock_guard guard(h.lock);
        auto* s=h.Find(p);
        if (!s || s->kind==Span::Idle) return;
        if (s->kind==Span::Large) {
            if (s->first!=p) return;
            auto bytes=s->pages*page;
            if (auto notify=h.observer.load()) notify(true,bytes,p);
            s->Remove();
            h.Return(*s);
            h.stats.committed-=bytes;h.stats.used-=bytes;
            return;
        }
        index=s->index;
        if ((ptr-s->first)%sizes[index]!=0) return;
    }
    if (auto notify=h.observer.load()) notify(true,sizes[index],p);
    auto& c=Current(h);
    if (!c.token) {
        std::lock_guard guard(h.lock);
        h.Release(ptr,index);
        return;
    }
    c.bins[index].Push(ptr);
    c.bytes+=sizes[index];
    if (c.bytes>=cacheLimit) {
        std::lock_guard guard(h.lock);
        h.Flush(c,false);
    }
}

std::size_t PageHeap::Size(const void* p) {
    if (!p) return 0;
    auto& h=Global();
    std::lock_guard guard(h.lock);
    auto* s=h.Find(p);
    if (!s) return 0;
    if (s->kind==Span::Large && p==s->first) return s->pages*page;
    if (s->kind==Span::Small && (static_cast<const Byte*>(p)-s->first)%sizes[s->index]==0)
        return sizes[s->index];
    return 0;
}

void* PageHeap::AllocateZero(std::size_t count,std::size_t size) {
    if (size && count>maximum/size) return nullptr;
    auto n=count*size;
    auto* p=Allocate(n);
    if (p) std::memset(p,0,n);
    return p;
}

void* PageHeap::Reallocate(void* p,std::size_t bytes) {
    if (!p) return Allocate(bytes);
    if (!bytes) { Free(p);return nullptr; }
    auto before=Size(p);
    if (bytes<=before && bytes>before/2) return p;
    auto* after=Allocate(bytes);
    if (after) {
        std::memcpy(after,p,std::min(before,bytes));
        Free(p);
    }
    return after;
}

void* PageHeap::ReallocateArray(void* p,std::size_t count,std::size_t size) {
    if (size && count>maximum/size) return nullptr;
    return Reallocate(p,count*size);
}

void* PageHeap::ResizeInPlace(void* p,std::size_t bytes) {
    if (!p) return Allocate(bytes);
    if (!bytes) { Free(p);return nullptr; }
    return Size(p)>=bytes?p:nullptr;
}
} // namespace gpg
