#pragma once
#include "float_fixture.h"
#include <array>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>

namespace font_test {
using U=uint32_t;
using Bytes=std::vector<char>;
struct Input { std::string name,path; Bytes data; };
static std::vector<Input> files;
static std::array<char,42> material{};
static bool archives;
static U registered;
static void Require(bool ok,int line) {
    if (!ok) { std::fprintf(stderr,"cd3dfonts failed at line %d\n",line); std::abort(); }
}
#define Check(test) Require((test),__LINE__)
static void Log(const char* line) { if (!archives) std::printf("L[%s] ",line); }
static void Register(void* data,U size) {
    Check(size && data);
    ++registered;
    if (archives) {
        Check(std::fwrite(&size,1,4,stdout)==4);
        Check(std::fwrite(data,1,size,stdout)==size);
        return;
    }
    std::printf("F%u ",size);
    auto* p=static_cast<const unsigned char*>(data);
    for (U i=0; i<size; ++i) std::printf("%02x",unsigned(p[i]));
    std::putchar(' ');
}
static std::string Resolve(const char* name,bool option) {
    Check(!option);
    for (auto& file:files) if (file.name==name) {
        if (!archives) std::printf("R[%s] ",file.path.c_str());
        return file.path;
    }
    std::abort();
}
static const Bytes& Data(const char* path) {
    for (auto& file:files) if (file.path==path) {
        if (!archives) std::printf("D[%s] ",path);
        return file.data;
    }
    std::abort();
}
static void Word(Bytes& out,U x) {
    out.push_back(char(x)); out.push_back(char(x>>8));
}
static void DWord(Bytes& out,U x) { Word(out,x); Word(out,x>>16); }

// Small hand-assembled stored and deflated ZIP entries. The original
// reader uses the central sizes, skips the extra fields and ignores CRC.
static Bytes MakeZip(const Bytes& data,U phase) {
    Bytes result,directory;
    for (U i=0; i<3; ++i) {
        std::string name=i==0 ? "synthetic-font.ttf" :
                         i==1 && phase%5==0 ? "SYNTHETIC-FONT.TTF" : std::to_string(i);
        auto offset=result.size();
        U method=((phase+i)&1) ? 8 : 0;
        if (i==2 && phase%3==0) method=12;
        U flags=(i==1 && phase%7==0) ? 8 : 0;
        Bytes encoded;
        if (method==8) {
            encoded.push_back(1);
            Word(encoded,U(data.size()));
            Word(encoded,~U(data.size()));
        }
        encoded.insert(encoded.end(),data.begin(),data.end());
        Bytes info;
        Word(info,20); Word(info,flags); Word(info,method);
        Word(info,0x1234); Word(info,0x5678);
        DWord(info,0); DWord(info,U(encoded.size())); DWord(info,U(data.size()));
        Word(info,U(name.size()));
        DWord(result,0x04034b50);
        result.insert(result.end(),info.begin(),info.end());
        Word(result,i+1);
        result.insert(result.end(),name.begin(),name.end());
        result.insert(result.end(),i+1,0);
        result.insert(result.end(),encoded.begin(),encoded.end());
        DWord(directory,0x02014b50); Word(directory,20);
        directory.insert(directory.end(),info.begin(),info.end());
        Word(directory,i); Word(directory,2); Word(directory,0); Word(directory,0);
        DWord(directory,0); DWord(directory,U(offset));
        directory.insert(directory.end(),name.begin(),name.end());
        directory.insert(directory.end(),i+2,0);
    }
    U offset=U(result.size());
    result.insert(result.end(),directory.begin(),directory.end());
    DWord(result,0x06054b50); DWord(result,0); Word(result,3); Word(result,3);
    DWord(result,U(directory.size())); DWord(result,offset); Word(result,0);
    while (result.size()%8) result.push_back(0);
    return result;
}
static U ReadSize() {
    U n=0;
    Check(std::fread(&n,1,4,stdin)==4 && n<=32*1024*1024);
    return n;
}
static void ReadFiles() {
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
    Check(std::fread(material.data(),1,material.size(),stdin)==material.size());
    U count=ReadSize();
    Check(count<=10000);
    for (U i=0; i<count; ++i) {
        std::string name(ReadSize(),'\0');
        Check(std::fread(name.data(),1,name.size(),stdin)==name.size());
        Bytes bytes(ReadSize());
        Check(std::fread(bytes.data(),1,bytes.size(),stdin)==bytes.size());
        files.push_back({name,name,std::move(bytes)});
    }
}
} // namespace font_test
