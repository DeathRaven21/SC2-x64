#pragma once
#include "MovieFile.h"
#include <array>

namespace Moho {

// The alternative CriSmpMvFileReaderLoc reader uses the file system's
// binder and loader. CMovie uses MovieFile's Win32 multi-reader by default.
struct MovieLocalHost {
    using Config=std::array<std::uint32_t,9>;
    virtual ~MovieLocalHost()=default;
    virtual void* Allocate(unsigned bytes,const char* tag,unsigned alignment)=0;
    virtual void Free(void*)=0;
    virtual unsigned WorkSize(const Config&)=0;
    virtual int Initialize(const Config&,void* work,unsigned bytes)=0;
    virtual void Shutdown()=0;
    virtual void* CreateBinder()=0;
    virtual void ReleaseBinder(void*)=0;
    virtual void* CreateLoader()=0;
    virtual void ReleaseLoader(void*)=0;
    virtual void SetMode(void* loader,int mode)=0;
    virtual unsigned BindWorkSize(void* binder,const char* path)=0;
    virtual int Bind(void* binder,void* source,const char* path,void* work,unsigned bytes,unsigned& id)=0;
    virtual void Unbind(unsigned id)=0;
    virtual int BindStatus(unsigned id)=0;
    virtual std::uint64_t FileSize(void* binder,const char* path)=0;
    virtual void Load(void* loader,void* binder,const char* path,std::uint64_t offset,std::uint64_t bytes,
                      void* target,std::uint64_t capacity)=0;
    virtual int LoadStatus(void* loader)=0;
    virtual std::uint64_t LoadSize(void* loader)=0;
};

class MovieLocalFS {
public:
    MovieLocalFS()=default;
    MovieLocalFS(const MovieLocalFS&)=delete;
    MovieLocalFS& operator=(const MovieLocalFS&)=delete;
    ~MovieLocalFS();
    int Initialize(MovieLocalHost*,const MovieLocalHost::Config* config=nullptr);
    void Shutdown();
    unsigned References() const { return mReferences; }
private:
    unsigned mReferences=0;
    MovieLocalHost* mHost=nullptr;
    void* mWork=nullptr;
};

class MovieLocalFile {
public:
    using Status=MovieFile::Status;
    static std::unique_ptr<MovieLocalFile> Create(MovieLocalHost*,void* source);
    MovieLocalFile(const MovieLocalFile&)=delete;
    MovieLocalFile& operator=(const MovieLocalFile&)=delete;
    ~MovieLocalFile();
    // The loaded path is borrowed until close. The destination is borrowed
    // until the asynchronous read has completed.
    void Open(const char* path);
    void Close();
    void Read(void* target,std::uint64_t bytes);
    Status OpenStatus();
    Status CloseStatus() const { return mClose; }
    Status ReadStatus();
    std::uint64_t BytesRead() const { return mBytes; }
    void Seek(std::int64_t offset,unsigned origin);
    std::uint64_t Size() const { return mSize; }
    std::uint64_t Position() const { return mPosition; }
    std::uint64_t TotalRead() const { return mTotal; }
private:
    MovieLocalFile(MovieLocalHost& host,void* source) : mHost(host),mSource(source) {}
    MovieLocalHost& mHost;
    void* mSource;
    const char* mPath=nullptr;
    void* mBinder=nullptr;
    unsigned mId=0;
    void* mWork=nullptr;
    void* mLoader=nullptr;
    std::uint64_t mSize=~std::uint64_t(0),mPosition=0,mBytes=0,mTotal=0;
    Status mOpen=Status::Idle,mClose=Status::Idle,mRead=Status::Idle;
};

} // namespace Moho
