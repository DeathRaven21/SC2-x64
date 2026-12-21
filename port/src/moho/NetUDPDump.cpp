#include "NetUDP.h"
#include "NetPacketDump.h"

namespace Moho {
namespace {
const char* Bool(bool flag) { return flag ? "true" : "false"; }
std::string Hash(gpg::MD5Context& md5) {
    gpg::MD5Digest digest{};
    md5.Final(digest.data());
    return gpg::MD5Context::Hex(digest.data());
}
} // namespace

void CNetUDPConnection::Dump() {
    int64_t now=mOwner.Now();
    auto log=[&](const char* text) { mOwner.mHost.Log(text); };
    auto line=[&](const char* format,auto... args) {
        log(gpg::STR_Printf(format,args...).c_str());
    };
    line("  CNetUDPConnection 0x%08x:",uint32_t(uintptr_t(this)));
    line("    remote addr: %s[%s]:%d",NET_FormatAddress(mAddress).c_str(),
         NET_FormatIPv4(mAddress).c_str(),int(mPort));
    line("    State: %s",NetConnectionStateName(mState).c_str());
    line("    Last Send: %7dusec ago",NetLogDelta(now,mLastSend));
    line("    Last Recv: %7dusec ago",NetLogDelta(now,mLastReceive));
    line("    Last KeepAlive: %7dusec ago",NetLogDelta(now,mLastActivity));
    line("    KeepAlive Freq: %d",mPingInterval);
    line("    Next Serial Number: %d",int(mNextSequence));
    line("    In Response To: %d",int(mAckSequence));
    if (mDeadline) line("    Send By: %7dusec from now",NetLogDelta(mDeadline,now));
    else line("    Send By: NA");
    line("    Backlog: %d bytes",Backlog(now));
    line("    Next Sequence Number: %d",int(mDataSequence));
    line("    Remote Expected Sequence Number: %d",int(mRemoteExpected));
    line("    Expected Sequence Number: %d",int(mExpected));
    line("    Pending Output Data: %d",int(mOutput.Buffered()));
    line("    Flushed Output Data: %d",int(mBuffered));
    line("    Output Shutdown: %s",Bool(mClosed));
    line("    Sent Shutdown: %s",Bool(mSentEnd));
    line("    Unacked Payloads:");
    for (auto& p:mUnacked) DumpNetPacket(*p,"Sent",now,log);
    line("    Ping Time=%f",double(mLatency));
    line("    Early Packets:");
    for (auto& p:mEarly) DumpNetPacket(*p,"Received",now,log);
    line("    Buffered Input Data: %d bytes",int(mInput.Buffered()));
    line("    Received End of Input: %s",Bool(mInputClosed));
    line("    Dispatched End of Input: %s",Bool(mEnd));
    line("    Closed: %s",Bool(mDisconnected));
    line("    Total bytes queued: %llu [%s]",mWritten,Hash(mWriteDigest).c_str());
    line("    Total bytes sent: %llu [%s]",mSentBytes,Hash(mSendDigest).c_str());
    line("    Total bytes received: %llu [%s]",mReceivedBytes,Hash(mReceiveDigest).c_str());
    line("    Total bytes dispatched: %llu [%s]",mRead,Hash(mReadDigest).c_str());
}
void CNetUDPConnector::Dump() {
    std::lock_guard<std::recursive_mutex> guard(mMutex);
    auto line=[&](const char* format,auto... args) {
        mHost.Log(gpg::STR_Printf(format,args...).c_str());
    };
    line("CNetUDPConnector 0x%08x:",uint32_t(uintptr_t(this)));
    line("  local port=%d",int(LocalPort()));
    line("  packet pool size=%d",int(mPool.Size()));
    for (auto& c:mConnections) c.Dump();
}

} // namespace Moho
