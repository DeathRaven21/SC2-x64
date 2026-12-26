#include "sound_mixer.h"
#include "sound_boot.h"
#include "../src/moho/AudioHost.h"
#include "../src/moho/CommandLine.h"
#include "gpg/Time.h"
namespace soundtest {
struct FS : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override {}
    void AddSearchPath(const char*,const std::string&,bool,const char*) override {}
    std::string Resolve(const char* path,DiskFileInfo* info) override {
        Check(!info);
        return ResolveTest(path);
    }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char* root,const char* pattern,bool recurse) override {
        return ListTest(root,pattern,recurse);
    }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Group : audio::Group {
    int id=0;
    bool Preload() override { return PreloadGroupTest(id); }
    void Unload(bool force) override { UnloadTest(id,force); }
};
struct Project : audio::Project {
    int id=0;
    Group group;
    int GroupCount() override { return CountGroups(id); }
    Group* GroupAt(int i) override {
        group.id=id*10+i;
        return GroupTest(group.id) ? &group : nullptr;
    }
};
struct Processor : audio::Processor {
    void Describe(U index) override { DescribeTest(index); }
    void Set(U index,float value) override { AdjustTest(index,value); }
};
struct Host : audio::Host {
    System system;
    FS fs;
    Project project;
    Group voice;
    Processor duck,compressor;
    void InstallMemory(const audio::Memory& m) override { Check(&m==&memory); MemoryTest(); }
    bool Create(audio::Mixer*& out) override {
        if (!CreateTest()) return false;
        out=&system;
        return true;
    }
    U Version() override { return VersionTest(); }
    void Release() override { ReleaseTest(); }
    bool DriverCount(int& count) override { return DriversTest(count); }
    bool DriverCaps(U& caps,int& mode) override { return CapsTest(caps,mode); }
    bool SetSpeakerMode(int mode) override { return SpeakerTest(mode); }
    bool InstallFiles(const audio::Files& f,int n) override { Check(&f==&files); return FileTest(n); }
    bool StreamBuffer(U n,U unit) override { return BufferTest(n,unit); }
    bool DSPBuffer(U n,int count) override { return DSPBufferTest(n,count); }
    bool DriverName(char* name,U n) override { return DriverTest(name,n); }
    bool SoftwareFormat(int a,int b,int c,int d,int e) override { return FormatTest(a,b,c,d,e); }
    bool Init(int n,U flags) override { return InitializeTest(n,flags); }
    bool StartProfiling() override { return StartProfileTest(); }
    void StopProfiling() override { StopProfileTest(); }
    bool LoadProject(const char* path,Moho::audio::ProjectSource source,U flags) override {
        return LoadTest(path,source==Moho::audio::ProjectSource::Game,flags);
    }
    int ProjectCount() override { return CountTest(); }
    Project* ProjectAt(int index) override {
        project.id=index;
        return ProjectTest(index) ? &project : nullptr;
    }
    Group* FindGroup(const char* key) override {
        voice.id=77;
        return FindTest(key) ? &voice : nullptr;
    }
    bool HasChannelGroup(audio::Category& c) override {
        Check(&c==&system.categories[4]);
        return HasGroupTest();
    }
    Processor* CreateDuck(const char* name,U version,int channels,SoundManager&) override {
        return DuckTest(name,version,channels) ? &duck : nullptr;
    }
    Processor* CreateProcessor(int type) override { return ProcessorTest(type) ? &compressor : nullptr; }
    bool Attach(audio::Processor& dsp,audio::Category* cat) override {
        Check(cat ? &dsp==&duck && cat==&system.categories[4] : &dsp==&compressor);
        return AttachTest(cat!=nullptr);
    }
    CVirtualFileSystem* FileSystem() override { return &fs; }
    void Preload(const char* path) override { WarmTest(path,true); }
    void Evict(const char* path) override { WarmTest(path,false); }
    audio::MemoryUsage Usage() override { return {0,1,2,3,4}; }
};
static void Test() {
    auto args=Args();
    CommandLine cmd(int(args.size()),args.data());
    audio::Settings settings;
    settings.verbose=attempt%11==4;
    Host host;
    SoundManager m(settings);
    m.log=Trace;
    m.profileMemory=ProfileMemory();
    m.lod=int(attempt%4);
    m.system=&host.system;
    m.SetCategoryVolume("VO",0.75f);
    m.SetCategoryVolume("category with long name",0.5f);
    m.Initialize(host,cmd);
    m.system=nullptr;
    m.Initialize(host,cmd);
    if (m.system) {
        std::printf(" lod%d",m.SetLOD(2));
        m.SetCompressor(2,42.f);
    }
    Inspect(m.system!=nullptr,m.safeMode,m.system && m.banksLoaded,m.lod,
            unsigned(m.pendingVolume.size()),&m.reverb,m.compressor);
    m.UnloadEventData();
    m.UnloadVoice();
    m.Shutdown();
    m.Shutdown();
    Check(!m.system && !m.banksLoaded);
}
} // namespace soundtest
int main(int argc,char** argv) {
    using namespace soundtest;
    gpg::time::gLastTicks=INT64_C(1)<<61;
    gpg::time::gFrequency=8;
    gpg::time::gSecondsPerTick=0.125f;
    for (U i=0;i<(argc>1 ? U(std::atoi(argv[1])) : 512u);++i) {
        std::printf("\n%u",attempt=i);
        Test();
    }
}
