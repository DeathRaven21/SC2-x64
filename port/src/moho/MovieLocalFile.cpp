#include "MovieLocalFile.h"
#include <new>

namespace Moho {

int MovieLocalFS::Initialize(MovieLocalHost* host,const MovieLocalHost::Config* config) { // 0xa6f040
    if (!host) return -1;
    if (!mReferences) {
        MovieLocalHost::Config options={0,16,16,2,16,0,16,16,256};
        if (config) options=*config;
        unsigned n=host->WorkSize(options);
        auto* work=host->Allocate(n,"CriSmp::CriFsLibWork",8);
        if (!work) return -1;
        if (host->Initialize(options,work,n)!=0) {
            host->Free(work);
            return -1;
        }
        mHost=host;
        mWork=work;
    }
    ++mReferences;
    return 0;
}

void MovieLocalFS::Shutdown() { // 0xa6f130
    if (!mReferences || --mReferences) return;
    mHost->Shutdown();
    mHost->Free(mWork);
    mWork=nullptr;
    mHost=nullptr;
}

MovieLocalFS::~MovieLocalFS() {
    if (mReferences) {
        mReferences=1;
        Shutdown();
    }
}

std::unique_ptr<MovieLocalFile> MovieLocalFile::Create(MovieLocalHost* host,void* source) { // 0xa6ec40
    if (!host) return {};
    std::unique_ptr<MovieLocalFile> file(new(std::nothrow) MovieLocalFile(*host,source));
    if (!file) return {};
    file->mBinder=host->CreateBinder();
    if (!file->mBinder) return {};
    file->mLoader=host->CreateLoader();
    if (!file->mLoader) return {};
    host->SetMode(file->mLoader,2);
    return file;
}

MovieLocalFile::~MovieLocalFile() { // 0xa6ed50
    if (mWork) Close();
    if (mLoader) mHost.ReleaseLoader(mLoader);
    if (mBinder) mHost.ReleaseBinder(mBinder);
}

void MovieLocalFile::Open(const char* path) { // 0xa6eda0
    if (mWork) Close();
    mPath=path;
    mOpen=Status::Pending;
    unsigned n=mHost.BindWorkSize(mBinder,path);
    mWork=mHost.Allocate(n,"CriSmpMvFileReader: BndrWork",8);
    if (!mWork) {
        mOpen=Status::Error;
        return;
    }
    if (mHost.Bind(mBinder,mSource,path,mWork,n,mId)!=0) {
        mOpen=Status::Error;
        mHost.Free(mWork);
        mWork=nullptr;
    }
}

void MovieLocalFile::Close() { // 0xa6ee30
    mClose=Status::Pending;
    mHost.Unbind(mId);
    if (mWork) {
        mHost.Free(mWork);
        mWork=nullptr;
    }
    mClose=Status::Complete;
}

void MovieLocalFile::Read(void* target,std::uint64_t bytes) { // 0xa6ee70
    mRead=Status::Pending;
    mHost.Load(mLoader,mBinder,mPath,mPosition,bytes,target,bytes);
}

static MovieFile::Status ConvertStatus(int code) {
    using Status=MovieFile::Status;
    if (code==0) return Status::Idle;
    if (code==1) return Status::Pending;
    if (code==2) return Status::Complete;
    return Status::Error;
}

MovieLocalFile::Status MovieLocalFile::OpenStatus() { // 0xa6eeb0
    if (mOpen==Status::Error) return mOpen;
    mOpen=ConvertStatus(mHost.BindStatus(mId));
    if (mOpen==Status::Complete) mSize=mHost.FileSize(mBinder,mPath);
    return mOpen;
}

MovieLocalFile::Status MovieLocalFile::ReadStatus() { // 0xa6ef30
    mRead=ConvertStatus(mHost.LoadStatus(mLoader));
    // Every completed poll advances both counters, including repeated polls.
    if (mRead==Status::Complete) {
        mBytes=mHost.LoadSize(mLoader);
        mPosition+=mBytes;
        mTotal+=mBytes;
    }
    return mRead;
}

void MovieLocalFile::Seek(std::int64_t offset,unsigned origin) { // 0xa6efd0
    std::uint64_t base=origin==0 ? 0 : (origin==1 ? mPosition : mSize);
    mPosition=base+std::uint64_t(offset);
}

} // namespace Moho
