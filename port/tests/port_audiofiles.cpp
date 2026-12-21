#include "../src/moho/AudioFiles.h"
#include "audiofiles_fixture.h"
#include <initializer_list>
namespace filetest {
using namespace Moho::audio;
struct Stream final : gpg::Stream {
    Stream() { mReadStart=mReadPos=bytes; mReadEnd=bytes+length; }
    ~Stream() override { Closed(); }
    unsigned VirtRead(char* p,unsigned n) override { return SlowRead(p,n); }
    int64_t VirtSeek(Mode mode,SeekOrigin from,int64_t position) override {
        return Sought(mode,from,position);
    }
};
static gpg::Stream* handle;
static Files files;
static void Init() {
    files.info=[](const char* path,Moho::DiskFileInfo* info,bool archives,bool platform) {
        info->size=length;
        return Info(path,archives,platform);
    };
    files.open=[](const char* path) { return Opened(path) ? std::make_unique<Stream>() : nullptr; };
}
static int Open(const char* path,U& size) {
    void* user=&handle;
    int code=files.Open(path,size,handle,user);
    Check(code ? user==&handle && !handle : !user && handle);
    return code;
}
static int Close() { int result=files.Close(handle); handle=nullptr; return result; }
static int Read(void* out,U count,U& read) { return files.Read(handle,out,count,read); }
static int Seek(U pos) { return files.Seek(handle,pos); }
static void* Allocate(U n) { return Memory::Allocate(n); }
static void* Grow(void* p,U n) { return Memory::Resize(p,n); }
static void Release(void* p) { Memory::Release(p); }
static void Report(U n) { Memory::Report("fixture",{int(n),int(n+1),int(n+2),int(n+3),int(n+4)},Log); }
} // namespace filetest
#include "audiofiles_script.inc"
int main(int argc,char** argv) { return filetest::Run(argc>1 ? std::atoi(argv[1]) : 1024); }
