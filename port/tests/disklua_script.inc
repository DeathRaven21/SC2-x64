#include "disk_fixture.h"
#include <direct.h>
#include <windows.h>
namespace disk_lua {
using namespace disk_fixture;
static void FixDate(const char* path) {
    HANDLE file=CreateFileA(path,FILE_WRITE_ATTRIBUTES,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                            FILE_FLAG_BACKUP_SEMANTICS,nullptr);
    FILETIME time{1234567,0x01d90000};
    Expect(file!=INVALID_HANDLE_VALUE && SetFileTime(file,nullptr,nullptr,&time));
    CloseHandle(file);
}
static int Run(int n) {
    const char* root="tmp_disklua";
    const char* dir="tmp_disklua/asset";
    const char* file="tmp_disklua/asset/item.win.dds";
    const char* archived="tmp_disklua/zip.scd";
    Expect(!_mkdir(root) && !_mkdir(dir));
    Save(file,Bytes(561,'x'));
    const char* key="folder/data.bin";
    auto archive=Archive(key,Bytes(834,'q'));
    auto pos=archive.size()-22-46-std::strlen(key);
    archive[pos+12]=0x21; archive[pos+13]=0x42;
    archive[pos+14]=0x22; archive[pos+15]=0x54;
    Save(archived,archive);
    FixDate(file);
    FixDate(dir);
    Begin();
    for (int i=0;i<n;++i) {
        const char* names[]{"/asset/item.dds","/asset","/zip/folder/data.bin","/missing.bin"};
        const char* masks[]{"*","*.dds","*.bin","ITEM.*","*.missing"};
        const char* flags[]{"false","true","nil","0","1","'yes'"};
        auto script=std::string("local name='/path/./../next/File")+std::to_string(i)+".ext'\n"
            "local collapse,ok=FileCollapsePath(name)\n"
            "local items=DiskFindFiles('/', '"+masks[i%5]+"')\n"
            "local value=DiskGetFileInfo('"+names[i%4]+"')\n"
            "local resultInfo='missing'\n"
            "if value then\n"
            " local d=value.WriteTime or {}\n"
            " resultInfo=tostring(value.Flags~=nil)..'|'..tostring(value.IsFolder)..'|'..tostring(value.ReadOnly)..'|'.."
            "tostring(value.SizeBytes)..'|'..tostring(value.TimeStamp)..'|'..tostring(d.year)..'|'..tostring(d.month)..'|'.."
            "tostring(d.mday)..'|'..tostring(d.wday)..'|'..tostring(d.hour)..'|'..tostring(d.minute)..'|'..tostring(d.second)\n"
            "end\n"
            "result=table.concat(items,';')..'|'..resultInfo..'|'..collapse..'|'..tostring(ok)..'|'.."
            "Basename(name,"+flags[i%6]+")..'|'..Dirname(name)..'|'..DiskToLocal([[TMP_DISKLUA\\asset\\ITEM.win.dds]])";
        auto result=Eval(script.c_str());
        std::printf("%s\n",result.c_str());
    }
    End();
    Expect(!std::remove(archived) && !std::remove(file) && !_rmdir(dir) && !_rmdir(root));
    return 0;
}
} // namespace disk_lua
#undef Expect
