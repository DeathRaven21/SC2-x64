#pragma once
#include "float_fixture.h"
#include <windows.h>
#include <cwchar>
#include <string>

namespace notify_test {
using U=uint32_t;
static void Require(bool ok) { if (!ok) std::abort(); }

struct Directory {
    U id=0;
    std::string name;
    void* data=nullptr;
    OVERLAPPED* read=nullptr;
    bool outstanding=false,cancelled=false,closed=false;
    U starts=0,phase=0;
};
static Directory entries[12];
static U opened,iteration,policyIndex,policyCase;
static int64_t clockTicks,step;
static DWORD last;
static bool mutate;
static int fileHandle,tokenHandle;
static void Begin(U i) {
    iteration=i;
    opened=policyIndex=0;
    policyCase=i%8;
    clockTicks=0x100000000ll+int64_t(i)*200000;
    step=1+int64_t(i%15)*19;
    mutate=true;
    std::printf("case%u ",i);
}
static void End() {
    for (U i=0;i<opened;++i) Require(entries[i].closed);
    Require(!mutate);
    std::printf("end%lld\n",static_cast<long long>(clockTicks));
}
static int64_t Ticks() {
    clockTicks+=step;
    if (clockTicks>0x100000000ll+int64_t(iteration)*200000+190000) std::abort();
    return clockTicks;
}
static bool Policy(const char* name) {
    static const char* names[]{"SeBackupPrivilege","SeRestorePrivilege","SeChangeNotifyPrivilege"};
    Require(!std::strcmp(name,names[policyIndex%3]));
    std::printf("p%u ",policyIndex%3);
    return (policyCase&(1u<<(policyIndex++%3)))==0;
}
static DWORD WINAPI Last() { return last; }
static HANDLE WINAPI Open(LPCSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES security,
                          DWORD create,DWORD flags,HANDLE model) {
    Require(access==1 && share==3 && !security && create==OPEN_EXISTING &&
            flags==0x42000000 && !model && opened<12);
    std::printf("open[%s] ",path);
    if (!std::strcmp(path,"missing")) {
        last=ERROR_PATH_NOT_FOUND;
        return INVALID_HANDLE_VALUE;
    }
    auto* d=entries+opened++;
    *d={};
    d->id=opened;
    d->name=path;
    return d;
}
static HANDLE WINAPI Probe(LPCWSTR path,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES security,
                           DWORD create,DWORD flags,HANDLE model) {
    Require(access==GENERIC_READ && share==FILE_SHARE_READ && !security &&
            create==OPEN_EXISTING && flags==FILE_ATTRIBUTE_NORMAL && !model);
    std::wstring s=path;
    std::printf("probe");
    for (auto c:s) std::printf("%04x",unsigned(c));
    std::putchar(' ');
    if (s.find(L"busy")!=std::wstring::npos) last=ERROR_SHARING_VIOLATION;
    else if (s.find(L"gone")!=std::wstring::npos) last=ERROR_FILE_NOT_FOUND;
    else return &fileHandle;
    return INVALID_HANDLE_VALUE;
}
static BOOL WINAPI Close(HANDLE h) {
    if (h==INVALID_HANDLE_VALUE) return FALSE;
    if (h==&fileHandle || h==&tokenHandle) return TRUE;
    auto* d=static_cast<Directory*>(h);
    Require(!d->closed && (!d->outstanding || d->cancelled));
    d->closed=true;
    std::printf("close%u ",d->id);
    return TRUE;
}
static BOOL WINAPI Cancel(HANDLE h,OVERLAPPED* read) {
    auto* d=static_cast<Directory*>(h);
    Require(d->read==read && d->outstanding && !d->cancelled);
    std::printf("cancel%u ",d->id);
    d->cancelled=true;
    return TRUE;
}
static BOOL WINAPI Start(HANDLE h,LPVOID data,DWORD capacity,BOOL recurse,DWORD filter,
                         LPDWORD result,OVERLAPPED* read,LPOVERLAPPED_COMPLETION_ROUTINE callback) {
    auto* d=static_cast<Directory*>(h);
    Require(!d->outstanding && !d->closed && data && capacity==4096 && recurse==TRUE && filter==0x13);
    Require(!result && !callback && read && !read->Internal && !read->InternalHigh &&
            !read->Offset && !read->OffsetHigh && !read->hEvent);
    if (d->starts) Require(d->read==read && d->data==data);
    d->data=data;
    d->read=read;
    std::printf("arm%u/%u ",d->id,++d->starts);
    if (d->name=="failed" || (d->name=="retire" && d->starts>1)) return FALSE;
    d->outstanding=true;
    read->Internal=9;
    return TRUE;
}
static BOOL WINAPI Result(HANDLE h,OVERLAPPED* read,LPDWORD bytes,BOOL wait) {
    auto* d=static_cast<Directory*>(h);
    Require(d->read==read && d->outstanding && bytes);
    if (wait) {
        Require(d->cancelled);
        last=ERROR_OPERATION_ABORTED;
        return FALSE;
    }
    std::printf("poll%u/%u ",d->id,d->phase);
    if (d->phase==2 || d->phase>3 || d->name=="quiet") {
        ++d->phase;
        last=ERROR_IO_INCOMPLETE;
        return FALSE;
    }
    d->outstanding=false;
    const U phase=d->phase++;
    if (!phase && d->name=="error") {
        last=ERROR_NOTIFY_ENUM_DIR;
        return FALSE;
    }
    auto* data=static_cast<unsigned char*>(d->data);
    unsigned offset=0,previous=0;
    auto add=[&](U action,const wchar_t* name) {
        if (offset) {
            U delta=offset-previous;
            std::memcpy(data+previous,&delta,4);
        }
        U n=U(std::wcslen(name))*2;
        Require(offset+12+n<=4096);
        U header[]{0,action,n};
        std::memcpy(data+offset,header,12);
        std::memcpy(data+offset+12,name,n);
        previous=offset;
        offset=(offset+12+n+3)&~3u;
    };
    add(1,L"added.dds");
    if (!phase) {
        add(1,L"added.dds");
        add(1,L"ADDED.dds");
        add(2,L"added.dds");
        add(3,L"busy.dds");
        add(3,L"gone.dds");
        add(3,L"shaders\\colour-\u03c0.hlsl");
        add(4,L"old");
        add(5,L"new");
        add(91,L"custom");
        add(92,L"custom");
        floats::Random rng{0x47e800u+iteration+d->id};
        for (U i=0;i<iteration%12;++i) {
            U action=rng.Next()%7;
            add(action,(rng.Next()&1) ? L"entry" : L"entry.dds");
        }
    }
    *bytes=offset;
    return TRUE;
}
static void Log(const char* path) { std::printf("watch[%s] ",path); }
static void Invalidate(const char* file) { std::printf("evict[%s] ",file); }
static void Notify(U id,const char* file,U action,uint64_t value) {
    std::printf("n%u[%s]%u/%llu ",id,file,action,static_cast<unsigned long long>(value));
}
} // namespace notify_test
