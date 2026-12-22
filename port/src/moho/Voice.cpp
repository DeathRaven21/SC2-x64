#include "Voice.h"
#include "../gpg/FloatMath.h"
#include "GSMPlayerMessage.h"
#include <cstdarg>
#include <cstdio>
#include <utility>
#include <vector>

namespace Moho {
namespace {
const char* MutedText(bool value) { return value?"muted":"not muted"; }
} // namespace

CVoice::CVoice()=default;
CVoice::~CVoice()=default;
CVoice& CVoice::Get() {
    static CVoice instance;
    return instance;
}

void CVoice::Log(const char* format,...) const {
    if (!services.log) return;
    va_list args;
    va_start(args,format);
    va_list copy;
    va_copy(copy,args);
    int size=std::vsnprintf(nullptr,0,format,copy);
    va_end(copy);
    if (size>=0) {
        std::vector<char> result(std::size_t(size)+1);
        std::vsnprintf(result.data(),result.size(),format,args);
        va_end(args);
        services.log(result.data());
    } else va_end(args);
}

const GSMPlayerData& CVoice::Local() const {
    if (services.localPlayer) return services.localPlayer();
    Log("No GSM. Using Dummy Player Data in ConnectionAdapter::GetLocalPlayerData");
    static const GSMPlayerData dummy;
    return dummy;
}

void CVoice::Initialize(GSMPlayerData player,std::weak_ptr<INetConnector> net,VoiceServices host) {
    std::lock_guard lock(mutex);
    if (initialized) return;
    recording=false;
    connector=net;                                                            // 0xa9b3d0
    local=player;                                                             // 0xa9b410
    local.mUnknown0C=gpg::LoadX87(player.mUnknown0C);
    local.mUnknown38=gpg::LoadX87(player.mUnknown38);
    detail::AddVoicePlayer(players,{player.mId,player.mUnknown10,nullptr});
    forwarder=std::make_unique<Forwarder>(*this);
    services=std::move(host);
    initialized=true;
}

void CVoice::Shutdown() {
    std::lock_guard lock(mutex);
    if (!initialized) return;
    initialized=false;
    StopRecording();
    for (auto& player:players) UnregisterClient(player.first);
    forwarder.reset();
    players.clear();
}

void CVoice::RegisterClient(const GSMPlayerData& player,INetConnection* connection) {
    if (!connection) {
        Log("WTH? Don't pass a null ptr to CVoice::RegisterClient.");
        return;
    }
    std::lock_guard lock(mutex);
    PlayerVoiceConfig config{player.mId,player.mUnknown10,connection};
    auto inserted=detail::AddVoicePlayer(players,config);
    if (!inserted.second) inserted.first->second=config;
    if (forwarder) connection->Register(0x46,0x50,*forwarder);
}

void CVoice::UnregisterClient(unsigned uid) {
    std::lock_guard lock(mutex);
    ReleaseBuffer(uid);
    auto it=players.find(uid);
    if (it==players.end()) {
        Log("VOICEVOiCE: Unregistering %d",int(uid));
        return;
    }
    it->second.connection=nullptr;
    it->second.active=false;
}

VoiceBuffer& CVoice::NewBuffer(unsigned uid) {
    std::lock_guard lock(mutex);
    auto buffer=std::make_unique<VoiceBuffer>(services.mixer,services.args);
    auto& slot=detail::VoiceBufferSlot(buffers,uid);
    slot=std::move(buffer);
    return *slot;
}

VoiceBuffer& CVoice::Buffer(unsigned uid) {
    std::lock_guard lock(mutex);
    auto it=buffers.find(uid);
    return it==buffers.end()?NewBuffer(uid):*it->second;
}

void CVoice::ReleaseBuffer(unsigned uid) {
    std::lock_guard lock(mutex);
    buffers.erase(uid);
}

void CVoice::RegisterCallback(Speaking fn) {
    std::lock_guard lock(mutex);
    speaking=fn;
}
void CVoice::UnregisterCallback(Speaking fn) {
    std::lock_guard lock(mutex);
    if (speaking==fn) speaking=nullptr;
}

bool CVoice::HasVoice(unsigned uid) const {
    std::lock_guard lock(mutex);
    auto it=players.find(uid);
    return it!=players.end() && it->second.hasVoice;
}
bool CVoice::Muted(unsigned uid) const {
    std::lock_guard lock(mutex);
    auto it=players.find(uid);
    return it==players.end() || it->second.muted;
}
bool CVoice::RemoteMuted(unsigned uid) const {
    std::lock_guard lock(mutex);
    auto it=players.find(uid);
    return it==players.end() || it->second.remoteMuted;
}

void CVoice::SetHasVoice(unsigned uid,bool enabled) {
    std::lock_guard lock(mutex);
    auto it=players.find(uid);
    if (it!=players.end()) it->second.hasVoice=enabled;
}

void CVoice::SetRemoteMuted(const GSMPlayerData& player,bool value) {
    std::lock_guard lock(mutex);
    auto it=players.find(player.mUnknown10);
    if (it!=players.end()) {
        it->second.remoteMuted=value;
        Log("VOICEVOICEVOICE     >>>>    We were just %s by %s[%d]",
            MutedText(value),player.mUnknown40.c_str(),int(player.mUnknown10));
    } else {
        Log("VOICEVOICEVOICE     >>>>    Failed to process remote %s from %s[%d] because we have no voice config for them",
            MutedText(value),player.mUnknown40.c_str(),int(player.mUnknown10));
    }
}

void CVoice::SetMuted(unsigned uid,bool value) {
    std::lock_guard lock(mutex);
    auto it=players.find(uid);
    if (it==players.end() || !it->second.connection) return;
    auto& config=it->second;
    config.muted=value;
    CMessage message(0x48);
    CMessageStream stream(message);
    if (!WriteGSMPlayerData(stream,Local())) return;
    char status=char(config.muted);
    if (!stream.WriteBlock(&status,1)) return;
    if (auto net=connector.lock()) net->Send(message,config.connection);
    Log("VOICEVOICEVOICE     >>>>    Just told uid %d that I have %s them",int(uid),MutedText(config.muted));
}

void CVoice::Forwarder::Receive(CMessage& message,CMessageDispatcher& dispatcher) {
    voice.Receive(message,dispatcher);
}

PlayerVoiceConfig* CVoice::Find(INetConnection& connection) {
    for (auto& entry:players) if (entry.second.connection==&connection) return &entry.second;
    return nullptr;
}

PlayerVoiceConfig* CVoice::FindById(INetConnection& connection) {
    for (auto& entry:players)
        if (std::uint64_t(entry.second.id)==connection.SteamId()) return &entry.second;
    return nullptr;
}

void CVoice::SendStatus(const PlayerVoiceConfig& config,bool remoteHasVoice) {
    CMessage message(0x47);
    CMessageStream stream(message);
    stream.PutByte(char(HasVoice(Local().mUnknown10)));
    stream.PutByte(char(remoteHasVoice));
    if (auto net=connector.lock()) net->Send(message,config.connection);
}

void CVoice::Receive(CMessage& message,CMessageDispatcher& dispatcher) {
    std::lock_guard lock(mutex);
    auto& connection=static_cast<INetConnection&>(dispatcher);
    CMessageStream stream(static_cast<const CMessage&>(message));
    switch (message.Type()) {
    case 0x46: {
        auto* config=Find(connection);
        if (!config) break;
        unsigned bytes;
        if (!stream.ReadUInt32(bytes) || message.Size()<7 || bytes>message.Size()-7) break;
        std::vector<char> data(bytes);
        if (bytes && stream.ReadBlock(data.data(),bytes)!=bytes) break;
        auto uid=config->uid;
        if (!Muted(uid) && !RemoteMuted(uid)) {
            if (speaking) speaking(uid);
            Play(uid,data.data(),bytes);
        }
        break;
    }
    case 0x47: {
        auto* config=Find(connection);
        std::uint8_t theirs,ours;
        if (!config || !stream.ReadUInt8(theirs) || !stream.ReadUInt8(ours)) break;
        auto uid=config->uid;
        if (bool(theirs)!=HasVoice(uid)) SetHasVoice(uid,theirs!=0);
        if (bool(ours)!=HasVoice(Local().mUnknown10)) SendStatus(*config,theirs!=0);
        Log("VOICEVOICEVOICE     >>>>    Voice: Rcv %d %s voice",int(uid),HasVoice(uid)?"HAS":"does NOT HAVE");
        break;
    }
    case 0x48: {
        GSMPlayerData player;
        std::uint8_t value;
        if (!ReadGSMPlayerData(stream,player) || !stream.ReadUInt8(value)) break;
        if (bool(value)!=RemoteMuted(player.mUnknown10)) SetRemoteMuted(player,value!=0);
        Log("VOICEVOICEVOICE     >>>>    Voice: Rcv %s %s",value?"mute":"un-mute",player.mUnknown40.c_str());
        break;
    }
    case 0x6f:
        if (auto* config=FindById(connection)) {
            Log("VOICEVOICEVOICE     >>>>    Just received CONNMSG_ConnectionMade from %d",int(config->id));
            config->active=true;
            config->connection=&connection;
            SendStatus(*config,HasVoice(config->uid));
        } else {
            // The x86 diagnostic reads the end sentinel as a player.
            Log("VOICEVOICEVOICE     >>>>    Unable to process CONNMSG_ConnectionMade from %d because we can't find a player config for them",-1);
        }
        break;
    case 0x70:
    case 0x71:
        if (auto* config=FindById(connection)) {
            unsigned uid=config->uid;
            UnregisterClient(uid);
            Log("VOICEVOICEVOICE     >>>>    Just received CONNMSG_ConnectionClosed from %d",int(uid));
        } else Log("VOICEVOICEVOICE     >>>>    Unable to process CONNMSG_ConnectionClosed from %d because we can't find a player config for them",-1);
        break;
    default:
        Log("VOICEVOICEVOICE     >>>>    VOICE: Ignoring unrecognized voice message w/ type %d",int(message.Type()));
        break;
    }
}

bool CVoice::Send(const void* data,unsigned bytes) {
    std::lock_guard lock(mutex);
    if (!initialized || bytes>CMessage::MaxPayload-4 || (bytes && !data)) return false;
    CMessage message(0x46);
    CMessageStream stream(message);
    if (!stream.WriteUInt32(bytes) ||
        (bytes && !stream.WriteBlock(static_cast<const char*>(data),bytes))) return false;
    for (auto& entry:players) {
        auto& p=entry.second;
        if (p.active && p.connection && !Muted(p.uid) && !RemoteMuted(p.uid))
            if (auto net=connector.lock()) net->Send(message,p.connection);
    }
    return true;
}

void CVoice::Play(unsigned uid,const void* data,unsigned bytes) {
    std::lock_guard lock(mutex);
    Log("Received voice message of %d compressed bytes from %d",int(bytes),int(uid));
    auto* codec=services.codec;
    if (!codec) return;
    std::vector<char> samples(0x5800);
    unsigned written=0;
    int result=codec->Decode(data,bytes,samples.data(),unsigned(samples.size()),written);
    if (result==4) {
        // The original drops the retry buffer before the ring write. Preserve
        // its first-buffer source only while the reported count fits there.
        std::vector<char> retry(written);
        result=codec->Decode(data,bytes,retry.data(),unsigned(retry.size()),written);
    }
    if (!result && written<=samples.size()) Buffer(uid).Write(samples.data(),written);
}

void CVoice::StartRecording() {
    if (!recording && initialized) {
        recording=true;
        if (services.codec) services.codec->Start();
    }
}

void CVoice::StopRecording() {
    if (recording) {
        recording=false;
        if (services.codec) services.codec->Stop();
    }
}

void CVoice::ToggleRecording() {
    if (recording) StopRecording();
    else StartRecording();
}

void CVoice::Update() {
    auto* codec=services.codec;
    if (!codec) return;
    unsigned bytes=0,raw=0;
    codec->Available(bytes,raw);
    while (bytes) {
        std::vector<char> data(bytes);
        unsigned size=0,rawSize=0;
        if (codec->Capture(data.data(),bytes,size,raw,rawSize)) continue;
        if (size<=bytes) Send(data.data(),size);
        codec->Available(bytes,raw);
        if (speaking) speaking(local.mUnknown10);
    }
}
} // namespace Moho
