#include "pageheap_fixture.h"
#include "gpg/PageHeap.h"
#include "../src/moho/GameApplicationStats.h"
#include <atomic>
#include <thread>
#include <limits>

namespace pageheap {
using H=gpg::PageHeap;
struct Native {
    void Observe() {
        H::Observe([](bool freeing,std::size_t n,void* p) { Note(freeing,U(n),p); });
    }
    int Format(wchar_t* text,int code) { return std::swprintf(text,256,L"Commit failure: %d",code); }
    U Index(U n) { return H::ClassIndex(int(n)); }
    U Bin(U n) { return U(H::FreeBin(n)); }
    U BlockSize(U n) { return H::ClassSize(n); }
    void* Allocate(U n) { return H::Allocate(n); }
    void* Zero(U n,U size,U) { return H::AllocateZero(n,size); }
    void* Resize(void* p,U n) { return H::Reallocate(p,n); }
    void* InPlace(void* p,U n) { return H::ResizeInPlace(p,n); }
    void* ResizeArray(void* p,U n,U s) { return H::ReallocateArray(p,n,s); }
    U Size(void* p) { return U(H::Size(p)); }
    void Free(void* p) { H::Free(p); }
    void Stats() {
        auto s=Moho::GameApplicationStats::ReadPageHeap();
        Out(s.reserved);Out(s.committed);Out(s.total);Out(s.small);Out(s.inUse);
        Out(H::CachedBytes());
    }
    void Detach() { H::DetachThread(); }
    ~Native() { H::Observe(nullptr); }
};
// The original runner has a single emulated thread context. Exercise
// cross-thread ownership and native TLS teardown independently here.
void NativeThreads() {
    constexpr unsigned workers=4,capacity=128;
    struct Block { unsigned char* bytes;std::size_t size;unsigned char tag; };
    const auto snapshot=H::Stats();
    for (unsigned pass=0;pass<4;++pass) {
        std::array<std::array<Block,capacity>,workers> owned{};
        std::array<std::thread,workers> threads;
        std::atomic<unsigned> ready{};
        for (unsigned n=0;n<workers;++n) threads[n]=std::thread([&,n] {
            for (unsigned j=0;j<capacity;++j) {
                auto size=j%8?H::ClassSize((j+n+pass)%H::ClassCount):20001+151*j;
                auto tag=static_cast<unsigned char>(1+n*5+j);
                auto* p=static_cast<unsigned char*>(H::AllocateZero(size,1));
                Check(p && !p[0] && !p[size-1] && H::Size(p)>=size);
                p[0]=p[size-1]=tag;
                owned[n][j]={p,size,tag};
            }
            ++ready;
            while (ready.load()!=workers) std::this_thread::yield();
            for (auto& item:owned[(n+1)%workers]) {
                Check(item.bytes[0]==item.tag && item.bytes[item.size-1]==item.tag);
                Check(H::Size(item.bytes)>=item.size);
                H::Free(item.bytes);
            }
            if ((n+pass)%2) {
                H::DetachThread();
                Check(!H::CachedBytes());
                H::Free(H::Allocate(256));
                Check(!H::CachedBytes());
            }
        });
        for (auto& worker:threads) worker.join();
        auto stats=H::Stats();
        Check(stats.used==snapshot.used && stats.committed==stats.used+stats.available);
        Check(stats.committed<=stats.provided && stats.provided<=stats.reserved);
    }
    constexpr auto largest=std::numeric_limits<std::size_t>::max();
    Check(!H::Allocate(largest) && !H::AllocateZero(largest,2));
    auto* p=static_cast<unsigned char*>(H::Allocate(4));
    Check(p);
    *p=57;
    Check(!H::ReallocateArray(p,largest,2) && *p==57);
    H::Free(p);
}
} // namespace pageheap
int main(int argc,char** argv) {
    int result=pageheap::Cases<pageheap::Native>(argc,argv);
    pageheap::NativeThreads();
    return result;
}
