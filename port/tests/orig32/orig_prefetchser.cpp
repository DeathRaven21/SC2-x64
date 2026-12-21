#include "prefetch_fixture.h"

namespace prefetchtest {
static U kinds[3],resources[2],indexed;
static void Setup() {
    Register();
    for (U addr:{0x1065510,0x10655a0,0x1065790,0x10657b0}) Call(addr);
    kinds[0]=Lookup(0x152f7f0);
    kinds[1]=Lookup(0x152f838);
    kinds[2]=Lookup(0x152f810);
    resources[0]=Lookup(0x152d6d8);
    resources[1]=Lookup(0x152dacc);
    for (U type:kinds)
        std::printf("%s %d\n",reinterpret_cast<char*>(Call(Slot(type,3),{0,type})),int(Word(type+12)));
    Check(Word(kinds[2]+8)==sizeof(Handle) && Word(kinds[1]+8)==sizeof(Handles));
    indexed=Call(Slot(kinds[1],6),{0,kinds[1]});
    Check(indexed==kinds[1]+0x64);
}
static void Finish() {
    Check(Word(kinds[2]+0x14)==0x4d8480 && Word(kinds[2]+0x1c)==0x4d8470);
    Check(Word(kinds[0]+0x14)==0x4d1b20 && Word(kinds[0]+0x1c)==0x4d1ad0);
    for (U addr:{0x109b0b0,0x109b050,0x109ae90,0x109ae60,0x109ae30,0x109add0,0x109ad90}) Call(addr);
}
struct Value {
    Handles values{};
    ~Value() { Call(0x4d2610,{0,0,0,0,P(&values)}); }
    U Size() { return Call(Slot(indexed,1),{0,indexed},{P(&values)}); }
    void Resize(U count) { Call(Slot(indexed,2),{0,indexed},{P(&values),count}); }
    Handle* At(U j) {
        U ref[2]{};
        Call(Slot(indexed,0),{0,indexed},{P(ref),P(&values),j});
        Check(ref[1]==kinds[2] && ref[0]==P(values.begin+j));
        return reinterpret_cast<Handle*>(ref[0]);
    }
    void Fill(U j,U index,const char* path) {
        auto* value=At(j);
        Call(0x4d87c0,{P(value)});
        PrefetchStub(value,path,resources[index]);
    }
    void Describe() {
        U ref[]={P(&values),kinds[1]};
        reftest::Text text;
        Call(Slot(kinds[1],4),{0,kinds[1]},{P(&text),P(ref)});
        auto* suffix=std::strstr(reftest::Data(text),", size=");
        Check(suffix!=nullptr);
        std::puts(suffix);
        Handles copy{};
        Call(0x4d4920,{},{P(&copy),P(&values)});
        Check((P(copy.end)-P(copy.begin))/8==Size());
        for (U j=0;j<Size();++j) Check(copy.begin[j].entry==At(j)->entry);
        Call(0x4d2610,{0,0,0,0,P(&copy)});
    }
    void Verify(U j,U index,const char* path) {
        auto* record=At(j)->entry->record;
        Check(resources[index]==record->type && !std::strcmp(path,reftest::Data(record->name)));
    }
    void* Address(U mode) { return mode==2 ? static_cast<void*>(At(0)) : &values; }
};
struct Writer : bvser32::Writer {
    using bvser32::Writer::Writer;
    void Save(Value& value,U mode,bool raw) {
        U type=kinds[mode];
        auto* obj=value.Address(mode);
        if (raw) Call(Word(type+0x14),{},{P(this),P(obj),1,0});
        else Write(type,obj);
    }
};
struct Reader : bvser32::Reader {
    using bvser32::Reader::Reader;
    void Load(Value& value,U mode,bool raw) {
        U type=kinds[mode];
        auto* obj=value.Address(mode);
        if (raw) Call(Word(type+0x1c),{},{P(this),P(obj),1,0});
        else Read(type,obj);
    }
};
} // namespace prefetchtest
#include "../prefetchser_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    prefetchtest::Run(argc>1 ? std::atoi(argv[1]) : 512,"prefetchser_orig.tmp");
}
