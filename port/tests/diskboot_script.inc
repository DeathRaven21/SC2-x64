#include "disk_fixture.h"
#include <direct.h>

namespace disk_boot {
using namespace disk_fixture;

static void Write(const char* path,const std::string& data) {
    Save(path,Bytes(data.begin(),data.end()));
}

static int Run(int n) {
    const char* root="tmp_diskboot";
    const char* file="tmp_diskboot/GameDataPath.lua";
    const char* cache="tmp_diskboot/data/hold.txt";
    const char* data="tmp_diskboot/data";
    const char* zip="tmp_diskboot/package.scd";
    const std::string chunk="answer=prefix..'loaded' return 41,42";
    Expect(!_mkdir(root) && !_mkdir(data));
    Write(cache,"before");
    Save(zip,Archive("main.lua",Bytes(chunk.begin(),chunk.end())));
    Prepare();
    std::printf("%s\n",Launch().c_str());
    auto command=Delete("synthetic name.txt");
    std::printf("shell return %d\n",command);

    const char* folders[]={"DESKTOP","PERSONAL","CSIDL_FAVORITES","CSIDL_STARTUP","CSIDL_RECENT",
        "SENDTO","BITBUCKET","STARTMENU","MYDOCUMENTS","MYMUSIC","MYVIDEO","DESKTOPDIRECTORY",
        "FONTS","TEMPLATES","COMMON_STARTMENU","COMMON_PROGRAMS","COMMON_STARTUP","COMMON_DESKTOPDIRECTORY",
        "APPDATA","LOCAL_APPDATA","COMMON_FAVORITES","COMMON_APPDATA","PROGRAM_FILES","MYPICTURES",
        "PROFILE","SYSTEMX86","PROGRAM_FILESX86","PROGRAM_FILES_COMMON","PROGRAM_FILES_COMMONX86",
        "COMMON_TEMPLATES","COMMON_DOCUMENTS","COMMON_MUSIC","COMMON_PICTURES","COMMON_VIDEO","personal"};
    for (int i=0;i<n;++i) {
        const char* scripts[]={"path=4","path={","error('runtime')","path=nil"};
        std::string script="path={{dir='data',mountpoint='/m'},{dir='*.scd',mountpoint='/z'}}\n";
        script+="hook={LaunchDir,InitFileDir,'hook_"+std::to_string(i)+"',SHGetFolderPath('"+
            folders[i%35]+"',true) or 'absent'}\n";
        script+="protocols={'test','long protocol path',42,'abc','\\195\\169'}\ncachedFiles={'/m/hold.txt','/absent'}\n";
        if (i%4==1) script+="toc_root='tmp_diskboot'\n";
        if (i%11==3) script+="hook=nil protocols=44 cachedFiles=nil\n";
        if (i%9==6) script.insert(0,"\xef\xbb\xbf");
        Write(file,script);
        const char* argv[]={"host","/InIt","extra/../GameDataPath.lua"};
        bool overrideFile=(i%2)!=0;
        bool ok=Initialize(overrideFile?"missing.lua":"GameDataPath.lua",overrideFile?3:1,argv);
        Expect(ok);
        Describe();
        auto scriptName=Resolve("/z/main.lua");
        Expect(!scriptName.empty());
        Execute(scriptName.c_str(),i%2!=0);
        if (i==0) {
            auto local=Resolve("/m/hold.txt");
            Expect(!local.empty());
            Write(cache,"on first use");
            auto first=Read(local.c_str());
            Write(cache,"later change");
            auto again=Read(local.c_str());
            std::printf("cached[%s|%s]",first.c_str(),again.c_str());
            Expect(first=="on first use" && first==again);
        }
        Write(file,scripts[i%4]);
        Expect(!Initialize("GameDataPath.lua",1,argv));
        Expect(!Initialize("missing.lua",1,argv));
        Expect(Resolve("/z/main.lua")==scriptName);
        if (i%4==0) {
            Write(file,"path={{dir='data',mountpoint='/different'}}\nhook={'ignored'} protocols={'ignored'}");
            Reload(root);
            Describe();
            Expect(!Resolve("/different/hold.txt").empty());
            Write(file,"path=nil");
            Reload(root);
            Expect(!Resolve("/different/hold.txt").empty());
        }
        std::puts("");
    }
    Finish();
    Expect(!std::remove(zip) && !std::remove(cache) && !std::remove(file) && !_rmdir(data) && !_rmdir(root));
    return 0;
}
} // namespace disk_boot
#undef Expect
