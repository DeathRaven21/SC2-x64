#include "LocalReplay.h"
#include "ReplaySession.h"
#include "CommandDecoder.h"
#include "ClientReplay.h"
#include "SaveSlot.h"
#include "gpg/FileStream.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <limits>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace Moho {
namespace {
constexpr unsigned maxBytes=128u<<20;
bool Exists(const std::string& path) {
    return GetFileAttributesA(path.c_str())!=INVALID_FILE_ATTRIBUTES;
}
std::size_t ReplaySize(const std::string& name) {
    auto flags=GetFileAttributesA(name.c_str());
    if (flags==INVALID_FILE_ATTRIBUTES ||
        (flags&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DEVICE)))
        return 0;
    std::error_code ec;
    auto bytes=std::filesystem::file_size(name,ec);
    return ec || bytes>maxBytes?0:std::size_t(bytes);
}
struct Input final : gpg::Stream {
    std::vector<char> data;
    bool VirtAtEnd() override { return mReadPos==mReadEnd; }
    bool Load(const std::string& name) {
        auto bytes=ReplaySize(name);
        if (!bytes) return false;
        std::unique_ptr<FILE,decltype(&std::fclose)> file(std::fopen(name.c_str(),"rb"),&std::fclose);
        if (!file) return false;
        data.resize(bytes);
        if (std::fread(data.data(),1,data.size(),file.get())!=data.size() ||
            std::fgetc(file.get())!=EOF || std::ferror(file.get())) return false;
        mReadStart=mReadPos=data.data();
        mReadEnd=mReadStart+data.size();
        return true;
    }
};
} // namespace

bool ValidReplayName(const std::string& path) {
    auto dot=path.rfind('.');
    if (dot==std::string::npos || dot>64 || path.size()>77) return false;
    auto ext=path.substr(dot);
    for (char& c:ext) if ('a'<=c && c<='z') c=char(c-'a'+'A');
    return (ext==".SC2REPLAY" || ext==".SC2REPLAYDLC") &&
           ValidSaveSlot(path.substr(0,dot)+".sav");
}

bool ListLocalReplays(std::vector<std::string>& names) {
    namespace fs=std::filesystem;
    struct File { fs::file_time_type modified; std::string name; };
    std::vector<File> files;
    names.clear();
    std::error_code ec;
    for (fs::directory_iterator it(".",ec),end;!ec && it!=end;it.increment(ec)) {
        auto leaf=it->path().filename().native();
        if (std::any_of(leaf.begin(),leaf.end(),[](auto c) { return unsigned(c)>127; })) continue;
        std::string name(leaf.begin(),leaf.end());
        if (!ValidReplayName(name) || !ReplaySize(name)) continue;
        std::error_code error;
        auto modified=it->last_write_time(error);
        if (!error) files.push_back({modified,std::move(name)});
    }
    if (ec) return false;
    std::sort(files.begin(),files.end(),[](const File& a,const File& b) {
        if (a.modified!=b.modified) return a.modified>b.modified;
        return a.name<b.name;
    });
    for (auto& file:files) names.push_back(std::move(file.name));
    return true;
}

struct LocalReplayRecording::Data final : gpg::Stream {
    std::vector<char> bytes;
    unsigned complete=0,beats=0;
    bool failed=false,active=false;
    bool VirtWrite(const char* data,unsigned count) override {
        if (failed || count>maxBytes-bytes.size()) {
            failed=true;
            return false;
        }
        bytes.insert(bytes.end(),data,data+count);
        return true;
    }
};

struct LocalReplayRecording::Output final : gpg::Stream {
    std::weak_ptr<Data> owner;
    explicit Output(const std::shared_ptr<Data>& data):owner(data) {}
    ~Output() override {
        if (auto p=owner.lock()) p->active=false;
    }
    bool VirtWrite(const char* data,unsigned count) override {
        auto p=owner.lock();
        return !p || !p->active || p->VirtWrite(data,count);
    }
    bool VirtFlush() override {
        auto p=owner.lock();
        if (!p || !p->active) return true;
        if (p->failed) return false;
        // The decoder flushes exactly once for every dispatched advance.
        p->complete=unsigned(p->bytes.size());
        ++p->beats;
        return true;
    }
};

bool LocalReplayRecording::Fail(const char* why) { mError=why; return false; }

bool LocalReplayRecording::Capture(const LaunchInfoNew& launch,const std::string& title) {
    if (mStarted) return Fail("Replay already started.");
    auto data=std::make_shared<Data>();
    if (!WriteReplayHeader(*data,title,launch)) return Fail("Invalid replay launch.");
    mData=std::move(data);
    mError.clear();
    return true;
}

bool LocalReplayRecording::Start(const char* name,CDecoder& decoder) {
    if (!mData || mStarted) return Fail("Replay requires a fresh local match.");
    if (name && (!ValidReplayName(name) || Exists(name)))
        return Fail("Choose a new local replay name.");
    if (!decoder.BeginRecording(std::make_unique<Output>(mData)))
        return Fail("The local client is already recording.");
    mName=name?name:"";
    mStarted=mData->active=true;
    mError.clear();
    return true;
}

bool LocalReplayRecording::SaveCopy(const char* name) {
    if (!mStarted || !mData || !mData->complete) return Fail("No complete replay beat.");
    if (mData->failed) return Fail("Replay exceeds the local recording limit.");
    if (!name || !ValidReplayName(name)) return Fail("Invalid local replay name.");
    // Creation mode 1 means CREATE_NEW. The prior existence check in Start
    // is for early feedback only. A later collision cannot replace a file.
    gpg::FileStream file(name,gpg::Stream::ModeSend,1);
    if (!file.mModes) return Fail("Cannot create a new local replay.");
    if (!file.WriteBlock(mData->bytes.data(),mData->complete) || !file.VirtFlush() ||
        file.VirtTell(gpg::Stream::ModeSend)!=mData->complete)
        return Fail("Replay write failed.");
    mError.clear();
    return true;
}

bool LocalReplayRecording::Finish() {
    if (!mStarted || !mData) return Fail("Replay has not started.");
    if (mFinished) return true;
    mData->active=false;
    if (!mName.empty() && !SaveCopy(mName.c_str())) return false;
    mFinished=true;
    mError.clear();
    return true;
}
unsigned LocalReplayRecording::Beats() const { return mData?mData->beats:0; }
bool LocalReplayRecording::Recording() const { return mData && mData->active && !mData->failed; }

bool LocalReplay::Open(const std::string& name) {
    header={};
    mInput.reset();
    beats=commands=0;
    initialSync=false;
    auto source=std::make_unique<Input>();
    if (!ValidReplayName(name) || !source->Load(name)) return false;
    ReplayHeader decoded;
    if (!ReadReplayHeader(*source,decoded)) return false;
    auto start=source->mReadPos;
    unsigned count=0,actions=0;
    // The local recorder flushes at an advance. A PC recording may also
    // close there with a source switch or sync report and a final control
    // packet. Neither marker contributes a beat to the observer's limit.
    enum class Tail { Pending, Advance, Metadata, Closed };
    Tail tail=Tail::Pending;
    bool valid=false,opening=false;
    CMessage packet(0);
    while (!source->AtEnd()) {
        if (!packet.Read(*source) || packet.Type()>0x1e) return false;
        CMessageStream fields(packet);
        if (packet.Type()==0) {
            unsigned n;
            if (packet.PayloadSize()!=4 || !fields.ReadUInt32(n) || !n ||
                n>unsigned(std::numeric_limits<int>::max())-count) return false;
            count+=n;
            tail=Tail::Advance;
        } else if (packet.Type()==1) {
            if (packet.PayloadSize()!=1) return false;
            valid=decoded.mSources.Contains(std::uint8_t(fields.GetByte()));
            if (!valid) return false;
            if (tail==Tail::Advance) tail=Tail::Metadata;
        } else {
            if (!valid) return false;
            // CDecoder writes the message before closing the stream for
            // StopRecording (0x7ef9d0) or EjectOthers (0x7ef9f0).
            if (packet.Type()==0x1d || packet.Type()==0x1e) {
                if (packet.PayloadSize() || !source->AtEnd() || tail==Tail::Pending) return false;
                tail=Tail::Closed;
                break;
            }
            if (packet.Type()==3) {
                if (packet.PayloadSize()!=20) return false; // 16-byte sync digest and beat
                if (!count) {
                    char digest[16];
                    unsigned beat;
                    if (fields.ReadBlock(digest,sizeof digest)!=sizeof digest || !fields.ReadUInt32(beat))
                        return false;
                    opening|=beat==0;
                }
                if (tail==Tail::Advance) tail=Tail::Metadata;
            } else tail=Tail::Pending;
            ++actions;
        }
    }
    if (!count || (tail!=Tail::Advance && tail!=Tail::Closed)) return false;
    source->mReadPos=start;
    mInput=std::move(source);
    header=std::move(decoded);
    beats=count;
    commands=actions;
    initialSync=opening;
    return true;
}

// 0xa74c70..0xa74d28. Slot zero owns the recorded command stream. Slot
// one is the local observer. There is no network connector.
std::unique_ptr<IClientManager> LocalReplay::MakeClients() {
    return CreateReplayClients(std::move(mInput),header.mSources);
}
} // namespace Moho
