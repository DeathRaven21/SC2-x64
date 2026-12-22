#include "MovieCodec.h"
#include <cstring>
#include <limits>
#include <new>

namespace Moho {

void* MovieAllocator::Allocate(unsigned bytes,int alignment) { // 0xa71800
    if (alignment==0 || alignment==1) alignment=4;
    auto pad=alignment>0 ? unsigned(alignment) : 0u;
    if (bytes>std::numeric_limits<unsigned>::max()-pad-8) throw std::bad_alloc();
    auto* base=new unsigned char[std::size_t(bytes)+pad+8];
    auto p=reinterpret_cast<std::uintptr_t>(base)+8;
    if (pad) p+=(pad-p%pad)%pad;
    auto offset=std::uint32_t(p-reinterpret_cast<std::uintptr_t>(base));
    std::memcpy(reinterpret_cast<void*>((p&~std::uintptr_t(3))-4),&offset,4);
    return reinterpret_cast<void*>(p);
}

void MovieAllocator::Free(void* data) { // 0xa71860
    if (!data) return;
    auto p=reinterpret_cast<std::uintptr_t>(data);
    std::uint32_t offset;
    std::memcpy(&offset,reinterpret_cast<void*>((p&~std::uintptr_t(3))-4),4);
    delete[] (static_cast<unsigned char*>(data)-offset);
}

MovieRuntime::Context::Context(MovieCodecHost& provider) : host(provider) { // 0xa718a0
    host.SetErrorSink([target=&host](const char* message,unsigned a,unsigned b) {
        target->Error(message,a,b); // 0xa717b0
    });
    host.Initialize(allocator);
    auto size=host.WorkSize(4);
    work.reset(new unsigned char[size]);
    host.Begin(4,work.get(),size);
    host.Start();
}

MovieRuntime::Context::~Context() { // 0xa73550
    host.Stop();
    host.Shutdown();
}

MovieRuntime::~MovieRuntime()=default;

bool MovieRuntime::Initialize(MovieCodecHost& host) { // 0xa73180
    // Build the replacement completely before retiring the previous context.
    auto next=std::make_unique<Context>(host);
    mContext.reset();
    mContext=std::move(next);
    return true;
}

void MovieRuntime::Shutdown() { mContext.reset(); }

bool MovieDecoder::Open(MovieRuntime& runtime,const char* path,const gpg::MemBuffer<char>* memory) {
    Close();
    if (!runtime.mContext) return false;
    auto& host=runtime.mContext->host;
    mFile=std::make_unique<MovieFile>(runtime.files?*runtime.files:MovieFileQueue::Get());
    mTimer=std::make_unique<MovieSystemTimer>(runtime.clock?*runtime.clock:MovieCounter::Get());
    mSound=std::make_unique<MovieSound>(runtime.audio);
    mCodec=host.Create(*mFile,*mTimer,*mSound); // 0xa71950
    if (!mCodec) { Close(); return false; }
    mCodec->SetMode(3);
    if (memory) mCodec->SetMemory(memory->mBegin,unsigned(memory->Size())); // 0xa71b10
    else mCodec->SetFile(path); // 0xa71ab0
    mCodec->BeginHeader(); // 0xa71a00
    MovieInfo info{};
    for (;;) {
        mCodec->Pump();
        mCodec->Decode();
        if (mCodec->Info(info)==1) return true;
        if (mCodec->Status()==MovieCodec::Error) break;
    }
    host.Error("ERROR STATUS in Decoding Header Loop.\n",0,0);
    Close();
    return false;
}

void MovieDecoder::Close() {
    mCodec.reset();
    mFile.reset();
    mTimer.reset();
    mSound.reset();
}
} // namespace Moho
