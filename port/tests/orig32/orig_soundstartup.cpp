#include "sound_mixer.h"
#include "../sound_boot.h"

namespace soundtest {
struct Group {
    U* slots;
    int id;
    static U __stdcall Preload(Group* g,U flags,U mode) {
        Check(!flags && !mode);
        return !PreloadGroupTest(g->id);
    }
    static U __stdcall Unload(Group* g,U event,U force) {
        Check(!event);
        UnloadTest(g->id,force!=0);
        return 0;
    }
    Group() {
        static U methods[]{0,Method(Preload),Method(Unload)};
        slots=methods;
    }
};
struct Project {
    U* slots;
    int id;
    Group group;
    static U __stdcall Get(Project* p,int index,U force,Group** out) {
        Check(!force);
        p->group.id=p->id*10+index;
        *out=&p->group;
        return !GroupTest(p->group.id);
    }
    static U __stdcall Count(Project* p,int* out) { *out=CountGroups(p->id); return 0; }
    Project() {
        static U methods[]{0,0,0,Method(Get),Method(Count)};
        slots=methods;
    }
};
struct Host : System {
    Project project;
    Group voice;
    static U __stdcall Initialize(Host*,int n,U flags,U extra,U mode) {
        Check(!extra && !mode);
        return !InitializeTest(n,flags);
    }
    static U __stdcall Release(Host*) { ReleaseTest(); return 0; }
    static U __stdcall Version(Host*,U* v) { *v=VersionTest(); return 0; }
    static U __stdcall GetLow(Host*,U* out) { *out=123; return 0; }
    static U __stdcall Load(Host*,const char* file,U* info,U result) {
        Check(!result && info[0]==24 && !info[2] && !info[3] && !info[5]);
        return !LoadTest(file,reinterpret_cast<const char*>(info[1]),info[4]);
    }
    static U __stdcall ProjectAt(Host* host,int index,Project** out) {
        host->project.id=index;
        *out=&host->project;
        return !ProjectTest(index);
    }
    static U __stdcall CountProjects(Host*,int* out) { *out=CountTest(); return 0; }
    static U __stdcall FindGroup(Host* host,const char* name,U force,Group** out) {
        Check(!force);
        host->voice.id=77;
        *out=&host->voice;
        return !FindTest(name);
    }
    static U __stdcall HasGroup(Category* category,U* out) {
        Check(category->id==4);
        *out=124;
        return !HasGroupTest();
    }
    Host() {
        slots[0]=Method(Initialize);
        slots[1]=Method(Release);
        slots[5]=Method(Version);
        slots[7]=Method(GetLow);
        slots[9]=Method(Load);
        slots[12]=Method(ProjectAt);
        slots[13]=Method(CountProjects);
        slots[18]=Method(FindGroup);
        cats[15]=Method(HasGroup);
    }
};
static Host* active;
static U __stdcall Memory(U start,U size,U alloc,U grow,U release,U flags) {
    Check(!start && !size && alloc==0x50f5c0 && grow==0x50f5d0 && release==0x50f5f0 && flags==~0u);
    return !MemoryTest();
}
static U __stdcall Create(Host** out) {
    if (!CreateTest()) return 1;
    *out=active;
    return 0;
}
static U __stdcall Drivers(U low,int* n) { Check(low==123); return !DriversTest(*n); }
static U __stdcall Caps(U low,U driver,U* caps,U min,U max,int* mode) {
    Check(low==123 && !driver && !min && !max);
    return !CapsTest(*caps,*mode);
}
static U __stdcall Speaker(U low,int mode) { Check(low==123); return !SpeakerTest(mode); }
static U __stdcall Files(U low,U open,U close,U read,U seek,int align) {
    Check(low==123 && open==0x50f600 && close==0x50f6a0 && read==0x50f6c0 && seek==0x50f730);
    return !FileTest(align);
}
static U __stdcall Buffer(U low,U size,U unit) { Check(low==123); return !BufferTest(size,unit); }
static U __stdcall DSPBuffer(U low,U size,int count) { Check(low==123); return !DSPBufferTest(size,count); }
static U __stdcall Driver(U low,U index,char* name,U n,U guid) {
    Check(low==123 && !index && !guid);
    return !DriverTest(name,n);
}
static U __stdcall Format(U low,int a,int b,int c,int d,int e) {
    Check(low==123);
    return !FormatTest(a,b,c,d,e);
}
static U __stdcall StartProfile(Host* host,U flags) {
    Check(active==host && !flags);
    return !StartProfileTest();
}
static U __stdcall StopProfile() { StopProfileTest(); return 0; }
static U __stdcall Duck(U low,U* desc,U* out) {
    Check(low==123 && desc[13]==0x511e80);
    const bool created=DuckTest(reinterpret_cast<const char*>(desc),desc[8],int(desc[9]));
    *out=created ? 125 : 0;
    return !created;
}
static U __stdcall Processor(U low,int type,U* out) {
    Check(low==123);
    const bool created=ProcessorTest(type);
    *out=created ? 126 : 0;
    return !created;
}
static U __stdcall Attach(U low,U dsp,U link) {
    Check(!link && ((low==123 && dsp==126) || (low==124 && dsp==125)));
    return !AttachTest(low==124);
}
static U __stdcall Describe(U dsp,U index,U,U,U,U n,U,U) {
    Check(dsp==126 && n==256);
    DescribeTest(index);
    return 0;
}
static U __stdcall Adjust(U dsp,U index,float value) {
    Check(dsp==126);
    AdjustTest(index,value);
    return 0;
}
static void __cdecl Preload(const char* name) { WarmTest(name,true); }
static void __cdecl Evict(const char* name) { WarmTest(name,false); }
static void __cdecl Once(U,U) {}
static stats32::Text* __thiscall Resolve(U,stats32::Text* out,const char* path,U info) {
    Check(!info);
    stats32::Init(*out,ResolveTest(path).c_str());
    return out;
}
static void __thiscall List(U,const char* root,const char* pattern,U recurse,console32::Args* out) {
    for (const auto& value:ListTest(root,pattern,recurse!=0)) {
        Text t(value.c_str());
        Call(0x414940,{P(out)},{P(&t)});
    }
}
static int64_t __cdecl Ticks() { static int n=0; return ++n; }
static void __stdcall Enter(CRITICAL_SECTION* section) {
    if (P(section)!=0x18ca430) EnterCriticalSection(section);
}
static void __stdcall Leave(CRITICAL_SECTION* section) {
    if (P(section)!=0x18ca430) LeaveCriticalSection(section);
}
static void Prepare() {
    SetImport(0x10c5488,reinterpret_cast<void*>(Enter));
    SetImport(0x10c5484,reinterpret_cast<void*>(Leave));
    bvser32::Redirect();
    stats32::PrepareValues();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    HookJump(0xf02aef,reinterpret_cast<void*>(Log));
    HookJump(0xb81330,reinterpret_cast<void*>(Ticks));
    HookJump(0xe27400,reinterpret_cast<void*>(Memory));
    HookJump(0xdedab0,reinterpret_cast<void*>(Create));
    HookJump(0xe2a563,reinterpret_cast<void*>(Drivers));
    HookJump(0xe2a5b4,reinterpret_cast<void*>(Caps));
    HookJump(0xe2a7f7,reinterpret_cast<void*>(Speaker));
    HookJump(0xe2a752,reinterpret_cast<void*>(Files));
    HookJump(0xe2abe9,reinterpret_cast<void*>(Buffer));
    HookJump(0xe2a704,reinterpret_cast<void*>(DSPBuffer));
    HookJump(0xe2a587,reinterpret_cast<void*>(Driver));
    HookJump(0xe2a6a1,reinterpret_cast<void*>(Format));
    HookJump(0xe20f60,reinterpret_cast<void*>(StartProfile));
    HookJump(0xe20db0,reinterpret_cast<void*>(StopProfile));
    HookJump(0xe2ae32,reinterpret_cast<void*>(Duck));
    HookJump(0xe2ae59,reinterpret_cast<void*>(Processor));
    HookJump(0xe2b070,reinterpret_cast<void*>(Attach));
    HookJump(0xe2b7ad,reinterpret_cast<void*>(Attach));
    HookJump(0xe2bd00,reinterpret_cast<void*>(Describe));
    HookJump(0xe2bc84,reinterpret_cast<void*>(Adjust));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x475260,reinterpret_cast<void*>(Preload));
    HookJump(0x475380,reinterpret_cast<void*>(Evict));
    Word(0x18ca78c)=Bits(0.125f);
    Word(0x18ca790)=8;
    static U methods[]{0,0,0,Method(Resolve),0,0,Method(List)};
    static U table=P(methods),disk[23]{};
    disk[22]=P(&table);
    Word(0x18ca488)=P(disk);
    *reinterpret_cast<unsigned char*>(0x18ca781)=1;
    for (U i=0;i<5;++i) Word(0x18ca7b0+4*i)=i;
}
static void Test() {
    Host host;
    active=&host;
    auto args=Args();
    Word(0x16875a0)=U(args.size());
    Word(0x16875a4)=P(args.data());
    std::memset(reinterpret_cast<void*>(manager),0,0x138);
    Word(0x1936f58)=0;
    Check(Call(0x50fd20)==manager);
    *reinterpret_cast<bool*>(0x18ca4ce)=attempt%11==4;
    *reinterpret_cast<bool*>(manager+0x110)=ProfileMemory();
    Word(manager+0x118)=attempt%4;
    Word(manager)=P(active);
    Text a("VO"),b("category with long name");
    Call(0x5113b0,{0,P(&a),manager},{Bits(0.75f)});
    Call(0x5113b0,{0,P(&b),manager},{Bits(0.5f)});
    Call(0x50fd80,{},{manager});
    Word(manager)=0;
    Call(0x50fd80,{},{manager});
    if (Word(manager)) {
        std::printf(" lod%u",Call(0x510e30,{2,manager})&255);
        Call(0x50f880,{manager},{Bits(42.f)});
    }
    Inspect(Word(manager)!=0,*reinterpret_cast<bool*>(manager+0x111),Word(manager)&&Word(manager+0x134),
            int(Word(manager+0x118)),(Word(manager+0x34)-Word(manager+0x30))/32,
            reinterpret_cast<void*>(manager+0x94),reinterpret_cast<void*>(manager+0x80));
    Call(0x513e60);
    Call(0x513e70);
    Check(Call(0x513e50)==manager);
    Call(0x510570,{0,0,0,0,manager});
    Call(0x510570,{0,0,0,0,manager});
    Check(!Word(manager));
    Finish();
}
} // namespace soundtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    using namespace soundtest;
    Prepare();
    for (U i=0;i<(argc>1 ? U(std::atoi(argv[1])) : 512u);++i) {
        std::printf("\n%u",attempt=i);
        Test();
    }
}
