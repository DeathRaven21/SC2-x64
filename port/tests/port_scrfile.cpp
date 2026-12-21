#include "../src/moho/ScrFileCtrl.h"
#include "../src/moho/Disk.h"
#include "scrfile_fixture.h"
#include <sstream>

namespace scrfile {
using namespace Moho;
struct Host final : ScrFileHost,ScrBreakpointPreferences,CVirtualFileSystem {
    bool quiet=false;
    using Strings=std::vector<std::string>;
    void Reset(const DiskMappings&,const char*) override {}
    void AddSearchPath(const char*,const std::string&,bool,const char*) override {}
    std::string Resolve(const char* path,DiskFileInfo* info) override {
        Check(!info);
        return std::string(path)=="missing"?"":path;
    }
    std::string ToVirtual(const char* path) override { return path; }
    bool GetInfo(const char*,DiskFileInfo*) override { return false; }
    Strings List(const char*,const char*,bool) override { return {}; }
    Strings ListDirectories(const char*) override { return {}; }
    Strings ReadList(const std::string&,const Strings&) override { return {}; }
    void WriteList(const std::string& key,const Strings& v) override { if (!quiet) Saved(key,v); }
    bool HasFile() const override { return false; }
    void Save() override { std::abort(); }
    int CreateList(ScrFileCtrl&,int id,WindowPoint p,WindowSize s,U style,const wchar_t* name) override {
        ListCreated(id,p.x,p.y,s.width,s.height,style,name);
        return 102;
    }
    void CreateImages(int w,int h,bool mask,int n) override { Images(w,h,mask,n); }
    void AddImage(const std::wstring& path,int type) override { ImagePath(path.c_str(),type); }
    void SetImages(int type) override { Check(type==1); }
    void InsertColumn(int i,const wchar_t* name,int f,int w) override { Column(i,name,f,w); }
    void BindBreakpointToggle(int id) override { Check(id==102); }
    void DestroyList() override {}
    void SetItemCount(int n) override { if (!quiet) Counted(n); }
    int NextItem(int first,int geom,int mask) override { return Next(first,geom,mask); }
    void SetItemState(int row,int s,int m) override { Select(row,s,m); }
    void EnsureVisible(int row) override { Visible(row); }
    void Refresh(int row) override { Refreshed(row); }
    void SetColumnWidth(int id,int w) override { Width(id,w); }
    std::unique_ptr<std::istream> OpenText(const std::string& path) override {
        if (path=="cannot-open") return {};
        return std::make_unique<std::istringstream>(data);
    }
};
static Host host;
static ScrBreakpoints points(host);
static std::unique_ptr<ScrFileCtrl> file;
static void Start() {
    ScrFileLine line(120,"\ttext\tvalue");
    Check(line.mNumber=="120" && line.mSource=="    text    value");
    file=std::make_unique<ScrFileCtrl>(host,host,points);
}
static void Finish() {
    // Native guards against invalid lines and a stuck stream. Keep stdout
    // unchanged so only the script above is compared to the x86 process.
    host.quiet=true;
    data=std::string(1120,'#')+"\nnext\n";
    points.Clear();
    points.Add(ScrBreakpoint("long.lua",0));
    points.Add(ScrBreakpoint("long.lua",-1));
    Check(file->Load("long.lua") && file->Count()==1 && file->Image(0)==-1);
    Check(file->Text(0,2)==std::wstring(1023,L'#'));
    file->Toggle(-1);
    file->Toggle(1);
    file.reset();
}
static void Load(const std::string& path) {
    bool ok=file->Load(path);
    std::printf(" load%d:%s",int(ok),file->Source().c_str());
    for (int i=0;i<file->Count();++i) {
        for (int c=0;c<=3;++c) Text(file->Text(i,c).c_str());
        auto a=file->Style(i);
        Style(a.foreground,a.background,a.size,a.family,a.style,a.weight,a.underline,a.face,a.encoding);
    }
}
static void Action(unsigned op,int line,const std::string& word) {
    switch (op) {
    case 0: file->Find(word);break;
    case 1: file->FindNext(word);break;
    case 2: file->FindPrevious(word);break;
    case 3: file->Goto(line);break;
    case 4: std::printf(" M%d",int(file->SetCurrent(line)));break;
    case 5: case 9:
        if (file->Count()) file->Toggle(int(U(line)%U(file->Count())));
        break;
    case 6: case 7: file->EnableBreakpoints(op==7);break;
    case 8: file->ClearCurrent();break;
    case 10: file->RemoveBreakpoint(line);break;
    case 11: file->OnSize({line*100,200});break;
    case 12: file->ClearBreakpoints();break;
    case 13: points.EnableAll(line%2!=0);break;
    case 14: if (file->Count()) file->Toggle(0);break;
    case 15: file->Load(file->Source());break;
    case 16: points.Clear();break;
    }
}
static void Show() {
    std::printf(" cur%d",file->Current());
    for (int i=0;i<file->Count();++i) std::printf(":%d",file->Image(i));
}
} // namespace scrfile
int main(int argc,char** argv) {
    return scrfile::Run(argc>1?unsigned(std::atoi(argv[1])):1024);
}
