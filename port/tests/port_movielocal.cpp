#include "MovieLocalFile.h"
#include "movielocal_fixture.h"

namespace movielocal {
using namespace Moho;
struct Host final : MovieLocalHost {
    void* Allocate(U n,const char* name,U align) override { return movielocal::Allocate(n,name,align); }
    void Free(void* p) override { movielocal::Free(p); }
    U WorkSize(const Config& c) override { return movielocal::WorkSize(c); }
    int Initialize(const Config& c,void* p,U n) override { return movielocal::Initialize(c,p,n); }
    void Shutdown() override { Trace('X'); }
    void* CreateBinder() override { return Binder(); }
    void* CreateLoader() override { return Loader(); }
    void ReleaseBinder(void* p) override { DestroyBinder(p); }
    void ReleaseLoader(void* p) override { DestroyLoader(p); }
    void SetMode(void* p,int n) override { Mode(p,n); }
    U BindWorkSize(void* p,const char* path) override { return BindBytes(p,path); }
    int Bind(void* p,void* src,const char* path,void* work,U n,U& out) override {
        return movielocal::Bind(p,src,path,work,n,out);
    }
    void Unbind(U id) override { movielocal::Unbind(id); }
    int BindStatus(U id) override { return Bound(id); }
    Wide FileSize(void* p,const char* path) override { return Size(p,path); }
    void Load(void* p,void* b,const char* path,Wide pos,Wide n,void* dst,Wide cap) override {
        movielocal::Load(p,b,path,pos,n,dst,cap);
    }
    int LoadStatus(void* p) override { return Loaded(p); }
    Wide LoadSize(void* p) override { return LoadBytes(p); }
};
struct Native {
    Host host;
    MovieLocalFS fs;
    std::unique_ptr<MovieLocalFile> reader;
    Native() {
        Check(fs.Initialize(nullptr)==-1 && !MovieLocalFile::Create(nullptr,&source));
    }
    ~Native() { Check(!fs.References()); }
    int Init(const Config* cfg) { return fs.Initialize(&host,cfg); }
    void End() { fs.Shutdown(); }
    bool Create() { reader=MovieLocalFile::Create(&host,&source); return bool(reader); }
    void Destroy() { reader.reset(); }
    void State() {
        Trace('c',U(reader->CloseStatus()));
        Trace('n',reader->BytesRead());
        Trace('f',reader->Size());
        Trace('t',reader->TotalRead());
        Trace('p',reader->Position());
    }
    void Open() { reader->Open(filename); }
    void Close() { reader->Close(); }
    void Read(Wide n) { reader->Read(dest,n); }
    void Seek(Wide off,U mode) { reader->Seek(std::int64_t(off),mode); }
    U OpenStatus() { return U(reader->OpenStatus()); }
    U ReadStatus() { return U(reader->ReadStatus()); }
};
static void Interrupted() {
    struct Probe : MovieLocalHost {
        unsigned binds=0,unbound=0,released=0,stops=0;
        void* Allocate(U n,const char*,U) override { return n==64 ? workspace:bindwork; }
        void Free(void*) override { ++released; }
        U WorkSize(const Config&) override { return 64; }
        int Initialize(const Config&,void*,U) override { return 0; }
        void Shutdown() override { ++stops; }
        void* CreateBinder() override { return &binder; }
        void* CreateLoader() override { return &loader; }
        void ReleaseBinder(void*) override {}
        void ReleaseLoader(void*) override {}
        void SetMode(void*,int) override {}
        U BindWorkSize(void*,const char*) override { return 72; }
        int Bind(void*,void*,const char*,void*,U,U& id) override { id=++binds;return 0; }
        void Unbind(U id) override { Check(id==++unbound); }
        int BindStatus(U) override { return 1; }
        Wide FileSize(void*,const char*) override { return 0; }
        void Load(void*,void*,const char*,Wide,Wide,void*,Wide) override {}
        int LoadStatus(void*) override { return 1; }
        Wide LoadSize(void*) override { return 0; }
    } host;
    {
        MovieLocalFS fs;
        fs.Shutdown();
        Check(!fs.Initialize(&host) && !fs.Initialize(&host));
        auto file=MovieLocalFile::Create(&host,&source);
        file->Open(filename);
        file->Open(filename);
        Check(host.binds==2 && host.unbound==1 && host.released==1);
    }
    Check(host.stops==1 && host.unbound==2 && host.released==3);
}
} // namespace movielocal
int main(int argc,char** argv) {
    movielocal::Interrupted();
    return movielocal::Run<movielocal::Native>(argc,argv);
}
