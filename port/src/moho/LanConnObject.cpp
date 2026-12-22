#include "LanConnObject.h"
#include "GSMGameMessage.h"
#include "GSMMessageFields.h"
#include "Message.h"
#include "MessageWait.h"
#include "gpg/Log.h"
#include <chrono>
#include <cstring>
#include <thread>
#include <utility>

namespace Moho {
namespace {
constexpr unsigned short discoveryPort=15001;
constexpr unsigned char queryType=0xf5,replyType=0xf6;

NetDatagram Packet(const CMessage& message) {
    NetDatagram packet;
    packet.resize(message.Size(),0);
    std::memcpy(packet.begin(),message.Data(),message.Size());
    return packet;
}
}

LanConnObject::Services LanConnObject::Transport(NetDatagramHost& host,MessageWaitSet& waitSet) {
    Services services;
    services.open=[&host](unsigned short port,INetDatagramHandler& handler) {
        return NET_OpenDatagramSocket(host,port,handler);
    };
    services.watch=[&waitSet](void* event,bool add) {
        if (add) waitSet.Add(event);
        else waitSet.Remove(event);
    };
    services.launch=[](Worker worker) {
        auto thread=std::make_shared<std::thread>();
        Join join=[thread] { if (thread->joinable()) thread->join(); };
        *thread=std::thread(std::move(worker));
        return join;
    };
    services.wait=[](unsigned ms) {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        return true;
    };
    return services;
}

LanConnObject::LanConnObject(Services services):mServices(std::move(services)) {
    mTimer.Reset();
}
LanConnObject::~LanConnObject() {
    std::unique_lock lock(mMutex);
    if (mFinding) EndFind(lock);
    if (mHosting) EndHost(lock);
}
LanConnObject::State LanConnObject::Current() const {
    std::lock_guard lock(mMutex);
    return mState;
}
LanConnObject::Games LanConnObject::Snapshot() const {
    std::lock_guard lock(mMutex);
    return mGames;
}

bool LanConnObject::StartFind(const void* owner,Found found,unsigned gameType) {
    std::lock_guard lock(mMutex);
    if (!owner || mFinding || !mServices.launch) return false;
    mOwner=owner;
    mFound=std::move(found);
    mType=gameType;
    mFinding=true;
    mFind=mServices.launch([this]{return Run(true);});
    mState=State::Finding;
    return true;
}
void LanConnObject::StopFind() {
    std::unique_lock lock(mMutex);
    EndFind(lock);
}
bool LanConnObject::StartHost(const GSMGameData& game,unsigned flags) {
    std::unique_lock lock(mMutex);
    if (!mServices.launch || (mState!=State::Idle && mState!=State::Finding)) return false;
    if (mFinding) EndFind(lock);
    mPort=game.mUnknown44;
    mType=flags;
    mState=State::Hosting;
    return StartListener();
}
bool LanConnObject::StartListener() {
    std::lock_guard lock(mMutex);
    if (mHost || !mServices.launch) return false;
    mHosting=true;
    mHost=mServices.launch([this]{return Run(false);});
    return true;
}

void LanConnObject::ReleaseSocket() {
    if (!mSocket) return;
    auto* event=mSocket->GetEvent();
    if (mServices.watch) mServices.watch(event,false);
    mSocket.reset();
}
void LanConnObject::EndFind(std::unique_lock<std::recursive_mutex>& lock) {
    if (mFinding) {
        mFinding=false;
        auto join=std::exchange(mFind,{});
        lock.unlock();
        if (join) join();
        lock.lock();
    }
    ReleaseSocket();
    if (mState==State::Finding) mState=State::Idle;
}
void LanConnObject::EndHost(std::unique_lock<std::recursive_mutex>& lock) {
    if (mHosting) {
        mHosting=false;
        auto join=std::exchange(mHost,{});
        lock.unlock();
        if (join) join();
        lock.lock();
    }
    ReleaseSocket();
}
void LanConnObject::Close() {
    std::unique_lock lock(mMutex);
    mState=State::Idle;
    if (mFinding) EndFind(lock);
    if (mHosting) EndHost(lock);
}
bool LanConnObject::Acknowledge() const {
    std::lock_guard lock(mMutex);
    return true;
}
bool LanConnObject::Address(const GSMGameData& game,unsigned& ip,unsigned short& port) const {
    std::lock_guard lock(mMutex);
    ip=unsigned(game.mUnknown38);
    port=game.mUnknown44;
    return true;
}

bool LanConnObject::Run(bool finding) {
    std::unique_lock lock(mMutex);
    if (!mServices.open) return false;
    mSocket=mServices.open(finding?0:discoveryPort,*this);
    if (!mSocket) {
        if (!finding) gpg::LOG_Printf("LOBBY: Creating discovery listener failed -- someone else must be hosting a game on this machine.");
        return false;
    }
    if (!finding) gpg::LOG_Printf("LanConnObject: Listening for discovery requests on port %d",int(discoveryPort));
    auto* event=mSocket->GetEvent();
    if (mServices.watch) mServices.watch(event,true);
    lock.unlock();
    lock.lock();
    while (mSocket && (finding?mFinding:mHosting)) {
        if (finding) {
            gpg::LOG_Printf("LanConnObject: Broadcasting discovery request to port %d.",int(discoveryPort));
            mSocket->Send(Packet(CMessage(queryType)),discoveryPort);
        }
        mSocket->Pull();
        lock.unlock();
        if (!mServices.wait || !mServices.wait(finding?1000:100)) return true;
        lock.lock();
    }
    return true;
}

void LanConnObject::OnDatagram(const NetDatagram& data,INetDatagramSocket&,
                               std::uint32_t address,std::uint16_t port) {
    std::lock_guard lock(mMutex);
    if (!data.size()) return;
    auto type=static_cast<unsigned char>(data[0]);
    if (type==queryType) Query(address,port);
    else if (type==replyType) Reply(data,address,port);
    else gpg::LOG_Printf("LanConnObject: Ignoring unknown kind of discovery message (type=%d) from %s:%d",
                         int(type),NET_FormatAddress(address).c_str(),int(port));
}
void LanConnObject::Query(unsigned address,unsigned short port) {
    std::lock_guard lock(mMutex);
    if (mState!=State::Hosting) {
        gpg::LOG_Printf("LanConnObject: Ignoring discovery query because state is not hosting");
        return;
    }
    GSMGameData game;
    if (!mServices.readGame || !mServices.readGame(game)) {
        // The original emits this warning but still sends the initialized record.
        gpg::LOG_Printf("LanConnObject: Ignoring discover queury because we cannot get game data");
    }
    gpg::LOG_Printf("LOBBY: received discovery request from %s:%d",NET_FormatAddress(address).c_str(),int(port));
    CMessage message(replyType);
    CMessageStream stream(message);
    gsm_message::Writer write{stream};
    if (!write(std::uint8_t(12)) || !write(std::uint8_t(2)) || !write(std::uint8_t(mType)) ||
        !write(mPort) || !WriteGSMGameData(stream,game,mServices.mode?mServices.mode():1)) return;
    if (mSocket) mSocket->Send(Packet(message),address,port);
}
void LanConnObject::Reply(const NetDatagram& data,unsigned address,unsigned short port) {
    std::lock_guard lock(mMutex);
    if (mState!=State::Finding) {
        gpg::LOG_Printf("LanConnObject: Ignoring discovery reply because state is not finding");
        return;
    }
    if (data.size()<CMessage::HeaderSize || data.size()>UINT16_MAX) return;
    CMessage message(replyType);
    message.Append(data.begin()+CMessage::HeaderSize,unsigned(data.size())-CMessage::HeaderSize);
    CMessageStream stream(static_cast<const CMessage&>(message));
    gsm_message::Reader read{stream};
    std::uint8_t version,protocol,type;
    std::uint16_t gamePort;
    GSMGameData game;
    if (!read(version) || !read(protocol) || !read(type) || !read(gamePort) ||
        !ReadGSMGameData(stream,game,mServices.mode?mServices.mode():1)) return;
    if (version!=12) {
        gpg::LOG_Printf("LanConnObject: Ignoring different version of discovery reply from %s:%d, got %d but expected %d",
                        NET_FormatAddress(address).c_str(),int(port),int(version),12);
        return;
    }
    if (protocol!=2) {
        gpg::LOG_Printf("LanConnObject: Ignoring discovery reply for different version of lobby protocol from %s:%d; got %d but expected %d",
                        NET_FormatAddress(address).c_str(),int(port),int(protocol),2);
        return;
    }
    if (type!=mType) {
        gpg::LOG_Printf("LOBBY: Ignoring discovery reply game of type %d. Searching for %d.",int(type),int(mType));
        return;
    }
    gpg::LOG_Printf("LanConnObject: Received discovery reply for %s:%d.",NET_FormatAddress(address).c_str(),int(gamePort));
    // The lookup key uses the sending UDP port, independent of the advertised game port.
    const auto key=(std::uint64_t(port)<<32) | address;
    game.mUnknown38=address;
    auto [it,added]=mGames.try_emplace(key);
    it->second.game=game;
    it->second.updated=float(mTimer.ElapsedSeconds());
    if (added && mFound) mFound(game);
}
} // namespace Moho
