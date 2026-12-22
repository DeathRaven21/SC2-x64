#include "Voice.h"
#include "Console.h"
#include "GSMPlayerMessage.h"
#include "voice_fixture.h"

namespace voicetest {
using namespace Moho;

struct Connection final : INetConnection {
    U slot=0;
    U Address() const override { return 0; }
    std::uint16_t Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const CMessage&) override { std::abort(); }
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override {}
    std::uint64_t SteamId() const override { return Id(slot); }
};
struct Net final : CNetNullConnector {
    void Send(const CMessage& message,INetConnection* target) override {
        Packet(static_cast<Connection*>(target)->slot,message.Data(),message.Size());
    }
};
struct Codec final : VoiceCodec {
    void Start() override { std::putchar('+'); }
    void Stop() override { std::putchar('-'); }
    int Available(U& compressed,U& raw) override { return voicetest::Available(compressed,raw); }
    int Capture(void* dst,U capacity,U& size,U raw,U& rawSize) override {
        return voicetest::Capture(dst,capacity,size,raw,rawSize);
    }
    int Decode(const void* src,U size,void* dst,U capacity,U& written) override {
        return voicetest::Decode(src,size,dst,capacity,written);
    }
};

struct Native {
    Connection connections[4];
    GSMPlayerData players[4];
    Codec codec;
    std::shared_ptr<Net> net=std::make_shared<Net>();
    CVoice& voice=CVoice::Get();
    Native() {
        for (U i=0;i<4;++i) {
            connections[i].slot=i;
            auto& p=players[i];
            p.mId=Id(i);
            p.mUnknown10=Uid(i);
            Fill(i,[&](U offset,const std::string& text) {
                (offset==0x40?p.mUnknown40:p.mDifficulty)=text;
            });
            p.mUnknown94["local"]="transient";
        }
    }

    void Initialize(U i) {
        VoiceServices host;
        host.codec=&codec;
        host.log=Log;
        if (trial%8) host.localPlayer=[this]() -> const GSMPlayerData& { return players[0]; };
        voice.Initialize(players[i],net,std::move(host));
    }
    void Shutdown() { voice.Shutdown(); }
    void Expire() { net.reset(); }
    void Start() { voice.StartRecording(); }
    void Stop() { voice.StopRecording(); }
    void Toggle() { voice.ToggleRecording(); }
    void Key() {
        auto* command=Console::Get().Find("UIToggleVoice");
        Check(command!=nullptr);
        Check(!std::strcmp(command->Help(),
            "UIToggleVoice - Called on key bound request to activate voice recording."));
        command->Execute({"UIToggleVoice"});
    }
    void Update() { voice.Update(); }
    void CallbackAdd(Callback fn) { voice.RegisterCallback(fn); }
    void CallbackRemove(Callback fn) { voice.UnregisterCallback(fn); }
    void Register(U slot,U connection) {
        voice.RegisterClient(players[slot],connection?&connections[connection]:nullptr);
    }
    void Unregister(U uid) { voice.UnregisterClient(uid); }
    void Slots(U slot,bool occupied) {
        for (U i=0x45;i<=0x50;++i)
            Check(bool(connections[slot].Receiver(i))==(occupied && i>=0x46 && i<0x50));
    }
    bool HasVoice(U uid) { return voice.HasVoice(uid); }
    bool Muted(U uid) { return voice.Muted(uid); }
    bool RemoteMuted(U uid) { return voice.RemoteMuted(uid); }
    void SetStatus(U uid,bool flag) { voice.SetHasVoice(uid,flag); }
    void SetRemote(U slot,bool flag) { voice.SetRemoteMuted(players[slot],flag); }
    void SetMute(U uid,bool flag) { voice.SetMuted(uid,flag); }
    void Status(bool theirs,bool ours) {
        CMessage msg(0x47,2);
        msg.Payload()[0]=char(theirs);
        msg.Payload()[1]=char(ours);
        Check(connections[1].Dispatch(msg));
    }
    void Signal(U slot,U type) {
        CMessage msg(type);
        auto& conn=connections[slot];
        conn.Receiver(0x46)->Receive(msg,conn);
    }
    void Sound() {
        CMessage msg(0x46,7);
        std::memcpy(msg.Payload(),"\3\0\0\0mic",7);
        Check(connections[1].Dispatch(msg));
        msg.Payload()[0]=char(255);
        Check(connections[1].Dispatch(msg)); // short payload
    }
    bool Send() { return voice.Send("xyz",3); }
    void IncomingMute(U slot,bool value) {
        CMessage msg(0x48);
        CMessageStream out(msg);
        Check(WriteGSMPlayerData(out,players[slot]));
        out.PutByte(char(value));
        Check(connections[slot].Dispatch(msg));
    }
    void Drain() {
        auto& buffer=voice.Buffer(Uid(1));
        Check(&buffer==&voice.Buffer(Uid(1)));
        char out[16];
        buffer.Read(out,sizeof out);
        Dump(out,sizeof out);
    }
};
} // namespace voicetest

int main(int argc,char** argv) { return voicetest::Run<voicetest::Native>(argc,argv); }
