#include "LocalSaveSlots.h"
#include "SavedGameFile.h"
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

bool Missing(const std::string& name) {
    return GetFileAttributesA(name.c_str())==INVALID_FILE_ATTRIBUTES &&
           GetLastError()==ERROR_FILE_NOT_FOUND;
}
} // namespace

LocalSaveSlots::Kind LocalSaveSlots::Inspect(const std::string& name) {
    if (!ValidSaveSlot(name)) return Kind::Invalid;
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
    // SavedGameWriter places the caption after the game's title. The
    // local session supplies either its operation ID or the skirmish name.
    constexpr wchar_t prefix[]=L"SC2_CA_";
    auto label=header.mText.begin()+0x400;
    return std::equal(prefix,prefix+7,label)?Kind::Campaign:Kind::Skirmish;
}

bool LocalSaveSlots::Readable(const std::string& name) {
    return Inspect(name)!=Kind::Invalid;
}

bool LocalSaveSlots::Scan(std::vector<std::string>& stems,Kind mode) {
    struct File { fs::file_time_type time; std::string stem; };
    std::vector<File> files;
    occupied.clear();
    stems.clear();
    std::error_code ec;
    for (fs::directory_iterator it(".",ec),end;!ec && it!=end;it.increment(ec)) {
        auto leaf=it->path().filename().native();
        if (std::any_of(leaf.begin(),leaf.end(),[](auto c) { return unsigned(c)>127; })) continue;
        std::string name(leaf.begin(),leaf.end());
        occupied.insert(KeyName(name));
        if (mode==Kind::Invalid || Inspect(name)!=mode) continue;
        std::error_code stampError;
        auto stamp=it->last_write_time(stampError);
        if (!stampError) files.push_back({stamp,name.substr(0,name.size()-4)});
    }
    if (ec) return false;
    std::sort(files.begin(),files.end(),[](const File& a,const File& b) {
        if (a.time!=b.time) return a.time>b.time;
        return a.stem<b.stem;
    });
    for (auto& file:files) stems.push_back(std::move(file.stem));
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
