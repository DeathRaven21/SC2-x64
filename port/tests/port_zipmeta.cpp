#include "../src/moho/Disk.h"
#include "../src/moho/ZipArchive.h"
#include "disk_fixture.h"
#include <atomic>
#include <thread>

namespace zipmeta {
using namespace disk_fixture;
using Moho::ZipArchive;

struct Reader : ZipArchive {
    explicit Reader(const char* path)
        : ZipArchive(path,[](const char* p) -> StreamPtr { return Moho::DISK_Open(p); }) {}

    const char* Name(U i) const { return ZipArchive::Name(i).c_str(); }
    void Compare(U i,const Bytes& bytes) {
        auto data=Read(i);
        Expect(data.Size()==bytes.size() && !std::memcmp(data.mBegin,bytes.data(),data.Size()));
        std::printf("%u ",Header(i).dataOffset);
    }
    U Acquire(const char* path=nullptr) { return path ? AcquireStream(path) : AcquireStream(); }
    char Next(U i) {
        auto stream=GetStream(i);
        char c=0;
        Expect(stream && stream->VirtRead(&c,1)==1);
        return c;
    }
    void Release(U i) {
        ReleaseStream(i);
        Expect(!GetStream(i));
    }
    void Concurrent() {
        std::atomic<unsigned> held{};
        std::thread workers[4];
        for (auto& worker:workers) worker=std::thread([&] {
            for (int n=0;n<100;++n) {
                U i=Acquire();
                Expect(i<9 && GetStream(i));
                unsigned bit=1u<<i;
                Expect(!(held.fetch_or(bit)&bit));
                std::this_thread::yield();
                Expect(held.fetch_and(~bit)&bit);
                ReleaseStream(i);
            }
        });
        for (auto& worker:workers) worker.join();
        Expect(!held && !GetStream(~0u));
    }
};
} // namespace zipmeta
#include "zipmeta_script.inc"

int main(int argc,char** argv) {
    return zipmeta::Run(argc>1 ? std::atoi(argv[1]) : 64);
}
