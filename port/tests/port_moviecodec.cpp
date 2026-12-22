#include "moviecodec_native.h"
#include "moviecodec_fixture.h"

namespace moviecodec {
struct Player : movie64::Decoder {
    ~Player() override { Trace('X'); }
    void SetMode(unsigned n) override { Trace('M',n); }
    void SetFile(const char* path) override { Check(!std::strcmp(path,"clip.usm")); Trace('F'); }
    void SetMemory(const char* data,unsigned bytes) override { Check(data==source); Trace('B',bytes); }
    void BeginHeader() override { Trace('H'); }
    void Pump() override { Trace('P',++step); }
    int Decode() override { Trace('D'); return 0; }
    int Info(Moho::MovieInfo&) override { return Header(); }
    unsigned Status() const override { return moviecodec::Status(); }
};
struct Provider : movie64::Host {
    ErrorSink sink;
    void SetErrorSink(ErrorSink fn) override { sink=std::move(fn); Trace('e'); }
    void Error(const char* s,U a,U b) override { moviecodec::Error(s,a,b); }
    void Initialize(const Moho::MovieAllocator&) override { Trace('i'); }
    unsigned WorkSize(unsigned slots) override { Trace('W',slots); return moviecodec::WorkSize(); }
    void Begin(unsigned slots,void* work,unsigned n) override {
        Check(work && slots==4 && n==moviecodec::WorkSize()); Trace('A',n);
    }
    void Start() override { Trace('+'); }
    void Stop() override { Trace('-'); }
    void Shutdown() override { Trace('s'); }
    std::unique_ptr<Moho::MovieCodec> Create(Moho::MovieFile&,Moho::MovieSystemTimer&,Moho::MovieSound&) override {
        Trace('C');
        return std::make_unique<Player>();
    }
};
struct Native {
    Provider host;
    Moho::MovieRuntime runtime;
    Moho::MovieDecoder decoder;
    Native() { runtime.files=&host.queue; Check(!runtime.Active() && !decoder.Open(runtime,"unused")); }
    void CheckMemory(U bytes,int align) {
        auto p=Moho::MovieAllocator::Allocate(bytes,align);
        Check(std::uintptr_t(p)%(align<=1?4:align)==0);
        std::memset(p,0xd5,bytes);
        Moho::MovieAllocator::Free(p);
    }
    void Initialize() { Check(runtime.Initialize(host) && runtime.Active()); }
    bool Open(bool memory) {
        gpg::MemBuffer<char> view{{},source,source+trial%256};
        return decoder.Open(runtime,"clip.usm",memory?&view:nullptr);
    }
    void Close() { decoder.Close(); Check(!decoder); }
    void Notification(const char* text,U a,U b) { host.sink(text,a,b); }
    void Release() { runtime.Shutdown(); Check(!runtime.Active()); }
};
} // namespace moviecodec
int main(int argc,char** argv) { return moviecodec::Run<moviecodec::Native>(argc,argv); }
