#include "DiagnosticFiles.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho {

DiagnosticFiles& DiagnosticFiles::Get() {
    static DiagnosticFiles files;
    return files;
}

void DiagnosticFiles::Add(const wchar_t* path) {
    if (!path || !*path) return;
    // 0x4cde70, 0x4ce3a0. Names compare by UTF-16 code unit, including case.
    if (std::find(mFiles.begin(),mFiles.end(),path)==mFiles.end()) mFiles.emplace_back(path);
}

void DiagnosticFiles::SetDirectory(const wchar_t* path) {
    mDirectory=path ? path : L"";
    if (!mDirectory.empty() && mDirectory.back()!=L'\\') mDirectory+=L'\\';
}

void DiagnosticFiles::CollectDxDiag(DiagnosticFileHost& host) {
    auto file=mDirectory+L"dxdiag.txt";
    auto command=L"dxdiag.exe "+file;
    DiagnosticFileHost::Handle process=0,thread=0;
    if (host.Launch(command.c_str(),0x04000020,process,thread)) {
        host.Wait(process,60000);
        host.Close(process);
        host.Close(thread);
    }
    // Even a failed launch can find a previously generated diagnostic.
    auto path=gpg::STR_WideToUtf8(file.c_str());
    if (host.GetInfo(path.c_str(),false,true)) Add(file.c_str());
}

void DiagnosticFiles::CollectLog(DiagnosticFileHost& host,const char* application) {
    CollectLog(host,application,gpg::LOG_HistoryText());
}

void DiagnosticFiles::CollectLog(DiagnosticFileHost& host,const char* application,
                                 const std::string& history) {
    auto file=mDirectory+gpg::STR_Utf8ToWide(application)+L".sclog";
    auto handle=host.Open(file.c_str(),0x40000000,0,2,0x80);
    if (handle==DiagnosticFileHost::Invalid) {
        host.FileError();
        return;
    }
    try {
        uint32_t written=0;
        if (host.Write(handle,history.data(),uint32_t(history.size()),written))
            Add(file.c_str());
        else host.FileError();
    } catch (...) { host.Close(handle); throw; }
    host.Close(handle);
}

} // namespace Moho
