#include "sound_events.h"
namespace soundtest {
struct Handle {
    Event* event;
    stats32::Text name{};
    Handle() { Call(0x5126a0,{P(this)}); }
    ~Handle() { Call(0x4034a0,{0,P(&name)}); }
};
static void SetGlobal(const char* name,float v) { Text key(name); Call(0x512320,{P(&key)},{Bits(v)}); }
static void Options(EventSystem& sys,bool connected,bool disable,bool verbose,bool enforce,bool delay,int lod) {
    Word(manager)=connected ? P(&sys) : 0;
    *reinterpret_cast<bool*>(0x18ca4cd)=disable;
    *reinterpret_cast<bool*>(0x18ca4ab)=verbose;
    *reinterpret_cast<bool*>(0x18ca4cc)=verbose;
    *reinterpret_cast<bool*>(0x1526abb)=enforce;
    *reinterpret_cast<bool*>(0x1527723)=delay;
    Word(manager+0x118)=lod;
}
static void Acquire(Handle& h,const char* name) {
    std::printf(" +%u",Call(0x511c40,{},{manager,P(name),P(&h)})&255);
}
static void Inspect(Handle& h) {
    std::printf(" (%s:%d:%u)",h.name.c_str(),!!h.event,Call(0x5126c0,{0,P(&h)})&255);
}
static void Adjust(Handle& h,Point p) {
    Call(0x5126e0,{P(&h),P(&p)});
    Text a("playback"),b("?not found in the database"),c("test sound property"),d("absent");
    Call(0x512700,{P(&h),0,0,0,0,P(&a)},{Bits(p.z)});
    Call(0x512700,{P(&h),0,0,0,0,P(&b)},{Bits(p.x)});
    std::printf(" X%08x",CallSSE(0x512750,{P(&h),0,0,0,0,P(&c)}));
    std::printf(" Y%08x",CallSSE(0x512750,{P(&h),0,0,0,0,P(&d)}));
    Call(0x512940,{0,0,0,0,0,P(&h)});
}
static void Start(Handle& h) { Call(0x5127a0,{0,0,0,0,0,P(&h)}); }
static void Replay(Handle& h) { Call(0x5128e0,{P(&h)}); }
static void Stop(Handle& h,bool immediate) { Call(0x512920,{0,U(immediate),0,0,P(&h)}); }
static void Update(float dt) { Call(0x511150,{0,manager},{Bits(dt)}); }
struct Record {
    Point position;
    stats32::Text text;
    int lifetime,color;
};
static_assert(sizeof(Record)==0x30);
static void Show(EventSystem& system) {
    struct List { U prefix[4]; stats32::Vector<Record> records; } list{};
    Call(0x5124b0,{},{P(&list)});
    Event* values[7]{};
    for (int i=0;i<6;++i) values[i]=system.events+i;
    auto& events=*reinterpret_cast<stats32::Vector<Event*>*>(manager+0x3c);
    events={0,values,values+7,values+7};
    Call(0x5124b0,{},{P(&list)});
    Call(0x5124b0,{},{P(&list)});
    events={};
    for (auto* p=list.records.begin;p!=list.records.end;++p) {
        Label(p->position,p->text.c_str(),p->lifetime,p->color);
        Call(0x4034a0,{0,P(&p->text)});
    }
    std::free(list.records.begin);
}
static void Snapshot() {
    auto* voice=reinterpret_cast<Event*>(Word(manager+0x12c));
    auto* stat=reinterpret_cast<stats32::Node*>(Word(0x18f82fc));
    std::printf(" <%d:%u:%u:%08x:%d>",voice ? voice->id : -1,
                (Word(manager+0x54)-Word(manager+0x50))/4,Word(manager+0x10),
                Word(manager+4),stat ? stat->mValue : -1);
}
} // namespace soundtest
#include "../soundevents_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return soundtest::Run(argc>1 ? std::atoi(argv[1]) : 512);
}
