#include "disk_fixture.h"
#include <direct.h>

namespace disk_catalog {
using namespace disk_fixture;
static void Put(Bytes& raw,U pos,U value) { std::memcpy(raw.data()+pos,&value,4); }

// A packed MFDB section with fixups, directory and archive tables, and
// both local and archived records. Use a stored zlib block for portability.
static Bytes Catalog(const Bytes& payload) {
    const char* directories[]{"","assets","assets/nested","assets2","other"};
    const char* names[]{"entry.bin","local.txt","noext","one.dds","test.dds","three.dds","z.lua"};
    constexpr U numFiles=7, start=28+5*4+4;
    Bytes raw(start+24*numFiles);
    std::vector<U> slots{8,16,24};
    Put(raw,0,1);
    Put(raw,4,5); Put(raw,8,28);
    Put(raw,12,1); Put(raw,16,48);
    Put(raw,20,numFiles); Put(raw,24,start);
    auto text=[&](U slot,const char* s) {
        slots.push_back(slot);
        Put(raw,slot,U(raw.size()));
        raw.insert(raw.end(),s,s+std::strlen(s)+1);
    };
    for (U i=0;i<5;++i) text(28+4*i,directories[i]);
    text(48,"catalog.scd");
    for (U i=0;i<numFiles;++i) {
        U pos=start+24*i;
        Put(raw,pos,i<4 ? 1 : i-2);
        text(pos+4,names[i]);
        Put(raw,pos+8,i==2 || i==3);
        Put(raw,pos+12,i ? ~0u : 0);
        Put(raw,pos+16,0);
        Put(raw,pos+20,i ? 17*i : U(payload.size()));
    }
    Bytes out(32+(((slots.size()+1)*4+31)&~size_t(31)));
    std::memcpy(out.data(),"MFDB",4);
    Put(out,4,7);
    Put(out,16,U(raw.size())+11);
    Put(out,20,U(raw.size()));
    Put(out,24,U(slots.size()));
    Put(out,28,1);
    for (U i=0;i<slots.size();++i) Put(out,32+4*i,slots[i]);
    Add(out,0x010178,3);
    Add(out,U(raw.size()),2);
    Add(out,~U(raw.size()),2);
    U a=1,b=0;
    for (unsigned char c:raw) {
        out.push_back(char(c));
        a=(a+c)%65521;
        b=(b+a)%65521;
    }
    for (U x:{b>>8,b,a>>8,a}) out.push_back(char(x));
    return out;
}

static void Emit(const char* p,U n) {
    Expect(std::fwrite(&n,4,1,stdout)==1);
    if (n) Expect(std::fwrite(p,1,n,stdout)==n);
}
static int Real() {
    _setmode(_fileno(stdout),_O_BINARY);
    Expect(Load("../../../SC2 Game Copy",true));
    auto fonts=MountFile("../../../SC2 Game Copy/gamedata/fonts.scd");
    auto ui=MountFile("../../../SC2 Game Copy/gamedata/ui.scd");
    Expect(fonts && ui);
    char line[1024];
    while (std::fgets(line,sizeof line,stdin)) {
        line[std::strcspn(line,"\r\n")]=0;
        const char* path=line+1;
        auto resolved=Resolve(path);
        Info info{};
        Expect(Stat(path,&info) && !resolved.empty());
        Emit(resolved.c_str(),U(resolved.size()));
        auto virtualName=Name(resolved.c_str());
        Emit(virtualName.c_str(),U(virtualName.size()));
        Emit(reinterpret_cast<const char*>(&info),sizeof info);
        if (*line=='+') {
            auto bytes=Read(resolved.c_str());
            Expect(bytes.Size()==info.size);
            Emit(bytes.mBegin,U(bytes.Size()));
        }
    }
    return 0;
}
static int Run(int argc,char** argv) {
    if (argc>1 && !std::strcmp(argv[1],"--archives")) return Real();
    int n=argc>1 ? std::atoi(argv[1]) : 32;
    const char* root="tmp_diskcatalog";
    const char* toc="tmp_diskcatalog/toc.win.bdf";
    const char* archive="tmp_diskcatalog/catalog.scd";
    const char* alternate="tmp_diskcatalog/alt.scd";
    Expect(!_mkdir(root));
    Expect(!HasCatalog() && !Load(root,true));
    std::printf("[%s]\n",Root().c_str());
    Expect(Resolve("/assets/entry.bin").empty() && !Stat("/assets/entry.bin",nullptr));
    for (int i=0;i<n;++i) {
        Bytes payload(2+size_t(i*431%10000),char(i));
        auto data=Catalog(payload);
        Save(toc,data);
        auto zip=Archive("Assets/Entry.bin",payload);
        Save(i%2 ? alternate : archive,zip);
        Expect(LoadBdf(toc,(i&1)!=0)==0);
        Expect(Load(i%4==1 ? "tmp_diskcatalog/inside/.." : "TMP_DiskCatalog",i%3!=1));
        std::printf("%d %s ",i,Root().c_str());
        for (const char* p:{"/assets/entry.bin","\\assets\\entry.bin","assets/entry.bin","/ASSETS/entry.bin",
                            "/assets/local.txt","/assets/noext","/assets/one.dds","/assets/nested/test.dds",
                            "/assets2/three.dds","/other/z.lua","/other/file/with.dots/test.bin","/missing"}) {
            auto result=Resolve(p);
            Info info{77,88,99};
            bool exists=Stat(p,&info);
            Expect(exists==Stat(p,nullptr));
            std::printf("[%s,%s,%u,%u,%u,%u]",result.c_str(),Name(result.c_str()).c_str(),
                        unsigned(exists),info.flags,info.size,unsigned(info.fileTime));
        }
        for (auto dir:{"/","/ASSETS/","\\ASSETS\\","asset","assets/nested","other"})
            for (auto mask:{"*.DDS","*","?.l?a"})
                for (bool recurse:{false,true}) {
                    std::vector<std::string> out{"first"};
                    List(dir,mask,recurse,out);
                    std::printf(" %zu",out.size());
                    for (auto& name:out) std::printf(":%s",name.c_str());
                }
        auto mount=MountFile(i%2 ? alternate : archive,i%2 ? archive : nullptr);
        Expect(mount);
        auto key=Resolve("/assets/entry.bin");
        Expect(!key.empty());
        auto a=Read(key.c_str());
        auto b=Copy(key.c_str());
        Expect(a.Size()==payload.size() && b.Size()==a.Size() && b.mBegin!=a.mBegin);
        Expect(!std::memcmp(a.mBegin,payload.data(),payload.size()) && !std::memcmp(b.mBegin,a.mBegin,a.Size()));
        auto stream=Open(key.c_str());
        Bytes temp(payload.size());
        Expect(stream.Read(temp.data(),U(temp.size()))==temp.size() && temp==payload);
        std::printf(" %u\n",TestRead(key.c_str(),U(payload.size())));
        mount.reset();
        Expect(!Read(key.c_str()).Size());
        Expect(!std::remove(i%2 ? alternate : archive) && !std::remove(toc));
    }
    Expect(!_rmdir(root));
    return 0;
}
} // namespace disk_catalog
#undef Expect
