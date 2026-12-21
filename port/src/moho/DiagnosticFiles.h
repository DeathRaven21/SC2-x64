#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace Moho {

// The diagnostic collector does no process or file I/O on its own.
// An application supplies these operations and the log's application name.
struct DiagnosticFileHost {
    using Handle=uintptr_t;
    static constexpr Handle Invalid=~Handle(0);
    virtual ~DiagnosticFileHost()=default;
    virtual bool Launch(const wchar_t* command,uint32_t flags,
                               Handle& process,Handle& thread)=0;
    virtual void Wait(Handle,uint32_t timeoutMs)=0;
    virtual void Close(Handle)=0;
    virtual bool GetInfo(const char* path,bool archivesOnly,bool tryPlatform)=0;
    virtual Handle Open(const wchar_t* path,uint32_t access,uint32_t share,
                        uint32_t creation,uint32_t flags)=0;
    virtual bool Write(Handle,const void* bytes,uint32_t length,uint32_t& written)=0;
    virtual void FileError()=0;
};

class DiagnosticFiles {
public:
    static DiagnosticFiles& Get();                                             // 0x10654d0, 0x10654e0
    void Add(const wchar_t* path);                                             // 0x4cd690
    void SetDirectory(const wchar_t* path);                                    // 0x4cd760
    const std::wstring& Directory() const { return mDirectory; }
    const std::vector<std::wstring>& Files() const { return mFiles; }
    void CollectDxDiag(DiagnosticFileHost&);                                   // 0x4cd7d0
    void CollectLog(DiagnosticFileHost&,const char* application);             // 0x4cd9d0
    void CollectLog(DiagnosticFileHost&,const char* application,const std::string& history);

private:
    std::vector<std::wstring> mFiles;
    std::wstring mDirectory;
};

} // namespace Moho
