#include "Message.h"
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace Moho {

CMessage::CMessage(uint8_t type,unsigned size) { Reset(type,size); }

void CMessage::Reset(uint8_t type,unsigned size) {
    Resize(size);
    SetType(type);
}
void CMessage::Resize(unsigned size) {
    if (size>MaxPayload) throw std::length_error("message payload too large");
    mBytes.resize(size+HeaderSize,0);                                         // 0x4a4670
    SetLength();
}
void CMessage::SetLength() {
    auto size=Size();
    mBytes[1]=char(size);
    mBytes[2]=char(size>>8);
}
unsigned CMessage::HeaderLength() const {
    return unsigned(uint8_t(mBytes[1])) | (unsigned(uint8_t(mBytes[2]))<<8);
}
unsigned CMessage::PayloadSize() const {
    if (Size()<HeaderSize) return 0;
    unsigned length=HeaderLength();
    return length<HeaderSize ? 0 : length-HeaderSize;
}
void CMessage::Append(const char* bytes,unsigned count) {
    if (Size()<HeaderSize) throw std::logic_error("missing message header");
    if (count>UINT16_MAX-Size()) throw std::length_error("message payload too large");
    if (count) mBytes.InsertRange(mBytes.end(),bytes,bytes+count);             // 0x4a4560, 0x4a4900
    SetLength();
}
bool CMessage::Read(gpg::Stream& source) {
    mBytes.resize(HeaderSize,0);
    if (source.ReadBlock(mBytes.begin(),HeaderSize)!=HeaderSize) return false;
    auto length=HeaderLength();
    if (length<HeaderSize) return false;
    if (length==HeaderSize) return true;
    mBytes.resize(length,0);
    return source.ReadBlock(Payload(),length-HeaderSize)==length-HeaderSize;
}
bool CMessage::Write(gpg::Stream& target) const { return target.WriteBlock(Data(),Size()); }

bool CMessageReader::ReadNonBlocking(gpg::Stream& source) {
    auto receive=[&](unsigned count) {
        auto out=mBytes.begin()+mReceived;
        if (source.mReadPos && size_t(source.mReadEnd-source.mReadPos)>=count) {
            std::memcpy(out,source.mReadPos,count);
            source.mReadPos+=count;
            mReceived+=count;
        } else {
            mReceived+=source.VirtReadNonBlocking(out,count);
        }
    };
    if (mReceived<HeaderSize) {
        if (mBytes.empty()) mBytes.resize(HeaderSize,0);
        receive(HeaderSize-mReceived);
        if (mReceived<HeaderSize) return false;
    }
    unsigned length=HeaderLength();
    if (length<HeaderSize || mReceived>length) return false;
    if (mReceived==length) return true;
    mBytes.resize(length,0);
    receive(length-mReceived);
    return mReceived==length;
}

CMessageStream::CMessageStream(CMessage& message) : mMessage(message),mWriter(&message) { Rewind(); }
CMessageStream::CMessageStream(const CMessage& message) : mMessage(message),mWriter(nullptr) { Rewind(); }
void CMessageStream::Rewind() {
    // Stream's read cursor is mutable, even on the read-only constructor.
    mReadStart=mReadPos=const_cast<char*>(mMessage.Payload());
    const auto available=mMessage.Size()>=CMessage::HeaderSize
        ? mMessage.Size()-CMessage::HeaderSize : 0u;
    mReadEnd=mReadStart+std::min(mMessage.PayloadSize(),available);
    if (mWriter) {
        mWriteStart=mWritePos=mReadStart;
        mWriteEnd=mReadEnd;
    }
}
unsigned CMessageStream::VirtRead(char* buffer,unsigned length) {
    auto count=std::min(length,unsigned(mReadEnd-mReadPos));
    if (count) std::memcpy(buffer,mReadPos,count);
    mReadPos+=count;
    return count;
}
bool CMessageStream::VirtAtEnd() { return mReadPos==mReadEnd; }
bool CMessageStream::VirtWrite(const char* bytes,unsigned length) {
    if (!mWriter || mMessage.Size()<CMessage::HeaderSize) return false;
    auto count=std::min(length,unsigned(mWriteEnd-mWritePos));
    auto tail=length-count;
    if (tail>UINT16_MAX-mWriter->Size()) return false;
    if (count) {
        std::memcpy(mWritePos,bytes,count);
        mWritePos+=count;
    }
    if (tail) {
        auto read=mReadPos-mReadStart;
        auto written=mWritePos-mWriteStart;
        mWriter->Append(bytes+count,tail);
        Rewind();
        mReadPos+=read;
        mWritePos+=written+tail;
    }
    return true;
}

struct CMessageDispatcher::Registration : gpg::DListNode {
    struct ReceiverLink : gpg::DListNode {
        Registration* registration = nullptr;
    } link;
    unsigned first,end;
    IMessageReceiver& receiver;
    CMessageDispatcher& dispatcher;

    Registration(unsigned begin,unsigned stop,IMessageReceiver& r,CMessageDispatcher& d)
        : first(begin),end(stop),receiver(r),dispatcher(d) {
        link.registration=this;
    }
    ~Registration() { link.Unlink(); Unlink(); }
};

CMessageDispatcher::~CMessageDispatcher() {
    while (!mLinks.Empty()) delete static_cast<Registration*>(mLinks.mNext);
}
void CMessageDispatcher::Register(unsigned first,unsigned end,IMessageReceiver& receiver) {
    if (first<end && end>mTable.size()) throw std::out_of_range("message range");
    auto* record=new Registration(first,end,receiver,*this);
    record->MoveToTailOf(&mLinks);
    record->link.MoveToTailOf(&receiver.mLinks);
    for (unsigned i=first;i<end;++i) mTable[i]=&receiver;
}
void CMessageDispatcher::Unregister(unsigned first,unsigned end,IMessageReceiver& receiver) {
    for (auto p=mLinks.mNext;p!=&mLinks;p=p->mNext) {
        auto record=static_cast<Registration*>(p);
        if (record->first==first && record->end==end && &record->receiver==&receiver) {
            Remove(*record);
            return;
        }
    }
}
void CMessageDispatcher::Remove(Registration& removed) {
    for (unsigned i=removed.first;i<removed.end;++i) {
        if (mTable[i]!=&removed.receiver) continue;
        mTable[i]=nullptr;
        // The game considers only later registrations. Removing an
        // overriding receiver does not reactivate an earlier receiver.
        for (auto p=removed.mNext;p!=&mLinks;p=p->mNext) {
            auto later=static_cast<Registration*>(p);
            if (later->first<=i && i<later->end) mTable[i]=&later->receiver;
        }
    }
    delete &removed;
}
bool CMessageDispatcher::Dispatch(CMessage& message) {
    auto receiver=Receiver(message.Type());
    if (!receiver) return false;
    receiver->Receive(message,*this);
    return true;
}
IMessageReceiver::~IMessageReceiver() {
    while (!mLinks.Empty()) {
        auto* link=static_cast<CMessageDispatcher::Registration::ReceiverLink*>(mLinks.mNext);
        auto* record=link->registration;
        record->dispatcher.Remove(*record);
    }
}

INetConnection::~INetConnection() = default;

} // namespace Moho
