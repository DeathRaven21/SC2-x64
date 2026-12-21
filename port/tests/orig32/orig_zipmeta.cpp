#include "disk.h"
#include "../disk_fixture.h"

namespace zipmeta {
using namespace disk_fixture;
using disk32::Text;
using disk32::Slot;
struct Source { U stream,owner; bool inUse; };
struct Entry { U header,owner,cache,weak; };
struct Reader {
    Text path{};
    U stream=0,owner=0;
    stats32::Vector<Source> pool{};
    U mutex[2]{};
    stats32::Vector<Entry> entries{};
    U map[3]{};

    explicit Reader(const char* name) { Expect(Call(0x489550,{},{P(this),P(name)})==P(this)); }
    ~Reader() { Call(0x433860,{},{P(this)}); }
    U Count() const { return U(entries.end-entries.begin); }
    const char* Name(U i) const { return reinterpret_cast<Text*>(Call(0x48a070,{i,P(this)}))->c_str(); }
    U Size(U i) const { return Call(0x48a080,{i,P(this)}); }
    uint64_t FileTime(U i) const { return Call64(0x48a090,{i,P(this)}); }
    void Compare(U i,const Bytes& bytes) {
        struct Buffer { char *data; U owner; char *first,*end; } data{};
        Call(0x48a480,{0,P(this)},{P(&data),i});
        Expect(data.first && U(data.end-data.first)==bytes.size() &&
               !std::memcmp(data.first,bytes.data(),bytes.size()));
        std::printf("%u ",disk32::Word(entries.begin[i].header+0x30));
        Call(0x434c00,{P(&data)});
    }
    U Acquire(const char* alternate) {
        Text other{};
        if (alternate) stats32::Init(other,alternate);
        U index=Call(0x48a290,{},{P(this),P(alternate ? &other : &path)});
        if (alternate) stats32::Take(other);
        Expect(index<U(pool.end-pool.begin) && pool.begin[index].inUse);
        return index;
    }
    char Next(U i) {
        U p=pool.begin[i].stream;
        char c=0;
        Expect(p && Call(Slot(p,3),{0,p},{P(&c),1})==1);
        return c;
    }
    void Release(U i) { pool.begin[i].inUse=false; }
    void Concurrent() {}
};
static_assert(sizeof(Source)==12 && sizeof(Reader)==0x58);
} // namespace zipmeta
#include "../zipmeta_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    disk32::Setup();
    SetImport(0x10c5524,reinterpret_cast<void*>(DosDateTimeToFileTime));
    int result=zipmeta::Run(argc>1 ? std::atoi(argv[1]) : 64);
    disk32::Finish();
    return result;
}
