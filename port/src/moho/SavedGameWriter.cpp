#include "SavedGameWriter.h"
#include "Disk.h"
#include "LuaCallObserver.h"
#include "LuaTransfer.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <algorithm>
#include <stdexcept>
#include <utility>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace Moho {
SSavedGameHeader CaptureGameHeader(const std::string& session,int focus,
        const std::vector<std::string>& armies,const LuaObject& scenario,
        const std::shared_ptr<LaunchInfoBase>& launch) {                       // 0xa78940
    SSavedGameHeader h;
    h.mSessionName=session;
    h.mFocusArmy=focus;
    h.mArmies.reserve(armies.size());
    for (const auto& name:armies) h.mArmies.push_back({name.c_str()});
    h.mScenarioInfo=LuaEncode(scenario);
    h.mLaunch=launch;
    return h;
}

SavedGameWriter::SavedGameWriter(std::string path,std::string caption,LuaObject callback,
                                 Callback complete)                              // 0xa78730
    : mPath(path.c_str()),mCaption(caption.c_str()),mTemporary(gpg::STR_Utf8ToWide((mPath+".NEW").c_str())),
      mCallback(std::move(callback)),
      mComplete(std::move(complete)) {}

SavedGameWriter::~SavedGameWriter() {                                         // 0xa78840
    // An interrupted host save has no completion callback to discard the file.
    if (!mFile) return;
    mArchive.reset();
    mFile.reset();
    DeleteFileW(mTemporary.c_str());
}

bool SavedGameWriter::Begin(SSavedGameHeader header) {                          // 0xa78940
    if (mFile) throw std::logic_error("save already in progress");
    FILE* file=_wfopen(mTemporary.c_str(),L"wb");
    if (!file) return false;
    mFile={file,&std::fclose};
    std::array<unsigned char,sizeof(SavedGamePreamble)> block{};
    if (std::fwrite(block.data(),block.size(),1,file)!=1) {
        mFile.reset();
        DeleteFileW(mTemporary.c_str());
        return false;
    }
    mArchive=std::make_unique<gpg::BinaryWriteArchive>(mFile);
    header.mFileVersion=SSavedGameHeader::CurrentFileVersion;
    gpg::RRef owner{};
    mArchive->Write(gpg::RTYPE_Of<SSavedGameHeader>(),&header,&owner);
    mArchive->Reset(false);
    return true;
}

void SavedGameWriter::WriteSession(const std::shared_ptr<SSessionSaveData>& session,
                                   const SavedGameManager& manager) {          // 0xa7964a, 0xa79e69
    auto& a=Writer();
    gpg::RRef owner{};
    WriteSessionSaveData(a,session,&owner);
    a.Reset(false);
    a.WriteBool(manager.mPresent);
    if (manager.mPresent) {
        auto game=manager.mGame;
        gpg::RRef data{};
        a.Write(gpg::RTYPE_Of<GSMGameData>(),&game,&data);
        a.WriteUInt(manager.mIndex);
    }
    a.Reset(false);
}

gpg::WriteArchive& SavedGameWriter::Writer() {                                 // 0xa78720
    if (!mArchive) throw std::logic_error("no saved game archive");
    return *mArchive;
}

namespace {
bool FinishFile(FILE* file,const std::string& caption) {
    // BinaryWriteArchive writes through stdio. Preserve the old save when a
    // payload write failed even if a later seek or preview write would succeed.
    if (std::ferror(file)) return false;
    SavedGamePreamble block;
    if (auto* fs=DISK_GetFileSystem()) {
        auto path=fs->Resolve("/coderes/engine/boxart_neutral.png");
        auto preview=DISK_ReadFile(path.c_str());
        // The original populates both lengths only with the image present.
        if (preview.mBegin) {
            auto end=std::ftell(file);
            if (end<static_cast<long>(sizeof(block))) return false;
            block.mPayloadLow=unsigned(end-sizeof(block));
            block.mPreviewBytes=unsigned(preview.Size());
            if (std::fwrite(preview.mBegin,preview.Size(),1,file)!=1) return false;
        }
    }
    constexpr wchar_t title[]=L"Supreme Commander 2";
    std::copy_n(title,sizeof(title)/sizeof(*title),block.mText.begin());
    auto label=gpg::STR_Utf8ToWide(caption.c_str());
    std::copy_n(label.begin(),std::min<std::size_t>(0x7ff,label.size()),block.mText.begin()+0x400);
    return !std::fseek(file,0,SEEK_SET) && std::fwrite(&block,sizeof(block),1,file)==1 &&
           !std::fflush(file);
}

void Notify(LuaObject callback,const SimSaveResult& result) {                  // 0xa7cb60
    auto* L=callback.State();
    if (!L) return;
    int top=lua_gettop(L);
    if (callback.Push()) {
        lua_pushboolean(L,result.success);
        lua_pushstring(L,result.error.c_str());
        LuaCallback(L,2,0,"SaveGame");
    }
    lua_settop(L,top);
}
} // namespace

void SavedGameWriter::Complete(const SimSaveResult& progress) {               // 0xa78d30
    mArchive.reset();
    auto result=progress;
    auto temporary=mPath+".NEW";
    const auto& from=mTemporary;
    auto to=gpg::STR_Utf8ToWide(mPath.c_str());
    if (result.success && (!mFile || !FinishFile(mFile.get(),mCaption))) {
        result.success=false;
        result.error="IO error writing header";
    }
    if (mFile) {
        mFile.reset();
        if (result.success && !MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING)) {
            result.success=false;
            gpg::LOG_Printf("SAVE: MoveFileEx(\"%s\", \"%s\", MOVEFILE_REPLACE_EXISTING) failed.",
                            temporary.c_str(),mPath.c_str());
        }
        if (!result.success && !DeleteFileW(from.c_str()))
            gpg::LOG_Printf("SAVE: DeleteFile(\"%s\") failed.",temporary.c_str());
    }
    auto complete=std::move(mComplete);
    if (complete) complete(result);
    else Notify(mCallback,result);
}
} // namespace Moho
