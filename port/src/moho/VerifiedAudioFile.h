#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#include <cstdint>
#include <cstring>

namespace Moho::audio {
// Hold the verified on-disk file open for reading until the caller has
// finished loading it. A different preview or PC build cannot be substituted.
class VerifiedAudioFile {
    HANDLE file=INVALID_HANDLE_VALUE;
public:
    VerifiedAudioFile()=default;
    VerifiedAudioFile(const VerifiedAudioFile&)=delete;
    VerifiedAudioFile& operator=(const VerifiedAudioFile&)=delete;
    ~VerifiedAudioFile() { if (file!=INVALID_HANDLE_VALUE) CloseHandle(file); }
    bool check(const wchar_t* local,uint32_t length,const char* expected) {
        if (file!=INVALID_HANDLE_VALUE || std::strlen(expected)!=64) return false;
        file=CreateFileW(local,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        LARGE_INTEGER size{};
        BY_HANDLE_FILE_INFORMATION info{};
        if (file==INVALID_HANDLE_VALUE || GetFileType(file)!=FILE_TYPE_DISK ||
            !GetFileInformationByHandle(file,&info) ||
            (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)) ||
            !GetFileSizeEx(file,&size) || size.QuadPart!=length) return false;
        BCRYPT_ALG_HANDLE algorithm=nullptr;
        BCRYPT_HASH_HANDLE hash=nullptr;
        if (BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0) return false;
        bool ok=BCryptCreateHash(algorithm,&hash,nullptr,0,nullptr,0,0)>=0;
        UCHAR buffer[65536],digest[32];
        while (ok && length) {
            DWORD count=0;
            ok=ReadFile(file,buffer,sizeof(buffer),&count,nullptr) &&
               count && count<=length && BCryptHashData(hash,buffer,count,0)>=0;
            length-=count;
        }
        if (ok) ok=BCryptFinishHash(hash,digest,sizeof(digest),0)>=0;
        if (hash) BCryptDestroyHash(hash);
        BCryptCloseAlgorithmProvider(algorithm,0);
        if (!ok) return false;
        constexpr char hex[]="0123456789abcdef";
        for (unsigned i=0;i<sizeof(digest);++i) {
            if (expected[2*i]!=hex[digest[i]>>4] || expected[2*i+1]!=hex[digest[i]&15]) return false;
        }
        return true;
    }
};
} // namespace Moho::audio
