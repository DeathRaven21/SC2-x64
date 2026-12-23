#include "SavedGameFile.h"
#include "gpg/Str.h"
#include <cstdio>
#include <utility>

namespace Moho {
bool ReadSavedGamePreamble(FILE* file,SavedGamePreamble& block) {
    if (!file || std::fread(&block,sizeof(block),1,file)!=1) return false;
    // 0xa76c90 compares the complete product GUID. The reader consumes
    // exactly 0x2028 bytes, independently of the offset and lengths on disk.
    constexpr SavedGamePreamble expected;
    return block.mSignature==expected.mSignature && block.mVersion==expected.mVersion &&
           block.mProduct==expected.mProduct;
}

void SESSION_RegisterSavedGame() {
    SESSION_RegisterSavedGameHeader();
    SESSION_RegisterSaveData();
    GSMGameData::RegisterReflection();
}

bool IsSavedGame(const std::string& path) {
    std::unique_ptr<FILE,decltype(&std::fclose)> file(std::fopen(path.c_str(),"rb"),&std::fclose);
    SavedGamePreamble block;
    return ReadSavedGamePreamble(file.get(),block);
}

SavedGameReader::SavedGameReader(std::string path) : mPath(std::move(path)) {}

bool SavedGameReader::Open() {
    auto path=gpg::STR_Utf8ToWide(mPath.c_str());
    std::shared_ptr<FILE> file(_wfopen(path.c_str(),L"rb"),SFileStarCloser{});
    SavedGamePreamble block;
    if (!ReadSavedGamePreamble(file.get(),block)) return false;
    mArchive=std::make_unique<gpg::BinaryReadArchive>(file);
    gpg::RRef owner{};
    mArchive->Read(gpg::RTYPE_Of<SSavedGameHeader>(),&mHeader,&owner);
    mArchive->Reset(false);
    return mHeader.mFileVersion==SSavedGameHeader::CurrentFileVersion;
}

std::shared_ptr<SSessionSaveData> SavedGameReader::ReadSession() {
    std::shared_ptr<SSessionSaveData> result;
    gpg::RRef owner{};
    ReadSessionSaveData(*mArchive,result,&owner);
    mArchive->Reset(false);
    return result;
}

SavedGameManager SavedGameReader::ReadManager() {
    SavedGameManager result;
    mArchive->ReadBool(&result.mPresent);
    if (result.mPresent) {
        gpg::RRef owner{};
        mArchive->Read(gpg::RTYPE_Of<GSMGameData>(),&result.mGame,&owner);
        mArchive->ReadUInt(&result.mIndex);
    }
    // 0xa77a59 still calls the manager factory with default settings when
    // absent. Use zero for the index the original leaves uninitialized.
    mArchive->Reset(false);
    return result;
}
} // namespace Moho
