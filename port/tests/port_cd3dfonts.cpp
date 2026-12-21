#include "cd3dfonts_fixture.h"
#include "../src/moho/GraphicsFonts.h"
#include "../src/moho/ZipArchive.h"
#include "gpg/DES.h"
#include "gpg/Log.h"
#include "gpg/MemBufferStream.h"

namespace font_test {
struct FileSystem final : Moho::GraphicsFontFiles {
    std::vector<std::string> List(const char* root,const char* pattern,bool recurse) override {
        Check(!std::strcmp(root,"/fonts") && !std::strcmp(pattern,"*.ttf*") && recurse);
        std::vector<std::string> names;
        for (auto& file:files) names.push_back(file.name);
        return names;
    }
    std::string Resolve(const char* name,Moho::DiskFileInfo* info) override { return font_test::Resolve(name,info!=nullptr); }
    gpg::MemBuffer<char> Read(const char* path) override {
        auto& data=Data(path);
        return gpg::CopyMemBuffer(data.data(),unsigned(data.size()));
    }
};
struct LogCapture final : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);
        Log(text.c_str());
    }
};
static void Setup() {
    static LogCapture sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
}
static void Load() {
    FileSystem fs;
    Moho::LoadGraphicsFonts(fs,material,Register);
}
static Bytes EncodeFixture(const Bytes& archive) {
    gpg::DESImpl d;
    d.padding=d.chaining=false;
    d.passes=1;
    Check(d.Decode(reinterpret_cast<const uint8_t*>(archive.data()),archive.size()));
    return {d.Data(),d.Data()+d.Size()};
}
static std::shared_ptr<gpg::Stream> Open(const Bytes& bytes) {
    auto data=gpg::CopyMemBuffer(bytes.data(),U(bytes.size()));
    return std::make_shared<gpg::MemBufferStream>(data,U(bytes.size()));
}
static void Archive(const Bytes& bytes,const Bytes& expected) {
    Moho::ZipArchive archive(Open(bytes));
    Check(archive.Find("SyNtHeTiC-font.ttF")==0);
    for (auto* key: {"SyNtHeTiC-font.ttF","missing.ttf"}) {
        bool found=archive.Find(key)>=0;
        auto stream=archive.Open(key);
        auto data=archive.Read(key);
        auto copy=archive.Copy(key);
        Check(bool(stream)==found && bool(data.mBegin)==found && bool(copy.mBegin)==found);
        if (stream) {
            Check(stream->mReadPos==data.mBegin && stream->mReadEnd==data.mEnd);
            Check(copy.mBegin!=data.mBegin && copy.Size()==expected.size());
        }
    }
    Check(archive.Count()>=2);
    std::printf("Z%u ",archive.Count());
    for (U i=0; i<archive.Count(); ++i) {
        auto& h=archive.Header(i);
        std::printf("%s %u %u %u %u ",h.name.c_str(),h.method,h.compressedSize,h.size,h.localOffset);
        auto data=archive.Read(i);
        if (h.method==12) { Check(!data.mBegin); continue; }
        auto alias=archive.Read(i);
        auto copy=archive.Copy(i);
        Check(data.mBegin && alias.mBegin==data.mBegin && copy.mBegin!=data.mBegin);
        Check(data.Size()==expected.size() && !std::memcmp(data.mBegin,expected.data(),data.Size()));
        Check(copy.Size()==expected.size() && !std::memcmp(copy.mBegin,expected.data(),copy.Size()));
        data={};
        alias={};
        Check(archive.Read(i).Size()==expected.size());
        std::printf("%u ",h.dataOffset);
    }
}
static void Extra() {
    Bytes data{'o','k'};
    auto bytes=MakeZip(data,1);
    Moho::ZipArchive truncated(Open(Bytes(bytes.begin(),bytes.begin()+10)));
    Check(!truncated.Count() && !truncated.Read(0).mData);
    bytes[0]=0;
    Moho::ZipArchive malformed(Open(bytes));
    Check(malformed.Count()==3 && !malformed.Read(0).mData && !malformed.Read(0).mData);
    Check(malformed.Read(1).Size()==2);
    static unsigned calls=0;
    auto reopen=[](const char* name) {
        Check(!std::strcmp(name,"test.scd"));
        ++calls;
        return Open(MakeZip({'a','b'},1));
    };
    Moho::ZipArchive byName("test.scd",reopen);
    Check(calls==1);
    {
        auto a=byName.Read(0);
        auto b=byName.Read(0);
        Check(calls==2 && a.mBegin==b.mBegin && a.Size()==2 && *a.mBegin=='a');
    }
    Check(byName.Read(0).Size()==2 && calls==3);
}
} // namespace font_test
#include "cd3dfonts_script.inc"
int main(int argc,char** argv) { return font_test::Run(argc,argv); }
