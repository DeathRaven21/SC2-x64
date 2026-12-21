#include "../src/moho/Message.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

namespace messages {
using Message=Moho::CMessage;
using Reader=Moho::CMessageReader;

struct Input final : gpg::Stream {
    unsigned blocking=0,nonBlocking=0;
    explicit Input(std::string& data) { mReadStart=mReadPos=mReadEnd=data.data(); }
    void Offer(unsigned n) { mReadEnd=mReadPos+n; }
    unsigned Offset() const { return unsigned(mReadPos-mReadStart); }
    unsigned Blocking() const { return blocking; }
    unsigned NonBlocking() const { return nonBlocking; }
    unsigned Copy(char* out,unsigned n) {
        unsigned count=std::min(n,unsigned(mReadEnd-mReadPos));
        std::memcpy(out,mReadPos,count);
        mReadPos+=count;
        return count;
    }
    unsigned VirtRead(char* out,unsigned n) override { ++blocking; return Copy(out,n); }
    unsigned VirtReadNonBlocking(char* out,unsigned n) override { ++nonBlocking; return Copy(out,n); }
};
struct View {
    Moho::CMessageStream stream;
    View(Message& message,bool readOnly) :
        stream(readOnly ? Moho::CMessageStream(static_cast<const Message&>(message))
                        : Moho::CMessageStream(message)) {}
    unsigned Read(char* out,unsigned n) { return stream.VirtRead(out,n); }
    bool Write(const char* data,unsigned n) { return stream.VirtWrite(data,n); }
    bool End() { return stream.VirtAtEnd(); }
    unsigned ReadAt() { return unsigned(stream.mReadPos-stream.mReadStart); }
    unsigned Written() { return unsigned(stream.mWritePos-stream.mWriteStart); }
    void Rewind() { stream.Rewind(); }
    void WriteMessage(const Message& message) { if (!message.Write(stream)) std::abort(); }
};

struct Receiver final : Moho::IMessageReceiver {
    unsigned id;
    explicit Receiver(unsigned n) : id(n) {}
    void Receive(Message& msg,Moho::CMessageDispatcher& from) override {
        if (from.Receiver(msg.Type())!=this) std::abort();
        msg.Payload()[0]=char(id);
    }
};
struct Dispatcher {
    Moho::CMessageDispatcher storage;
    Moho::CMessageDispatcher* active=&storage;
    void Add(unsigned first,unsigned end,Receiver& target) { active->Register(first,end,target); }
    void Remove(unsigned first,unsigned end,Receiver& target) { active->Unregister(first,end,target); }
    bool Dispatch(Message& msg) { return active->Dispatch(msg); }
};
struct Connection final : Dispatcher, Moho::INetConnection {
    Connection() { active=this; }
    using Dispatcher::Add;
    uint32_t Address() const override { return 0; }
    uint16_t Port() const override { return 0; }
    float Latency() const override { return 0; }
    float LastReceiveAge() const override { return 0; }
    void Send(const Message&) override {}
    void CloseSend() override {}
    std::string AddressString() const override { return {}; }
    void Disconnect() override {}
    uint64_t SteamId() const override { return 0; }
};

static void Limits() {
    Message max(3,65532);
    View target(max,false);
    char single=0;
    std::string excess(65533,0);
    if (target.Write(excess.data(),65533) || target.Written()) std::abort();
    try { max.Resize(65533); std::abort(); } catch (const std::length_error&) {}
    try { max.Append(&single,1); std::abort(); } catch (const std::length_error&) {}
    std::string partial(1,0);
    Input shortSource(partial);
    shortSource.Offer(1);
    if (max.Read(shortSource)) std::abort();
    View shortView(max,true);
    if (!shortView.End()) std::abort();
    Receiver receiver(1);
    Dispatcher dispatch;
    try { dispatch.Add(0,257,receiver); std::abort(); } catch (const std::out_of_range&) {}
}
} // namespace messages
#include "message_script.inc"

int main(int argc,char** argv) {
    messages::Limits();
    return messages::Run(argc>1 ? std::atoi(argv[1]) : 2048);
}
