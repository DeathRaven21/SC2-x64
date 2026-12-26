#pragma once
#include "ReplayFile.h"
#include "ClientManager.h"
#include <memory>
#include <string>
#include <vector>

namespace Moho {
class CDecoder;

bool ValidReplayName(const std::string&);
// Return plain local filenames, newest first, with the original extension.
// Decode and retain the selected file only when the player opens it.
bool ListLocalReplays(std::vector<std::string>&);

// The decoder records complete dispatched messages, including the source
// switches and advances. No state from the rendering thread is serialized.
// The simulation and the host may release their ends in either order.
class LocalReplayRecording {
    struct Data;
    struct Output;
    std::shared_ptr<Data> mData;
    std::string mName,mError;
    bool mStarted=false,mFinished=false;
protected:
    bool Fail(const char*);
public:
    LocalReplayRecording()=default;
    LocalReplayRecording(const LocalReplayRecording&)=delete;
    LocalReplayRecording& operator=(const LocalReplayRecording&)=delete;
    bool Capture(const LaunchInfoNew&,const std::string& title="Skirmish");
    bool Start(const char* name,CDecoder&);
    bool SaveCopy(const char* name);
    bool Finish();
    bool Recording() const;
    unsigned Beats() const;
    const std::string& LastError() const { return mError; }
};

// Open once, validate the message framing and use that same immutable input
// for the client. No lookups against profiles or global replay directories.
class LocalReplay {
    std::unique_ptr<gpg::Stream> mInput;
public:
    ReplayHeader header;
    unsigned beats=0,commands=0;
    // A recorded CheckSync(0) before the first advance belongs to the
    // opening frame published by the PC simulation driver.
    bool initialSync=false;
    bool Open(const std::string& name);
    std::unique_ptr<IClientManager> MakeClients();
};
} // namespace Moho
