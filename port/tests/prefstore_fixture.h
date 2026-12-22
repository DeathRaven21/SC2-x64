#pragma once
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <direct.h>
#include <process.h>

namespace storetest {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"profile load check at %d\n",line);std::abort(); }
}
struct Fixture {
    std::string root="tmp_prefload_"+std::to_string(_getpid());
    std::string app=root+"\\Lab\\Project";
    std::wstring folder{root.begin(),root.end()};
    std::wstring command=L"\""+folder+L"\\bin\\game.exe\"";
    std::vector<std::string> files;
    U i=0;
    Fixture() {
        Check(!_mkdir(root.c_str()));
        for (auto suffix:{"\\bin","\\Lab","\\Lab\\Project"}) Check(!_mkdir((root+suffix).c_str()));
        Put(root+"\\Installed.Prefs","value=57;version={major=2};origin='shipped'");
        Put(app+"\\Game.prefs","version={major=1};value=13;origin='player';profile={current=2,profiles={{Name='Else'},{Name='Pilot'}}}");
        Put(app+"\\Long profile filename.prefs","version={major=1};value=91;origin='alternative';profile={current=1,profiles={{NetName='Other'}}}");
        Put(app+"\\Old.prefs","version={major=2};partial=12;value=34");
        Put(app+"\\Broken.prefs","partial=123;value=72;invalid()");
        Put(app+"\\Empty.prefs","partial=31");
    }
    ~Fixture() {
        for (auto& path:files) Check(!std::remove(path.c_str()));
        for (auto suffix:{"\\Lab\\Project","\\Lab","\\bin",""}) Check(!_rmdir((root+suffix).c_str()));
    }
    void Write(const std::string& path,const std::string& body) {
        auto* out=std::fopen(path.c_str(),"wb");
        Check(out && std::fwrite(body.data(),1,body.size(),out)==body.size() && !std::fclose(out));
    }
    void Put(const std::string& path,const std::string& body) {
        Write(path,body);
        files.push_back(path);
    }
    void Select(U index) {
        i=index;
        if (i==48) Write(files.front(),"value=64;partial=14;invalid()");
        if (i==96) {
            Check(!std::remove(files.front().c_str()));
            files.erase(files.begin());
        }
        if (i==144) Put(root+"\\Installed.Prefs","value=65;version={major=3}");
    }
    const char* Name() const {
        static const char* names[]={"Game.prefs","Long profile filename.prefs","Old.prefs",
                                    "Broken.prefs","Empty.prefs","Missing.prefs"};
        return names[i%6];
    }
    std::string Trim(const std::string& text) const {
        return text.compare(0,root.size(),root)==0 ? text.substr(root.size()):text;
    }
    std::string Label(const std::wstring& path) const { return Trim({path.begin(),path.end()}); }
    bool Local(std::wstring& path) const {
        path=folder;
        return i%13!=11;
    }
    bool Create(const std::wstring& path) const {
        std::printf("mkdir<%s> ",Label(path).c_str());
        return i%3!=1;
    }
    bool Exists(const std::wstring& path) const {
        auto name=Label(path);
        std::printf("exists<%s> ",name.c_str());
        if (name.size()>=4 && name.substr(name.size()-4)==".bad") return i%4==0;
        return name.find("Missing.prefs")==std::string::npos;
    }
    bool Rename() const { return i%12<6; }
    bool Open(const std::wstring& path) const {
        std::printf(" open<%s> ",Label(path).c_str());
        return i%7!=3;
    }
    void Closed(const std::string& bytes) const {
        std::printf("saved<%s> ",bytes.c_str());
    }
    bool Publish(const std::wstring& from,const std::wstring& to,bool replace) const {
        std::printf("move<%s,%s,%u> ",Label(from).c_str(),Label(to).c_str(),unsigned(replace));
        return i%5!=2;
    }
};
template<class Client> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U n=argc>1?U(std::atoi(argv[1])):128;
    Fixture files;
    Client client(files);
    client.Before();
    for (U i=0;i<n;++i) {
        files.Select(i);
        std::printf("%u ",i);
        client.Load();
        std::puts("");
    }
    return 0;
}
} // namespace storetest
