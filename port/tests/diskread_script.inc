#include "disk_fixture.h"
#include <direct.h>

namespace disk_read {
using namespace disk_fixture;
static void Compare(const char* name, const Bytes& bytes, bool shared, bool writable) {
    auto a = Read(name);
    auto b = Read(name);
    auto c = Copy(name);
    Expect(a.Size()==bytes.size() && !std::memcmp(a.mBegin,bytes.data(),bytes.size()));
    Expect(b.Size()==a.Size() && !std::memcmp(b.mBegin,a.mBegin,a.Size()));
    Expect(c.Size()==a.Size() && !std::memcmp(c.mBegin,a.mBegin,a.Size()));
    Expect((a.mBegin==b.mBegin)==shared && (a.mBegin==c.mBegin)==writable);
    auto input = Open(name);
    Expect(input.object);
    c.mBegin[0] ^= 0x37;
    Bytes out(bytes.size()+1);
    Expect(input.Read(out.data(),U(out.size()))==bytes.size());
    Expect(!input.Read(out.data(),1) && !std::memcmp(out.data(),a.mBegin,a.Size()));
    c.mBegin[0] ^= 0x37;
    std::printf("%u%d%d ",U(bytes.size()),shared,writable);
}
static int RealArchive() {
    _setmode(_fileno(stdout),_O_BINARY);
    char path[1024];
    Expect(std::fgets(path,sizeof path,stdin));
    path[std::strcspn(path,"\r\n")] = 0;
    auto zip = MountFile(path);
    Expect(zip);
    char member[1024];
    while (std::fgets(member,sizeof member,stdin)) {
        member[std::strcspn(member,"\r\n")] = 0;
        auto name = std::string(path)+"/"+member;
        auto bytes = Read(name.c_str());
        U size = U(bytes.Size());
        Expect(size && std::fwrite(&size,4,1,stdout)==1);
        Expect(std::fwrite(bytes.mBegin,1,size,stdout)==size);
    }
    return 0;
}
static int Run(int argc, char** argv) {
    if (argc>1 && !std::strcmp(argv[1],"--archives")) return RealArchive();
    Begin();
    Expect(!_mkdir("tmp_diskread") && !_chdir("tmp_diskread"));
    int cases = argc>1 ? std::atoi(argv[1]) : 32;
    const char* file = "tmp_diskread.scd";
    const char* outer = "tmp_diskread_outer.scd";
    const char* member = "tmp_DiskRead.SCD/Some/THING.BIN";
    const char* nested = "Tmp_DISKRead_Outer.Scd/InNER.scd";
    const char* deep = "tmp_diskread_outer.scd/inner.SCD\\some\\Thing.bin";
    for (int i=0; i<cases; ++i) {
        U x = U(i)*2654435761u;
        auto key = "#"+Encode(x);
        Expect(Decode((key+".scd").c_str())==x);
        std::printf("%d %s %08x %08x %s ",i,key.c_str(),Decode("#000000AF"),Decode("a"),Normalize(member).c_str());
        SetError(i%10);
        std::printf("e%u ",U(LastError().size()));
        Bytes data(1+(x%8192));
        for (auto& c : data) { x=x*1664525u+1013904223u; c=char(x>>24); }
        auto zip = Archive("Some/Thing.bin",data);
        Save(file,zip);
        Compare(file,zip,false,false);
        Preload("TMP_DISKREAD.SCD");
        Preload(file);
        Compare(file,zip,true,true);
        if (i%2) Evict(file);
        else Clear();
        Compare(file,zip,false,false);
        auto handle = MountFile(file, i%2 ? "Alias" : nullptr);
        auto second = MountFile("TMP_DISKREAD.SCD");
        Expect(handle && handle==second);
        auto third = second;
        handle = third;
        second.reset();
        handle.reset();
        Compare(member,data,true,false);
        auto held = Read(member);
        third.reset();
        Expect(!Read(member).Size() && !Copy(member).Size());
        auto error = LastError();
        Expect(!error.empty() && !std::memcmp(held.mBegin,data.data(),data.size()));
        for (unsigned char ch : error) std::printf("%02x",unsigned(ch));
        Expect(!std::remove(file));
        Expect(!MountFile(file));
        auto missing = Open(file);
        Expect(missing.object && !missing.Read(data.data(),1));
        Save(outer,Archive("Inner.scd",zip));
        auto parent = MountFile(outer);
        auto child = MountFile(nested);
        Expect(parent && child);
        Compare(deep,data,true,false);
        child.reset();
        parent.reset();
        Expect(!std::remove(outer));
        std::puts("ok");
    }
    std::vector<decltype(MountFile(""))> mounts;
    for (int i=0;i<17;++i) {
        std::string path="cache"+std::to_string(i)+".scd";
        auto data=Archive("Data.bin",Bytes(10+i,char(i)));
        Save(path.c_str(),data);
        Preload(path.c_str());
        mounts.push_back(MountFile(path.c_str()));
        Expect(mounts.back());
        Compare(path.c_str(),data,true,true);
    }
    for (int i=0;i<17;++i) {
        int k=(i*7)%17;
        std::string path="cache"+std::to_string(k)+".scd";
        auto item=path+"/Data.bin";
        Compare(item.c_str(),Bytes(10+k,char(k)),true,false);
        mounts[k].reset();
        if (i%2) Evict(path.c_str());
        Expect(!std::remove(path.c_str()));
    }
    Clear();
    Expect(!_chdir("..") && !_rmdir("tmp_diskread"));
    End();
    return 0;
}
#undef Expect
} // namespace disk_read
