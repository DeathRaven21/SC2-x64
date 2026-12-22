#pragma once
#include "LuaObject.h"
#include "SavedGameFile.h"
#include "SimSaveDriver.h"
#include <functional>
#include <vector>

namespace Moho {

SSavedGameHeader CaptureGameHeader(const std::string& session,int focus,
        const std::vector<std::string>& armies,const LuaObject& scenario,
        const std::shared_ptr<LaunchInfoBase>& launch);

// Create the header and session sections on the host thread. SimSaveDriver
// writes the simulation through Writer(), then calls Complete on the host.
// The host owns the request until the completion callback begins.
class SavedGameWriter final : public ISimSaveRequest {
public:
    using Callback=std::function<void(const SimSaveResult&)>;
    SavedGameWriter(std::string path,std::string caption,LuaObject callback={},Callback complete={});
    ~SavedGameWriter() override;
    bool Begin(SSavedGameHeader);
    void WriteSession(const std::shared_ptr<SSessionSaveData>&,const SavedGameManager&);

    gpg::WriteArchive& Writer() override;
    void Complete(const SimSaveResult&) override;
private:
    std::string mPath,mCaption;
    std::wstring mTemporary;
    LuaObject mCallback;
    Callback mComplete;
    std::shared_ptr<FILE> mFile;
    std::unique_ptr<gpg::BinaryWriteArchive> mArchive;
};

} // namespace Moho
