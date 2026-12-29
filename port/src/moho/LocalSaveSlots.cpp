#include "LocalSaveSlots.h"
#include "LaunchInfo.h"
#include "LocalReplay.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include "SavedGameFile.h"
#include "ScriptState.h"
#include "Sim.h"
#include "SimReflect.h"
#include "SpecialDirectories.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <thread>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>
extern "C" {
#include <lua.h>
}

namespace Moho {
struct LocalSaveSlots::Target {
    std::string name;
    std::wstring path;
    BY_HANDLE_FILE_INFORMATION info{};
    LONGLONG changed=0;
    bool dlc=false;
    Kind mode=Kind::Invalid;
};

namespace {
namespace fs=std::filesystem;
using Target=LocalSaveSlots::Target;
using Selection=LocalSaveSlots::Selection;

std::string KeyName(std::string name) {
    for (char& c:name) if ('A'<=c && c<='Z') c=char(c+'a'-'A');
    return name;
}

enum class Format { Invalid, Preview, PC, PCDLC, PCCampaign };
Format FileFormat(const std::string& name) {
    if (ValidSaveSlot(name)) return Format::Preview;
    const auto dot=name.rfind('.');
    if (dot==std::string::npos || !ValidSaveStem(name.substr(0,dot),true)) return Format::Invalid;
    auto ext=KeyName(name.substr(dot+1));
    if (ext==KeyName(SpecialDirectories::CampaignExtension())) return Format::PCCampaign;
    if (ext==KeyName(SpecialDirectories::SkirmishExtension(false))) return Format::PC;
    if (ext==KeyName(SpecialDirectories::SkirmishExtension(true))) return Format::PCDLC;
    return Format::Invalid;
}

bool OfficialDLC(const LuaObject& mod) {
    if (!LuaIsTable(mod)) return false;
    auto text=[&](const char* name) {
        auto value=LuaRawField(mod,name);
        if (!value.Push()) return std::string{};
        auto* L=mod.State();
        size_t len=0;
        const char* raw=lua_tolstring(L,-1,&len);
        auto result=raw?KeyName(std::string(raw,len)):std::string{};
        lua_pop(L,1);
        return result;
    };
    // The UID comes from the shipped GetOfficialDLCModForSession. Some
    // launch tables retain just the resolved directory for script lookup.
    if (text("uid")=="33aae20a-5851-13db-babe-bcc324d55691") return true;
    auto path=text("location");
    std::replace(path.begin(),path.end(),'\\','/');
    return path=="/mods/dlc1" || path=="/mods/dlc1/";
}

bool MatchesSlot(const std::string& name,Format format,LocalSaveSlots::Kind mode,bool dlc) {
    if (LocalSaveSlots::Inspect(name)!=mode) return false;
    if (mode!=LocalSaveSlots::Kind::Skirmish) return true;
    if (format!=Format::Preview) return format==(dlc?Format::PCDLC:Format::PC);
    // A .sav has no mode-specific suffix. Read just the launch header,
    // never the session, simulation, or preview image during a list scan.
    try {
        SESSION_RegisterSavedGame();
        SIM_RegisterReflection();
        gpg::SER_RunHelpers();
        SavedGameReader reader(name);
        if (reader.Open() && reader.mHeader.mLaunch)
            if (auto* launch=reader.mHeader.mLaunch->AsNew())
                return LocalSaveSlots::MatchesMods(launch->mScenarioMods,dlc);
    } catch (const std::exception&) {}
    // Retain the pre-existing base browser's error path for damaged legacy
    // slots. These cannot pass the load reader or become editable.
    return !dlc;
}

bool Missing(const std::string& name) {
    return GetFileAttributesA(name.c_str())==INVALID_FILE_ATTRIBUTES &&
           GetLastError()==ERROR_FILE_NOT_FOUND;
}

struct CloseFile {
    void operator()(void* h) const { CloseHandle(h); }
};
using File=std::unique_ptr<void,CloseFile>;

// Resolve a plain leaf in the current private working directory. Reject
// junctions, aliases, other volumes and anything the shell would truncate.
std::wstring FullPath(const std::string& leaf) {
    wchar_t path[MAX_PATH];
    DWORD len=GetFullPathNameW(std::wstring(leaf.begin(),leaf.end()).c_str(),MAX_PATH,path,nullptr);
    return len && len<MAX_PATH?std::wstring(path,len):std::wstring{};
}
File Open(const std::wstring& path,DWORD access) {
    auto share=access==FILE_READ_ATTRIBUTES?FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE:FILE_SHARE_READ;
    HANDLE h=CreateFileW(path.c_str(),access,share,nullptr,OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    return File(h==INVALID_HANDLE_VALUE?nullptr:h);
}
bool Identify(HANDLE file,Target& t) {
    auto& info=t.info;
    FILE_BASIC_INFO basic{};
    constexpr DWORD blocked=FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|
                            FILE_ATTRIBUTE_DEVICE|FILE_ATTRIBUTE_READONLY|FILE_ATTRIBUTE_SYSTEM;
    if (!file || !GetFileInformationByHandle(file,&info) || info.nNumberOfLinks!=1 ||
        (info.dwFileAttributes&blocked) || !GetFileInformationByHandleEx(file,FileBasicInfo,&basic,sizeof(basic)))
        return false;
    wchar_t path[MAX_PATH+4];
    auto n=GetFinalPathNameByHandleW(file,path,MAX_PATH+4,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if (n<=4 || n>=MAX_PATH+4 || wcsncmp(path,L"\\\\?\\",4) || _wcsicmp(path+4,t.path.c_str())) return false;
    t.changed=basic.ChangeTime.QuadPart;
    return true;
}
Selection Identify(const std::string& name,bool dlc=false,
                   LocalSaveSlots::Kind mode=LocalSaveSlots::Kind::Invalid) {
    if ((!ValidSaveSlot(name) && !ValidReplayName(name)) || !Missing(name+".writing")) return {};
    auto t=std::make_shared<Target>();
    t->name=name;
    t->dlc=dlc;
    t->mode=mode;
    t->path=FullPath(name);
    auto file=Open(t->path,FILE_READ_ATTRIBUTES);
    return Identify(file.get(),*t)?t:Selection{};
}
File SameFile(const Target& t,DWORD access) {
    Target now;
    now.path=FullPath(t.name);
    if (t.path!=now.path) return {};
    auto file=Open(t.path,access);
    if (!Identify(file.get(),now)) return {};
    const auto& a=t.info;
    const auto& b=now.info;
    if (a.dwVolumeSerialNumber!=b.dwVolumeSerialNumber || a.nFileIndexHigh!=b.nFileIndexHigh ||
        a.nFileIndexLow!=b.nFileIndexLow || a.nFileSizeHigh!=b.nFileSizeHigh || a.nFileSizeLow!=b.nFileSizeLow ||
        CompareFileTime(&a.ftCreationTime,&b.ftCreationTime) || CompareFileTime(&a.ftLastWriteTime,&b.ftLastWriteTime) ||
        t.changed!=now.changed) return {};
    return file;
}

// A load row needs only the PC preamble. To change one, require the writer's
// title, caption, original session and archive sections too. Match the
// mode captured during the scan even for a proposed replacement file.
bool LocalSave(const Target& t) {
    using Kind=LocalSaveSlots::Kind;
    if (!ValidSaveSlot(t.name) || t.mode==Kind::Invalid) return false;
    auto lock=SameFile(t,GENERIC_READ);
    if (!lock || !Missing(t.name+".writing")) return false;
    std::unique_ptr<FILE,SFileStarCloser> file(_wfopen(t.path.c_str(),L"rb"));
    SavedGamePreamble b;
    constexpr wchar_t title[]=L"Supreme Commander 2";
    if (!ReadSavedGamePreamble(file.get(),b) || b.mSize!=sizeof(b) ||
        !std::equal(std::begin(title),std::end(title),b.mText.begin())) return false;
    auto size=(std::uint64_t(t.info.nFileSizeHigh)<<32)|t.info.nFileSizeLow;
    auto payload=(std::uint64_t(b.mPayloadHigh)<<32)|b.mPayloadLow;
    if (size<=sizeof(b)+std::uint64_t(b.mPreviewBytes) ||
        ((payload || b.mPreviewBytes) && payload!=size-sizeof(b)-b.mPreviewBytes)) return false;
    if (_fseeki64(file.get(),size-b.mPreviewBytes-1,SEEK_SET) || std::fgetc(file.get())!='}') return false;
    try {
        SESSION_RegisterSavedGame();
        SIM_RegisterReflection();
        gpg::SER_RunHelpers();
        SavedGameReader reader(t.name);
        if (!reader.Open()) return false;
        const auto& h=reader.mHeader;
        auto* original=h.mLaunch?h.mLaunch->AsNew():nullptr;
        if (!original || !LocalSaveSlots::MatchesMods(original->mScenarioMods,t.dlc) ||
            h.mScenarioInfo.empty() || h.mArmies.empty() ||
            h.mArmies.size()!=original->mTeamInfo.size() ||
            (h.mFocusArmy>=0 && unsigned(h.mFocusArmy)>=h.mArmies.size())) return false;
        auto caption=b.mText.data()+0x400;
        auto session=reader.ReadSession();
        if (!session || !session->mVersion2) return false;
        auto manager=reader.ReadManager();
        const auto& game=manager.mGame;
        if (t.mode==Kind::Campaign) {
            const auto& id=game.mUnknown48;
            // An imported PC save, a mislabeled skirmish, or a header alone
            // cannot authorize a campaign write in the local directory.
            if (!manager.mPresent || !game.mUnknownDD || game.mUnknown84!="Campaign" ||
                id.compare(0,7,"SC2_CA_") || id.size()<=7 || id.size()>=0x800 ||
                id.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=std::string::npos ||
                h.mSessionName!="/maps/"+id+"/"+id+".scmap" ||
                wcsncmp(caption,gpg::STR_Utf8ToWide(id.c_str()).c_str(),0x800)) return false;
        } else {
            if (manager.mPresent && (game.mUnknownDD || game.mUnknown84=="Campaign")) return false;
            auto map=KeyName(h.mSessionName);
            if (map!="skirmish" && (map.compare(0,6,"/maps/") || map.compare(0,13,"/maps/sc2_ca_")==0 ||
                map.size()<12 || map.compare(map.size()-6,6,".scmap"))) return false;
            auto label=gpg::STR_Utf8ToWide(h.mSessionName.c_str());
            if (wcsncmp(caption,L"Skirmish",0x800) && wcsncmp(caption,label.c_str(),0x800)) return false;
        }
        auto& archive=*reader.mArchive;
        if (archive.NextToken()!=gpg::kTokenObject) return false;
        auto* expected=gpg::RTYPE_Of<Sim>();
        auto sim=archive.ReadTypeHandle();
        return expected && sim.mType==expected && sim.mVersion==expected->mVersion;
    } catch (const std::exception&) { return false; }
}

// Rename the open file, never whichever object happens to occupy its path
// later. An unexpected destination always wins, including during rollback.
bool Rename(HANDLE file,const std::wstring& path) {
    if (path.empty() || path.size()>=MAX_PATH) return false;
    alignas(FILE_RENAME_INFO) BYTE storage[sizeof(FILE_RENAME_INFO)+MAX_PATH*sizeof(wchar_t)]{};
    auto* info=reinterpret_cast<FILE_RENAME_INFO*>(storage);
    info->FileNameLength=DWORD(path.size()*sizeof(wchar_t));
    std::memcpy(info->FileName,path.data(),info->FileNameLength);
    return SetFileInformationByHandle(file,FileRenameInfo,info,sizeof(storage))!=0;
}
void Discard(HANDLE file) {
    FILE_DISPOSITION_INFO disposition{TRUE};
    SetFileInformationByHandle(file,FileDispositionInfo,&disposition,sizeof(disposition));
}

// Reject a permanent-delete fallback, including when the user's bin is
// disabled or full. The shell reports the recycled item to PostDeleteItem.
class RecycleSink final : public IFileOperationProgressSink {
    LONG refs=1;
    Target target;
public:
    explicit RecycleSink(const Target& item):target(item) {}
    bool recycled=false;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
        if (!out) return E_POINTER;
        *out=nullptr;
        if (id!=__uuidof(IUnknown) && id!=__uuidof(IFileOperationProgressSink)) return E_NOINTERFACE;
        *out=static_cast<IFileOperationProgressSink*>(this);
        AddRef();
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() override {
        auto n=InterlockedDecrement(&refs);
        if (!n) delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE PreDeleteItem(DWORD flags,IShellItem* item) override {
        PWSTR path=nullptr;
        if (!(flags&TSF_DELETE_RECYCLE_IF_POSSIBLE) || !item ||
            FAILED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))) return E_ABORT;
        bool exact=path && target.path==path;
        CoTaskMemFree(path);
        return exact && SameFile(target,FILE_READ_ATTRIBUTES)?S_OK:E_ABORT;
    }
    HRESULT STDMETHODCALLTYPE PostDeleteItem(DWORD,IShellItem*,HRESULT hr,IShellItem* result) override {
        // A recycled file can report COPYENGINE_S_DONT_PROCESS_CHILDREN.
        recycled=SUCCEEDED(hr) && result;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE StartOperations() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE FinishOperations(HRESULT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE UpdateProgress(UINT,UINT) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE ResetTimer() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PauseTimer() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE ResumeTimer() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PreRenameItem(DWORD,IShellItem*,LPCWSTR) override { return E_ABORT; }
    HRESULT STDMETHODCALLTYPE PostRenameItem(DWORD,IShellItem*,LPCWSTR,HRESULT,IShellItem*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PreMoveItem(DWORD,IShellItem*,IShellItem*,LPCWSTR) override { return E_ABORT; }
    HRESULT STDMETHODCALLTYPE PostMoveItem(DWORD,IShellItem*,IShellItem*,LPCWSTR,HRESULT,IShellItem*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PreCopyItem(DWORD,IShellItem*,IShellItem*,LPCWSTR) override { return E_ABORT; }
    HRESULT STDMETHODCALLTYPE PostCopyItem(DWORD,IShellItem*,IShellItem*,LPCWSTR,HRESULT,IShellItem*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE PreNewItem(DWORD,IShellItem*,LPCWSTR) override { return E_ABORT; }
    HRESULT STDMETHODCALLTYPE PostNewItem(DWORD,IShellItem*,LPCWSTR,LPCWSTR,DWORD,HRESULT,IShellItem*) override { return S_OK; }
};

bool ShellRecycle(const Target& t,bool canDispatch=true) {
    if (t.path.size()<3 || GetDriveTypeW(t.path.substr(0,3).c_str())!=DRIVE_FIXED) return false;
    auto result=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    if (result==RPC_E_CHANGED_MODE && canDispatch) {
        // A player with audio can already be in a multithreaded apartment.
        // Create and release the shell objects together on a fresh STA. Wait
        // for its answer before releasing the recovery copy or refreshing UI.
        bool ok=false;
        std::thread shell([&] {
            try { ok=ShellRecycle(t,false); }
            catch (const std::exception&) { ok=false; }
        });
        shell.join();
        return ok;
    }
    if (FAILED(result)) return false;
    struct Apartment { ~Apartment() { CoUninitialize(); } } apartment;
    auto release=[](IUnknown* p) { p->Release(); };
    IFileOperation* op=nullptr;
    if (FAILED(CoCreateInstance(__uuidof(FileOperation),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&op)))) return false;
    std::unique_ptr<IFileOperation,decltype(release)> operation(op,release);
    IShellItem* file=nullptr;
    if (FAILED(SHCreateItemFromParsingName(t.path.c_str(),nullptr,IID_PPV_ARGS(&file)))) return false;
    std::unique_ptr<IShellItem,decltype(release)> item(file,release);
    std::unique_ptr<RecycleSink,decltype(release)> sink(new RecycleSink(t),release);
    constexpr DWORD flags=FOFX_RECYCLEONDELETE|FOF_ALLOWUNDO|FOFX_EARLYFAILURE|
                          FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;
    BOOL aborted=TRUE;
    return SUCCEEDED(op->SetOperationFlags(flags)) && SUCCEEDED(op->DeleteItem(file,sink.get())) &&
           SUCCEEDED(op->PerformOperations()) && SUCCEEDED(op->GetAnyOperationsAborted(&aborted)) &&
           !aborted && sink->recycled;
}

// Shell deletion is path-based. Retain an exclusive, durable recovery copy
// until the shell reports a successful recycle, even on filesystems that
// silently ignore the requested operation flags.
File RecoveryCopy(HANDLE source,const std::wstring& path) {
    if (path.size()>=MAX_PATH) return {};
    auto h=CreateFileW(path.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (h==INVALID_HANDLE_VALUE) return {};
    File backup(h);
    char block[65536];
    DWORD n=0,written=0;
    while (ReadFile(source,block,sizeof(block),&n,nullptr)) {
        if (!n) {
            if (FlushFileBuffers(h)) return backup;
            break;
        }
        if (!WriteFile(h,block,n,&written,nullptr) || n!=written) break;
    }
    Discard(h);
    return {};
}
} // namespace

LocalSaveSlots::Kind LocalSaveSlots::Inspect(const std::string& name) {
    auto format=FileFormat(name);
    if (format==Format::Invalid) return Kind::Invalid;
    DWORD attr=GetFileAttributesA(name.c_str());
    if (attr==INVALID_FILE_ATTRIBUTES ||
        (attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DEVICE))) return Kind::Invalid;
    // The game can leave both lengths at zero when the preview is absent.
    // Otherwise the payload and preview must both fit after the preamble.
    std::error_code ec;
    auto size=fs::file_size(name,ec);
    if (ec || size<=sizeof(SavedGamePreamble)) return Kind::Invalid;
    std::unique_ptr<FILE,SFileStarCloser> file(std::fopen(name.c_str(),"rb"));
    SavedGamePreamble header;
    if (!ReadSavedGamePreamble(file.get(),header)) return Kind::Invalid;
    auto payload=(std::uint64_t(header.mPayloadHigh)<<32)|header.mPayloadLow;
    size-=sizeof(header);
    if (header.mPreviewBytes>=size || payload>size-header.mPreviewBytes) return Kind::Invalid;
    // The retail campaign caption is free text. Only the preview uses
    // the operation ID to distinguish its two kinds of .sav files.
    if (format==Format::PCCampaign) return Kind::Campaign;
    // SavedGameWriter places the caption after the game's title. The
    // local session supplies either its operation ID or the skirmish name.
    constexpr wchar_t prefix[]=L"SC2_CA_";
    auto label=header.mText.begin()+0x400;
    if (!std::equal(prefix,prefix+7,label)) return Kind::Skirmish;
    return format==Format::Preview?Kind::Campaign:Kind::Invalid;
}

bool LocalSaveSlots::MatchesMods(const std::string& bytes,bool dlc) {
    if (bytes.empty()) return !dlc;
    try {
        ScriptState scratch;
        auto mods=LuaDecode(bytes,scratch.Get());
        if (LuaIsNil(mods)) return !dlc;
        if (!LuaIsTable(mods)) return false;
        for (LuaTableIterator it(mods);it;++it)
            if (OfficialDLC(it.Value())) return dlc;
        return !dlc;
    } catch (const std::exception&) { return false; }
}

std::string LocalSaveSlots::Resolve(const std::string& name,Kind mode,bool dlc) {
    if (mode==Kind::Invalid) return {};
    if (name.find('.')!=std::string::npos)
        return MatchesSlot(name,FileFormat(name),mode,dlc)?name:std::string{};
    // A bare slot name retains the preview's .sav precedence. An explicit
    // filename always selects that file, including when two stems match.
    if (!ValidSaveStem(name,true)) return {};
    auto local=name+".sav";
    if (MatchesSlot(local,Format::Preview,mode,dlc)) return local;
    if (mode==Kind::Campaign) {
        auto pc=name+"."+SpecialDirectories::CampaignExtension();
        if (Inspect(pc)==mode) return pc;
    }
    if (mode==Kind::Skirmish) {
        auto pc=name+"."+SpecialDirectories::SkirmishExtension(dlc);
        if (Inspect(pc)==mode) return pc;
    }
    return {};
}

std::string LocalSaveSlots::Selected(const std::string& label,Kind mode) const {
    const auto it=rows.find(label);
    if (mode==Kind::Invalid || it==rows.end() || Inspect(it->second)!=mode) return {};
    return it->second;
}

bool LocalSaveSlots::Scan(std::vector<std::string>& stems,Kind mode,List list) {
    struct File { fs::file_time_type time; std::string name; };
    std::vector<File> files;
    std::map<std::string,unsigned> counts;
    rows.clear();
    local.clear();
    occupied.clear();
    stems.clear();
    const bool writing=list==List::Write || list==List::WriteDLC;
    const bool dlc=list==List::LoadDLC || list==List::WriteDLC;
    std::error_code ec;
    for (fs::directory_iterator it(".",ec),end;!ec && it!=end;it.increment(ec)) {
        auto leaf=it->path().filename().native();
        if (std::any_of(leaf.begin(),leaf.end(),[](auto c) { return unsigned(c)>127; })) continue;
        std::string name(leaf.begin(),leaf.end());
        occupied.insert(KeyName(name));
        const auto format=FileFormat(name);
        if (format==Format::Invalid || mode==Kind::Invalid) continue;
        if (format!=Format::Preview && writing) continue;
        if ((format==Format::PCDLC && !dlc) || (format==Format::PC && dlc)) continue;
        if (!MatchesSlot(name,format,mode,dlc)) continue;
        std::error_code stampError;
        auto stamp=it->last_write_time(stampError);
        if (!stampError) {
            ++counts[KeyName(name.substr(0,name.rfind('.')))];
            files.push_back({stamp,std::move(name)});
        }
    }
    if (ec) return false;
    std::sort(files.begin(),files.end(),[](const File& a,const File& b) {
        if (a.time!=b.time) return a.time>b.time;
        return a.name<b.name;
    });
    for (auto& file:files) {
        auto label=file.name.substr(0,file.name.rfind('.'));
        if (counts[KeyName(label)]>1) {
            auto type=FileFormat(file.name);
            if (type==Format::PC || type==Format::PCCampaign) label+=" (PC)";
            if (type==Format::PCDLC) label+=" (PC DLC)";
        }
        if (ValidSaveSlot(file.name))
            if (auto target=Identify(file.name,dlc,mode)) local.emplace(label,std::move(target));
        rows.emplace(label,std::move(file.name));
        stems.push_back(std::move(label));
    }
    return true;
}

bool LocalSaveSlots::Used(const std::string& stem) const {
    auto file=KeyName(stem)+".sav";
    return occupied.count(file) || occupied.count(file+".writing");
}

bool LocalSaveSlots::Available(const std::string& filename) {
    if (!ValidSaveSlot(filename) || Used(filename.substr(0,filename.size()-4))) return false;
    if (Missing(filename) && Missing(filename+".writing")) return true;
    occupied.insert(KeyName(filename));
    return false;
}

std::string LocalSaveSlots::Suggest() const {
    unsigned n=1;
    while (Used("Save"+std::to_string(n))) ++n;
    return "Save"+std::to_string(n);
}

LocalSaveSlots::Selection LocalSaveSlots::Editable(const std::string& label) const {
    auto it=local.find(label);
    if (it==local.end() || !LocalSave(*it->second)) return {};
    return it->second;
}

namespace {
bool CompleteReplay(const Target& t) {
    auto lock=SameFile(t,GENERIC_READ);
    if (!lock || !ValidReplayName(t.name) || !Missing(t.name+".writing")) return false;
    try {
        LocalReplay stream;
        return stream.Open(t.name) && stream.header.mInfo &&
               LocalSaveSlots::MatchesMods(stream.header.mInfo->mScenarioMods,t.dlc);
    } catch (const std::exception&) { return false; }
}

bool ReplaceLocal(const Selection& t,const LocalSaveSlots::Writer& write,std::string& error) {
    if (!write) return false;
    // The ordinary backend is create-only. Give it a fresh private leaf so
    // an incomplete write can be discarded without touching the real slot.
    GUID id;
    wchar_t guid[39];
    if (FAILED(CoCreateGuid(&id)) || StringFromGUID2(id,guid,39)!=39) return false;
    auto tmp="SC2Pending_"+std::string(guid+1,guid+37)+t->name.substr(t->name.rfind('.'));
    if (!Missing(tmp) || !Missing(tmp+".writing")) return false;
    bool written=false;
    try { written=write(tmp,error); }
    catch (const std::exception& e) { error=e.what(); }
    auto candidate=Identify(tmp,t->dlc,t->mode);
    if (!candidate) return false;
    bool ready=written && (ValidSaveSlot(tmp)?LocalSave(*candidate):CompleteReplay(*candidate));
    auto next=SameFile(*candidate,DELETE);
    if (!next) return false;
    auto backup=t->path+L".writing";
    auto prior=SameFile(*t,DELETE);
    if (!ready || !prior || !Rename(prior.get(),backup)) {
        Discard(next.get());
        return false;
    }
    if (!Rename(next.get(),t->path)) {
        // Retain the old slot as .writing if an external file impedes recovery.
        Rename(prior.get(),t->path);
        Discard(next.get());
        return false;
    }
    Discard(prior.get());
    return true;
}

bool RecycleLocal(const Selection& t,const LocalSaveSlots::RecycleBin& sink) {
    auto source=SameFile(*t,GENERIC_READ);
    if (!source) return false;
    auto backup=RecoveryCopy(source.get(),t->path+L".writing");
    if (!backup) return false;
    source.reset();
    bool ok=false;
    try {
        ok=SameFile(*t,FILE_READ_ATTRIBUTES) && (sink?sink(t->path):ShellRecycle(*t));
    } catch (const std::exception&) {}
    if (SameFile(*t,FILE_READ_ATTRIBUTES)) {
        Discard(backup.get());
        return false;
    }
    if (ok) Discard(backup.get());
    else Rename(backup.get(),t->path); // never replace a newly occupied leaf
    return ok;
}
} // namespace

bool LocalSaveSlots::Replace(const Selection& t,const Writer& write,std::string& error) const {
    return t && Editable(t->name.substr(0,t->name.size()-4))==t && ReplaceLocal(t,write,error);
}
bool LocalSaveSlots::Recycle(const Selection& t,const RecycleBin& sink) const {
    return t && Editable(t->name.substr(0,t->name.size()-4))==t && RecycleLocal(t,sink);
}

bool LocalReplaySlots::Matches(const std::string& name,bool dlc) {
    return ValidReplayName(name) &&
           KeyName(name.substr(name.rfind('.')))==(dlc?".sc2replaydlc":".sc2replay");
}
bool LocalReplaySlots::Scan(std::vector<std::string>& names,std::optional<bool> dlc) {
    files.clear();
    if (!ListLocalReplays(names)) return false;
    if (dlc) names.erase(std::remove_if(names.begin(),names.end(),
        [&](const std::string& name) { return !Matches(name,*dlc); }),names.end());
    for (auto& name:names)
        if (auto t=Identify(name,Matches(name,true))) files.emplace(KeyName(name),std::move(t));
    return true;
}
LocalReplaySlots::Selection LocalReplaySlots::Editable(const std::string& name) const {
    auto it=files.find(KeyName(name));
    if (it==files.end() || !CompleteReplay(*it->second)) return {};
    return it->second;
}
bool LocalReplaySlots::Owns(const Selection& t) const {
    if (!t) return false;
    auto it=files.find(KeyName(t->name));
    // Editable decoded the recording under a read lock before prompting.
    // Recheck identity before even asking the writer for a staged copy.
    // Commit checks again in case the original changed during the write.
    return it!=files.end() && it->second==t && Missing(t->name+".writing") &&
           SameFile(*t,FILE_READ_ATTRIBUTES);
}
bool LocalReplaySlots::Replace(const Selection& t,const LocalSaveSlots::Writer& write,std::string& error) const {
    return Owns(t) && ReplaceLocal(t,write,error);
}
bool LocalReplaySlots::Recycle(const Selection& t,const LocalSaveSlots::RecycleBin& sink) const {
    return Owns(t) && RecycleLocal(t,sink);
}
} // namespace Moho
