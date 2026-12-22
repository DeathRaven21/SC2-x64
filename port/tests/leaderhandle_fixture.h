#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace leaderhandle {
using U=unsigned;
using ID=std::uint64_t;
inline U trial,requests,reads;
inline std::string key;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"leaderboard %u %d\n",trial,line);std::abort(); }
}
inline ID Handle(U part) { return (ID(0x80100000+part)<<32) | (trial*0x21745+part); }
inline ID Player() { return trial%3==0?0:Handle(1); }
inline ID Board() { return Handle(2); }
inline ID Entries() { return Handle(3); }
inline const char* Title() {
    const char* titles[]{"BreadButtered","BREADBUTTERED_long","Patch_1.25","extraButter1",
                         "Uni_Scene","custom","Custom_test","Patch_1","plain"};
    return titles[trial%9];
}
inline bool Prefix() { return trial%5==3; }
inline bool Available() { return trial&1; }
inline const char* Custom() { return trial%7?"Custom":""; }
inline bool Display() { return trial&8; }
inline int Count() { return int(trial%4)-1; }
inline bool Simple() { return trial&2; }
inline bool Found() { return trial%7!=4; }
inline bool Error() { return trial%11==2; }
inline bool DownloadError() { return trial&32; }
inline bool Keep() { return trial%13==3; }
inline int Score() { return trial%9==1?0x7fffffff:int(trial*37)-11011; }
inline void Listen(U kind,ID call,bool add) {
    Check(kind==0x450 || kind==0x451);
    std::printf(" %c%x.%llx",add?'+':'-',kind,(unsigned long long)call);
}
inline ID Find(const char* name,U order,U display) {
    std::printf(" find(%s,%u,%u)",name,order,display);
    key=name;
    ++requests;
    return trial%17==0?0:Handle(20+requests);
}
inline std::string Name(ID id) {
    Check(id==Board());
    std::string value=key;
    if (trial%5==1) value="different";
    if (trial%5==2) value[0]^=32;
    std::printf(" name[%s]",value.c_str());
    return value;
}
inline ID Download(ID id,int kind,int first,int last) {
    Check(id==Board() && kind==1 && !first && !last);
    std::printf(" get");
    ++reads;
    return trial%19?Handle(40+reads):0;
}
inline void Read(ID id,int index) {
    Check(id==Entries() && index==0);
    std::printf(" read");
}
inline void Log(const std::string& s) { std::printf(" log[%s]",s.c_str()); }
inline void Write(ID id,U method,int score) {
    std::printf(" set%llx.%u.%d",(unsigned long long)id,method,score);
}
inline void Show(const char* name,bool done,ID board,ID player,int rank,int score,int details,
                 ID find,ID download,bool bread,bool patch,bool extra,bool custom) {
    std::printf(" [%s.%d.%llx.%llx.%d.%d.%d.%llx.%llx.%d%d%d%d]",name,done,(unsigned long long)board,
        (unsigned long long)player,rank,score,details,(unsigned long long)find,
        (unsigned long long)download,bread,patch,extra,custom);
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        requests=reads=0;
        std::printf("%u",trial);
        {
            Probe probe;
            probe.ShowState();
            probe.Request("",false);
            probe.Request(Title(),Prefix());
            if (trial%4==1) probe.Request(Title(),Prefix());
            probe.ShowState();
            if (!Keep() && probe.Pending(false)) {
                if (!(trial&4)) probe.FindResult(true);
                probe.FindResult(false);
                probe.ShowState();
                if (trial%6!=1 && probe.Pending(true)) {
                    probe.DownloadResult(true);
                    probe.DownloadResult(false);
                    if (Simple()) {
                        probe.DownloadResult(false);
                        probe.FindResult(false);
                    }
                    probe.ShowState();
                    if (trial%3==1) {
                        probe.WriteValue(-72);
                        probe.Increment();
                    }
                }
            }
            if (trial%9==2) {
                probe.Request("another much longer board",false);
                if (probe.Pending(false)) probe.FindResult(false);
                probe.ShowState();
            }
            if (trial%13==0) {
                probe.Request("Patch_1.25",false);
                if (probe.Pending(false)) probe.FindResult(false);
                if (probe.Pending(true)) probe.DownloadResult(false);
                probe.ShowState();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace leaderhandle
