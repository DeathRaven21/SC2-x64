#pragma once
#include "sound_trace.h"
#include <vector>

namespace soundtest {
inline U Failure() { return attempt%37; }
inline std::vector<const char*> Args() {
    std::vector<const char*> args{"fixture.exe"};
    if (!Failure()) args.push_back("/nosound");
    if (attempt&1) args.push_back("/verboseaudio");
    if (attempt&2) args.push_back("/profileaudio");
    if ((attempt/7)%6==1) args.push_back("/safemodeaudio");
    if (attempt%3) {
        args.push_back("/streambuffersize");
        args.push_back(attempt%5 ? "160" : "-8");
    }
    return args;
}
inline bool MemoryTest() { std::printf(" mem"); return true; }
inline bool CreateTest() { std::printf(" create"); return Failure()!=1; }
inline void ReleaseTest() { std::printf(" release"); }
inline U VersionTest() { return Failure()==2 ? 0x41001 : 0x42603; }
inline bool DriversTest(int& n) {
    n=Failure()==3 ? 0 : 1;
    std::printf(" enum");
    return Failure()!=4;
}
inline bool CapsTest(U& caps,int& mode) {
    caps=(attempt&1) ? 2 : 0;
    mode=5;
    std::printf(" caps");
    return Failure()!=5;
}
inline bool SpeakerTest(int mode) { std::printf(" speaker%d",mode); return Failure()!=(mode==2 ? 13 : 6); }
inline bool FileTest(int alignment) { std::printf(" files%d",alignment); return Failure()!=7; }
inline bool BufferTest(U n,U unit) { std::printf(" buf%u:%u",n,unit); return Failure()!=8; }
inline bool DSPBufferTest(U n,int count) { std::printf(" dsp%u:%d",n,count); return Failure()!=9; }
inline bool DriverTest(char* name,U n) {
    Check(n==256);
    std::strcpy(name,attempt%4==1 ? "mock SigmaTel system" : "Mock");
    std::printf(" driver");
    return Failure()!=10;
}
inline bool FormatTest(int rate,int format,int channels,int inputs,int resample) {
    std::printf(" F%d:%d:%d:%d:%d",rate,format,channels,inputs,resample);
    return Failure()!=11;
}
inline bool InitializeTest(int channels,U flags) {
    std::printf(" I%d:%x",channels,flags);
    return flags ? Failure()<12 || Failure()>14 : Failure()!=14;
}
inline bool StartProfileTest() { std::printf(" profile"); return Failure()!=15; }
inline void StopProfileTest() { std::printf(" unprofile"); }
inline bool LoadTest(const char* path,const char* key,U flags) {
    std::printf(" project(%s:%d:%u)",path,!!key,flags);
    if (key) {
        Check(!std::strcmp(key,"B2A7BB00"));
        return (attempt%3==0) || std::strstr(path,"dlc1");
    }
    return attempt%5!=1 && (attempt%3==0 || std::strstr(path,"second"));
}
inline int CountTest() { std::printf(" projects"); return 3; }
inline bool ProjectTest(int index) { std::printf(" p%d",index); return index!=1; }
inline int CountGroups(int project) { std::printf(" groups%d",project); return 3; }
inline bool GroupTest(int id) { std::printf(" g%d",id); return id%10!=1; }
inline bool FindTest(const char* name) { std::printf(" find%s",name); return attempt%5!=3; }
inline bool PreloadGroupTest(int id) {
    std::printf(" G%d",id);
    return Failure()!=16 || id!=2;
}
inline void UnloadTest(int id,bool force) { std::printf(" U%d:%d",id,force); }
inline bool HasGroupTest() { std::printf(" group"); return Failure()!=17; }
inline bool DuckTest(const char* name,U version,int channels) {
    std::printf(" duck(%s:%u:%d)",name,version,channels);
    return Failure()!=18;
}
inline bool ProcessorTest(int type) { std::printf(" type%d",type); return Failure()!=19; }
inline bool AttachTest(bool duck) { std::printf(" attach%d",duck); return Failure()!=(duck ? 20 : 21); }
inline void DescribeTest(U index) { std::printf(" D%u",index); }
inline void AdjustTest(U index,float value) { std::printf(" S%u:%08x",index,Bits(value)); }
inline void WarmTest(const char* path,bool preload) { std::printf(" %c%s",preload ? '+' : '-',path); }
inline std::vector<std::string> ListTest(const char* root,const char* pattern,bool recurse) {
    std::printf(" list(%s:%s:%d)",root,pattern,recurse);
    if (attempt%8==7) return {};
    return {"/sounds/mod/first.fev","second.fev","third.fev"};
}
inline std::string ResolveTest(const char* path) { return std::string("resolved/")+path; }
inline bool ProfileMemory() { return attempt%3==0 || Failure()==16; }
inline void Inspect(bool connected,bool safe,bool loaded,int lod,unsigned pending,
                    const void* preset,const void* compressor) {
    std::printf(" <%d:%d:%d:%d:%u:%08x:%08x>",connected,safe,loaded,lod,pending,
                connected ? Hash(preset,124) : 0,Hash(compressor,16));
}
} // namespace soundtest
