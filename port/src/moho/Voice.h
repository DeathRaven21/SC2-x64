#pragma once
#include "GSMPlayerData.h"
#include "NetConnector.h"
#include "VoiceTables.h"
#include <functional>

namespace Moho {

// The codec belongs to the session host. Counts passed to and returned by
// these methods are byte counts, including the uncompressed sample data.
struct VoiceCodec {
    virtual ~VoiceCodec()=default;
    virtual void Start()=0;
    virtual void Stop()=0;
    virtual int Available(unsigned& compressed,unsigned& uncompressed)=0;
    virtual int Capture(void* dst,unsigned capacity,unsigned& bytes,
                        unsigned rawCapacity,unsigned& rawBytes)=0;
    virtual int Decode(const void* src,unsigned size,void* dst,unsigned capacity,unsigned& bytes)=0;
};

struct VoiceServices {
    VoiceCodec* codec=nullptr;
    audio::VoiceOutput* mixer=nullptr;
    const CommandLine* args=nullptr;
    std::function<const GSMPlayerData&()> localPlayer;
    std::function<void(const char*)> log;
};

class CVoice final {
public:
    using Speaking=void(*)(unsigned);
    static CVoice& Get();                                                     // 0x108da40
    CVoice();                                                                 // 0xa9a7e0
    ~CVoice();                                                                // 0xa99980
    void Initialize(GSMPlayerData,std::weak_ptr<INetConnector>,VoiceServices={}); // 0xa9b270
    void Shutdown();                                                          // 0xa9b510
    void RegisterClient(const GSMPlayerData&,INetConnection*);                 // 0xa9adb0
    void UnregisterClient(unsigned uid);                                      // 0xa9af20
    bool HasVoice(unsigned uid) const;                                        // 0xa9aad0
    bool Muted(unsigned uid) const;                                           // 0xa9ab80
    bool RemoteMuted(unsigned uid) const;                                     // 0xa9ac30
    void SetHasVoice(unsigned uid,bool);                                      // 0xa9ad60
    void SetRemoteMuted(const GSMPlayerData&,bool);                            // 0xa9afc0
    void SetMuted(unsigned uid,bool);                                         // 0xa9b0b0
    void RegisterCallback(Speaking);                                         // 0xa9ace0
    void UnregisterCallback(Speaking);                                       // 0xa9ad20
    void StartRecording();                                                    // 0xa9b7d0
    void StopRecording();                                                     // 0xa9b800
    void ToggleRecording();
    void Update();                                                            // 0xa9b670
    bool Send(const void*,unsigned bytes);                                    // 0xa9a320
    void Receive(CMessage&,CMessageDispatcher&);                              // 0xa99ad0
    void Play(unsigned uid,const void*,unsigned bytes);                       // 0xa9a5e0
    VoiceBuffer& Buffer(unsigned uid);                                        // 0xa9a8c0
    void ReleaseBuffer(unsigned uid);                                         // 0xa9aa00

private:
    struct Forwarder final : IMessageReceiver {
        explicit Forwarder(CVoice& owner) : voice(owner) {}                    // 0xa9b860
        void Receive(CMessage&,CMessageDispatcher&) override;                 // 0xa9b880
        CVoice& voice;
    };
    VoiceBuffer& NewBuffer(unsigned uid);                                     // 0xa9a950
    const GSMPlayerData& Local() const;
    void Log(const char*,...) const;
    void SendStatus(const PlayerVoiceConfig&,bool remoteHasVoice);
    PlayerVoiceConfig* Find(INetConnection&);
    PlayerVoiceConfig* FindById(INetConnection&);

    mutable std::recursive_mutex mutex;
    detail::VoiceBuffers buffers;
    Speaking speaking=nullptr;
    detail::VoicePlayers players;
    GSMPlayerData local;
    bool initialized=false;
    std::weak_ptr<INetConnector> connector;
    std::unique_ptr<Forwarder> forwarder;
    bool recording=false;
    VoiceServices services;
};
} // namespace Moho
