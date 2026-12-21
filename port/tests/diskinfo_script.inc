#include <direct.h>
#include <windows.h>

namespace disk_info {
static void Timestamp(const char* path,U n) {
    HANDLE h=CreateFileA(path,FILE_WRITE_ATTRIBUTES,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                         FILE_FLAG_BACKUP_SEMANTICS,nullptr);
    Expect(h!=INVALID_HANDLE_VALUE);
    FILETIME time{n*10000000u,0x01da0000u};
    Expect(SetFileTime(h,nullptr,nullptr,&time));
    CloseHandle(h);
}
static void Print(const char* name,bool archives=false,bool platform=false) {
    Info info{77,88,99};
    bool success=Query(name,&info,archives,platform);
    Expect(success==Query(name,nullptr,archives,platform));
    std::printf("%u:%u:%u:%llu ",unsigned(success),info.flags,info.size,
                static_cast<unsigned long long>(info.fileTime));
}
static int Run(int n) {
    const char* root="tmp_diskinfo";
    const char* physical="tmp_diskinfo/Data.win.DDS";
    const char* virtualName="tmp_DiskInfo/data.dds";
    const char* archive="tmp_diskinfo/pack.SCD";
    const char* member="tmp_DiskInfo/Pack.scd/Textures/asset.WIN.BIN";
    const char* alternate="tmp_DiskInfo/Pack.scd/Textures/asset.bin";
    Expect(!_mkdir(root));
    for (int i=0;i<n;++i) {
        Bytes data(1+unsigned(i*181%16384),char(i));
        Invalidate(root);
        Timestamp(root,U(i+1));
        Print(root);
        Print(physical);
        Write(physical,data);
        Timestamp(physical,U(i+1));
        if (i%2) Expect(SetFileAttributesA(physical,FILE_ATTRIBUTE_READONLY));
        Print(physical);
        Print(physical,true);
        Print(virtualName);
        Print(virtualName,false,true);
        Print(virtualName,true,true);
        if (i%2) Expect(SetFileAttributesA(physical,FILE_ATTRIBUTE_NORMAL));
        data.resize(1+i%20);
        Write(physical,data);
        Timestamp(physical,U(i+2));
        Print(physical);
        Invalidate("TMP_DISKINFO\\DATA.WIN.dds");
        Print(physical);
        Expect(!std::remove(physical));
        Print(physical);
        Invalidate(physical);
        Print(physical);

        auto zip=Archive("Textures/Asset.win.bin",data);
        // Both words form valid DOS dates in either order.
        auto center=zip.size()-22-(46+std::strlen("Textures/Asset.win.bin"));
        zip[center+12]=char(0x21+(i%15)); zip[center+13]=char(0x42);
        zip[center+14]=char(0x22+(i%15)); zip[center+15]=char(0x54);
        Save(archive,zip);
        auto mount=MountFile(archive);
        Expect(mount);
        Print(member,true);
        Print(member);
        Print(alternate,true,true);
        Print(alternate,false,true);
        Print(alternate,true);
        mount.reset();
        Print(member,true);
        Expect(!std::remove(archive));
        std::putchar('\n');
    }
    for (int i=0;i<17;++i) {
        auto name=std::string(root)+"/cached"+std::to_string(i)+".bin";
        Save(name.c_str(),Bytes(17+i,char(i)));
        Timestamp(name.c_str(),U(i+1));
        Print(name.c_str());
        Expect(!std::remove(name.c_str()));
    }
    for (int i=0;i<17;++i) {
        auto name=std::string(root)+"/cached"+std::to_string((i*7)%17)+".bin";
        Print(name.c_str());
        Invalidate(name.c_str());
        Print(name.c_str());
    }
    Expect(!_rmdir(root));
    return 0;
}
} // namespace disk_info
#undef Expect
