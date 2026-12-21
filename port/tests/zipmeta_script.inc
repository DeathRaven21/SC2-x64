#include <direct.h>

namespace zipmeta {
using namespace disk_fixture;
static void Pool(Reader& zip,const Bytes& bytes) {
    U positions[9]{};
    auto acquire=[&](U expected) {
        bool alternate=expected==4 && positions[expected]==0;
        U i=zip.Acquire(alternate ? "tmp_zipmeta/a" : nullptr);
        Expect(i==expected);
        char next=zip.Next(i);
        Expect(next==(i==4 ? char(0x7a) : bytes[positions[i]]));
        std::printf("%u.%u.%02x ",i,positions[i],unsigned(uint8_t(next)));
        ++positions[i];
    };
    for (U i=0;i<8;++i) acquire(i);
    for (U i:{7u,5u,3u,1u}) zip.Release(i);
    for (U i:{1u,3u,5u,7u,8u}) acquire(i);
    for (U round=0;round<6;++round) {
        for (U i=0;i<9;++i) zip.Release((i*7)%9);
        for (U i=0;i<9;++i) acquire(i);
    }
    for (U i=0;i<9;++i) zip.Release(i);
}

static int Run(int count) {
    const char* dir="tmp_zipmeta";
    const char* path="tmp_zipmeta/medium_path_for_pool.scd";
    Expect(!_mkdir(dir));
    Save("tmp_zipmeta/a",Bytes(64,char(0x7a)));
    for (int i=0;i<count;++i) {
        U seed=U(i)*2654435761u;
        std::string name=i%2 ? "a.bin" : "nested/long name-"+std::to_string(i)+".bin";
        Bytes data(1+seed%8191);
        for (auto& c:data) { seed=seed*1664525u+1013904223u; c=char(seed>>24); }
        auto bytes=Archive(name,data);
        auto directory=bytes.size()-22-(46+name.size());
        // Both words form a valid DOS timestamp when read in the order
        // passed to the Win32 conversion function by this build.
        bytes[directory+12]=char(0x21+i%24); bytes[directory+13]=char(0x40+2*(i%14));
        bytes[directory+14]=char(0x21+i%12); bytes[directory+15]=char(0x50+2*(i%4));
        Save(path,bytes);
        {
            Reader reader(path);
            Expect(reader.Count()==1 && reader.Name(0)==name);
            Expect(reader.Size(0)==data.size());
            std::printf("%s.%u.%llu ",reader.Name(0),reader.Size(0),
                        static_cast<unsigned long long>(reader.FileTime(0)));
            reader.Compare(0,data);
            Pool(reader,bytes);
            reader.Compare(0,data);
            if (i==0) reader.Concurrent();
            std::puts("");
        }
        Expect(!std::remove(path));
    }
    Expect(!std::remove("tmp_zipmeta/a"));
    Expect(!_rmdir(dir));
    return 0;
}
} // namespace zipmeta
#undef Expect
