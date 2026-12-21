#include "bvser.h"
#include "ref_view.h"
#include "../prefetch_wire.h"

namespace prefetchtest {
using bvser32::U;
using bvser32::Slot;
using bvser32::Word;
using Id=reftest::Text;
static U type;
static void Register() {
    bvser32::Redirect();
    Call(0x10655e0);
    Call(0x1065600);
    type=bvser32::Lookup(0x152f93c);
    Check(type==0x18cd5f8 && Word(type+8)==sizeof(Id) && !Word(type+0x14) && !Word(type+0x1c));
    std::printf("%s %d\n",reinterpret_cast<char*>(Call(Slot(type,3),{0,type})),int(Word(type+12)));
}
static void Finish() {
    Check(Word(type+0x14)==0x4d5bf0 && Word(type+0x1c)==0x4d5bd0);
    Call(0x109af50);
    Call(0x109aef0);
}
static void Set(Id& id,const std::string& s,unsigned route) {
    U ref[]={P(&id),type};
    if (!route) Call(0x4d5da0,{0,0,0,0,P(&id)},{P(s.c_str())});
    else if (route==1) Check(Call(Slot(type,5),{0,type},{P(ref),P(s.c_str())})&255);
    else id.assign(s.data(),s.size());
}
static std::string Get(Id& id) {
    U ref[]={P(&id),type};
    Id out;
    Check(Call(Slot(type,4),{0,type},{P(&out),P(ref)})==P(&out));
    return {reftest::Data(out),out.size};
}
struct Writer : bvser32::Writer {
    using bvser32::Writer::Writer;
    void Save(Id& id,bool raw) {
        if (raw) Call(Word(type+0x14),{},{P(this),P(&id),1,0});
        else Write(type,&id);
    }
};
struct Reader : bvser32::Reader {
    using bvser32::Reader::Reader;
    void Load(Id& id,bool raw) {
        if (raw) Call(Word(type+0x1c),{},{P(this),P(&id),1,0});
        else Read(type,&id);
    }
};
} // namespace prefetchtest
#include "../resourceid_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    prefetchtest::Run(argc>1 ? std::atoi(argv[1]) : 512,"resourceid_orig.tmp");
}
