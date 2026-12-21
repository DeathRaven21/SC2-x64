#include "NetSteam.h"
#include "NetPacketDump.h"

namespace Moho {
namespace {
using gpg::LOG_Printf;
const char* Bool(bool flag) { return flag ? "true" : "false"; }
std::string Hash(gpg::MD5Context& md5) {
    gpg::MD5Digest digest{};
    md5.Final(digest.data());
    return gpg::MD5Context::Hex(digest.data());
}
} // namespace

void CNetSteamConnection::Dump() {
    int64_t now=mOwner.Now();
    LOG_Printf("  CNetSteamConnection 0x%08x:",uint32_t(uintptr_t(this)));
    LOG_Printf("    remote id: %d",int32_t(mId));
    LOG_Printf("    State: %s",NetConnectionStateName(mState).c_str());
    LOG_Printf("    Last Send: %7dusec ago",NetLogDelta(now,mLastSend));
    LOG_Printf("    Last Recv: %7dusec ago",NetLogDelta(now,mLastReceive));
    LOG_Printf("    Last KeepAlive: %7dusec ago",NetLogDelta(now,mLastActivity));
    LOG_Printf("    KeepAlive Freq: %d",mPingInterval);
    LOG_Printf("    Next Serial Number: %d",int(mNextSequence));
    LOG_Printf("    In Response To: %d",int(mAckSequence));
    if (mDeadline) LOG_Printf("    Send By: %7dusec from now",NetLogDelta(mDeadline,now));
    else LOG_Printf("    Send By: NA");
    LOG_Printf("    Backlog: %d bytes",Backlog(now));
    LOG_Printf("    Next Sequence Number: %d",int(mDataSequence));
    LOG_Printf("    Remote Expected Sequence Number: %d",int(mRemoteExpected));
    LOG_Printf("    Expected Sequence Number: %d",int(mExpected));
    LOG_Printf("    Pending Output Data: %d",int(mOutput.Buffered()));
    LOG_Printf("    Flushed Output Data: %d",int(mBuffered));
    LOG_Printf("    Output Shutdown: %s",Bool(mClosed));
    LOG_Printf("    Sent Shutdown: %s",Bool(mSentEnd));
    LOG_Printf("    Unacked Payloads:");
    for (auto& p:mUnacked) DumpNetPacket(*p,"Sent",now);
    LOG_Printf("    Ping Time=%f",double(mLatency));
    LOG_Printf("    Early Packets:");
    for (auto& p:mEarly) DumpNetPacket(*p,"Received",now);
    LOG_Printf("    Buffered Input Data: %d bytes",int(mInput.Buffered()));
    LOG_Printf("    Received End of Input: %s",Bool(mInputClosed));
    LOG_Printf("    Dispatched End of Input: %s",Bool(mEnd));
    LOG_Printf("    Closed: %s",Bool(mDisconnected));
    LOG_Printf("    Total bytes queued: %llu [%s]",mWritten,Hash(mWriteDigest).c_str());
    LOG_Printf("    Total bytes sent: %llu [%s]",mSentBytes,Hash(mSendDigest).c_str());
    LOG_Printf("    Total bytes received: %llu [%s]",mReceivedBytes,Hash(mReceiveDigest).c_str());
    LOG_Printf("    Total bytes dispatched: %llu [%s]",mRead,Hash(mReadDigest).c_str());
}
void CNetSteamConnector::Dump() {
    std::lock_guard<std::recursive_mutex> guard(mMutex);
    LOG_Printf("CNetSteamConnector 0x%08x:",uint32_t(uintptr_t(this)));
    LOG_Printf("  local port=%d",int(LocalPort()));
    LOG_Printf("  packet pool size=%d",int(mPool.Size()));
    for (auto& c:mConnections) c.Dump();
}

} // namespace Moho
