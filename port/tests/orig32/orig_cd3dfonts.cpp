#include "orig32.h"
#include "statvalues.h"
#include "../cd3dfonts_fixture.h"
#include <cstdarg>

namespace font_test {
using stats32::Text;
using Strings=stats32::Vector<Text>;
struct Buffer {
    char* data;
    U control;
    char* begin;
    char* end;
    U Size() const { return begin ? U(end-begin) : 0; }
    void Drop() { Call(0x434c00,{P(this)}); }
};
struct Header {
    uint16_t flags,method,time,date;
    U compressed,size;
    Text name;
    U local,offset;
};
struct Entry { Header* header; U control,cache,weak; };
struct Zip {
    Text path;
    U stream,owner;
    U unknown[6];
    stats32::Vector<Entry> entries;
    U map[3];
};
static_assert(sizeof(Zip)==0x58 && sizeof(Header)==0x34 && sizeof(Buffer)==16);
static void Copy(Buffer* out,const Bytes& bytes) {
    Check(Call(0xb5abb0,{0,U(bytes.size())},{P(out),P(bytes.data())})==P(out));
}
static void __thiscall List(void*,const char* root,const char* pattern,U recurse,Strings* out) {
    Check(!std::strcmp(root,"/fonts") && !std::strcmp(pattern,"*.ttf*") && recurse==1);
    for (auto& file:files) {
        Text name{};
        stats32::Init(name,file.name.c_str());
        Call(0x414940,{P(out)},{P(&name)});
        Call(0x4034a0,{0,P(&name)});
    }
}
static Text* __thiscall ResolveName(void*,Text* out,const char* name,U option) {
    stats32::Init(*out,Resolve(name,option!=0).c_str());
    return out;
}
static void __stdcall Read(void*,Buffer* out,const char* path) { Copy(out,Data(path)); }
static HANDLE WINAPI AddFont(void* p,DWORD size,void* reserved,DWORD* count) {
    Check(!reserved && !*count);
    Register(p,size);
    *count=1;
    return reinterpret_cast<HANDLE>(1);
}
static void __cdecl Print(const char* fmt,...) {
    char result[1024]{};
    std::va_list args;
    va_start(args,fmt);
    std::vsnprintf(result,sizeof result,fmt,args);
    va_end(args);
    Log(result);
}
static void __cdecl Once() {}
template<class Fn> static U Address(Fn fn) { return P(reinterpret_cast<void*>(fn)); }
static void Setup() {
    static U table[]{0,0,0,Address(ResolveName),0,0,Address(List)};
    static U resolver=P(table), system[23]{};
    system[22]=P(&resolver);
    *reinterpret_cast<U*>(0x18ca488)=P(system);
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x474040,reinterpret_cast<void*>(Read));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Print));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0xbbb7f0,reinterpret_cast<void*>(&std::free));
    SetImport(0x10c5210,reinterpret_cast<void*>(AddFont));
    if (!archives) std::memcpy(reinterpret_cast<void*>(0x133c114),material.data(),material.size());
}
static void Load() { Call(0x433300); }
static Bytes EncodeFixture(const Bytes& archive) {
    struct Decoder {
        U vt,keys[4];
        char* data;
        U capacity,size;
        uint8_t owned,unused,padding,chaining;
        U passes;
    } d{};
    Call(0x434a00,{P(&d)});
    std::memset(d.keys,0,sizeof d.keys);
    d.padding=d.chaining=0;
    d.passes=1;
    Check(Call(0x435a00,{},{P(&d),P(archive.data()),U(archive.size())})&255);
    Bytes encoded(d.data,d.data+d.size);
    Call(0x434b30,{0,P(&d)},{0});
    return encoded;
}
static void Archive(const Bytes& bytes,const Bytes& expected) {
    Buffer input{};
    Copy(&input,bytes);
    U stream[15]{};
    Check(Call(0xb82000,{P(stream),P(&input),0,0,0,input.Size()})==P(stream));
    input.Drop();
    Zip zip{};
    Check(Call(0x489600,{},{P(&zip),P(stream),0})==P(&zip));
    for (auto* key: {"SyNtHeTiC-font.ttF","missing.ttf"}) {
        Text text{};
        stats32::Init(text,key);
        U index=Call(0x48ab90,{P(&text)},{P(&zip)});
        Check(index==(*key=='m' ? ~0u : 0u));
        bool found=index!=~0u;
        U* member=nullptr;
        Check(Call(0x48ac20,{0,0,0,0,P(&zip)},{P(&member),P(&text)})==P(&member));
        Buffer data{},copy{};
        Call(0x48acc0,{P(&text),0,0,0,P(&data),P(&zip)});
        Call(0x48ad00,{P(&text),0,0,0,P(&copy),P(&zip)});
        Check(bool(member)==found && bool(data.begin)==found && bool(copy.begin)==found);
        if (member) {
            Check(member[2]==P(data.begin) && member[3]==P(data.end));
            Check(copy.begin!=data.begin && copy.Size()==expected.size());
            Call(*reinterpret_cast<U*>(member[0]),{0,P(member)},{1});
        }
        data.Drop();
        copy.Drop();
        Call(0x4034a0,{0,P(&text)});
    }
    U count=U(zip.entries.end-zip.entries.begin);
    Check(count>=2);
    std::printf("Z%u ",count);
    for (U i=0; i<count; ++i) {
        Header& h=*zip.entries.begin[i].header;
        std::printf("%s %u %u %u %u ",h.name.c_str(),h.method,h.compressed,h.size,h.local);
        Buffer data{},alias{},copy{};
        Check(Call(0x48a480,{0,P(&zip)},{P(&data),i})==P(&data));
        if (h.method==12) { Check(!data.begin); continue; }
        Call(0x48a480,{0,P(&zip)},{P(&alias),i});
        Call(0x48aaf0,{},{P(&zip),P(&copy),i});
        Check(data.begin && alias.begin==data.begin && copy.begin!=data.begin);
        Check(data.Size()==expected.size() && !std::memcmp(data.begin,expected.data(),data.Size()));
        Check(copy.Size()==expected.size() && !std::memcmp(copy.begin,expected.data(),copy.Size()));
        data.Drop();
        alias.Drop();
        copy.Drop();
        Call(0x48a480,{0,P(&zip)},{P(&data),i});
        Check(data.Size()==expected.size());
        data.Drop();
        std::printf("%u ",h.offset);
    }
    Call(0x433860,{},{P(&zip)});
    Call(*reinterpret_cast<U*>(stream[0]),{0,P(stream)},{0});
}
static void Extra() {
    U* sentinel=static_cast<U*>(std::calloc(1,48));
    sentinel[0]=sentinel[1]=sentinel[2]=P(sentinel);
    reinterpret_cast<uint8_t*>(sentinel)[0x2d]=1;
    U map[]{0,P(sentinel),0};
    Call(0x4339c0,{P(map)});
    Check(!map[1] && !map[2]);
}
} // namespace font_test
#include "../cd3dfonts_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return font_test::Run(argc,argv);
}
