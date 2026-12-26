#include "LocalSaveSlots.h"
#include "SavedGameFile.h"
#include "SpecialDirectories.h"
#include <algorithm>
#include <filesystem>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace Moho {
namespace {
namespace fs=std::filesystem;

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

bool Missing(const std::string& name) {
    return GetFileAttributesA(name.c_str())==INVALID_FILE_ATTRIBUTES &&
           GetLastError()==ERROR_FILE_NOT_FOUND;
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

std::string LocalSaveSlots::Resolve(const std::string& name,Kind mode,bool dlc) {
    if (mode==Kind::Invalid) return {};
    if (name.find('.')!=std::string::npos) {
        if (!dlc && FileFormat(name)==Format::PCDLC) return {};
        return Inspect(name)==mode?name:std::string{};
    }
    // A bare slot name retains the preview's .sav precedence. An explicit
    // filename always selects that file, including when two stems match.
    if (!ValidSaveStem(name,true)) return {};
    auto local=name+".sav";
    if (Inspect(local)==mode) return local;
    if (mode==Kind::Campaign) {
        auto pc=name+"."+SpecialDirectories::CampaignExtension();
        if (Inspect(pc)==mode) return pc;
    }
    if (mode==Kind::Skirmish) {
        auto pc=name+"."+SpecialDirectories::SkirmishExtension(dlc);
        if (Inspect(pc)==mode) return pc;
        if (dlc) {
            pc=name+"."+SpecialDirectories::SkirmishExtension(false);
            if (Inspect(pc)==mode) return pc;
        }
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
    occupied.clear();
    stems.clear();
    std::error_code ec;
    for (fs::directory_iterator it(".",ec),end;!ec && it!=end;it.increment(ec)) {
        auto leaf=it->path().filename().native();
        if (std::any_of(leaf.begin(),leaf.end(),[](auto c) { return unsigned(c)>127; })) continue;
        std::string name(leaf.begin(),leaf.end());
        occupied.insert(KeyName(name));
        const auto format=FileFormat(name);
        if (format==Format::Invalid || mode==Kind::Invalid) continue;
        if (format!=Format::Preview && list==List::Write) continue;
        if (format==Format::PCDLC && list!=List::LoadDLC) continue;
        if (Inspect(name)!=mode) continue;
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
} // namespace Moho
