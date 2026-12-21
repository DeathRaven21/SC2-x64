#pragma once
#include "gpg/DListNode.h"
#include "gpg/Stream.h"
#include "gpg/fastvector.h"
#include <array>
#include <cstdint>
#include <string>

namespace Moho {

// A message starts with its dispatch byte and a little-endian total size.
// The original uses fastvector_n<char,64> even for header-only messages.
class CMessage {
public:
    static constexpr unsigned HeaderSize = 3;
    static constexpr unsigned MaxPayload = UINT16_MAX-HeaderSize;

    explicit CMessage(uint8_t type,unsigned payloadSize = 0);                   // 0x4a93a0
    void Reset(uint8_t type,unsigned payloadSize);                              // 0x4a3d40
    void Resize(unsigned payloadSize);                                         // 0x4a3d90
    void SetType(uint8_t type) { mBytes[0]=char(type); }
    uint8_t Type() const { return Size() ? uint8_t(mBytes[0]) : 0; }
    unsigned PayloadSize() const;                                              // 0x4a3e90
    const char* Data() const { return mBytes.begin(); }
    unsigned Size() const { return unsigned(mBytes.size()); }
    unsigned Capacity() const { return unsigned(mBytes.capacity()); }
    const char* Payload() const { return Data()+HeaderSize; }
    char* Payload() { return mBytes.begin()+HeaderSize; }
    bool Read(gpg::Stream& source);                                            // 0x4a3dc0
    bool Write(gpg::Stream& target) const;                                     // 0x4a3eb0
    void Append(const char* bytes,unsigned count);                             // 0x4a3e60
protected:
    CMessage() = default;
    unsigned HeaderLength() const;
    void SetLength();
    gpg::fastvector_n<char,64> mBytes;
};

class CMessageReader : public CMessage {
public:
    bool ReadNonBlocking(gpg::Stream& source);                                 // 0x4a3ee0
    void Clear() { mBytes.ResetStorage(); mReceived=0; }                       // 0x4a9440
    unsigned Received() const { return mReceived; }
private:
    unsigned mReceived = 0;
};

// The message must outlive the stream. Read and write cursors advance
// independently, including when a write moves the storage to the heap.
class CMessageStream final : public gpg::Stream {
public:
    explicit CMessageStream(CMessage&);                                       // 0x4a3fe0
    explicit CMessageStream(const CMessage&);                                 // 0x4a4070
    void Rewind();                                                            // 0x4a40c0
    unsigned VirtRead(char*,unsigned) override;                               // 0x4a4100
    bool VirtAtEnd() override;                                                // 0x4a4130
    bool VirtWrite(const char*,unsigned) override;                            // 0x4a4140
private:
    const CMessage& mMessage;
    CMessage* mWriter;
};

class CMessageDispatcher;
class IMessageReceiver {
public:
    IMessageReceiver() = default;
    IMessageReceiver(const IMessageReceiver&) = delete;
    IMessageReceiver& operator=(const IMessageReceiver&) = delete;
    virtual void Receive(CMessage&,CMessageDispatcher&) = 0;
protected:
    ~IMessageReceiver();                                                      // 0x4a44c0
private:
    friend class CMessageDispatcher;
    gpg::DListNode mLinks;
};

class CMessageDispatcher {
public:
    CMessageDispatcher() = default;
    CMessageDispatcher(const CMessageDispatcher&) = delete;
    CMessageDispatcher& operator=(const CMessageDispatcher&) = delete;
    ~CMessageDispatcher();                                                    // 0x4a4260

    void Register(unsigned first,unsigned end,IMessageReceiver&);              // 0x4a4330
    void Unregister(unsigned first,unsigned end,IMessageReceiver&);
    IMessageReceiver* Receiver(uint8_t type) const { return mTable[type]; }
    bool Dispatch(CMessage&);                                                 // 0x4a44a0
private:
    friend class IMessageReceiver;
    struct Registration;
    void Remove(Registration&);                                               // 0x4a4420
    gpg::DListNode mLinks;
    std::array<IMessageReceiver*,256> mTable{};
};

// The original RTTI places the non-polymorphic dispatcher base after
// INetConnection's vptr. A connector owns and destroys concrete connections.
class INetConnection : public CMessageDispatcher {
public:
    virtual uint32_t Address() const = 0;
    virtual uint16_t Port() const = 0;
    virtual float Latency() const = 0;
    virtual float LastReceiveAge() const = 0;
    virtual void Send(const CMessage&) = 0;
    virtual void CloseSend() = 0;
    virtual std::string AddressString() const = 0;
    virtual void Disconnect() = 0;
    virtual uint64_t SteamId() const = 0;
protected:
    ~INetConnection();                                                         // 0x4a94b0
};

} // namespace Moho
