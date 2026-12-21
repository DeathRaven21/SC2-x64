#pragma once
#include "NetConnector.h"
#include "gpg/Str.h"

namespace Moho {

// All external effects of the optional .pktlog writer. The host outlives
// the connector. Leaving it null disables all logging calls.
struct NetPacketLogHost {
    virtual ~NetPacketLogHost() = default;
    virtual const char* Temp() = 0;
    virtual int HostName(char*,int capacity) = 0;
    virtual void* Open(const char* path,const char* mode) = 0;
    virtual uint32_t Seconds() = 0;
    virtual void Write(void* handle,const void* data,unsigned size,unsigned count) = 0;
    virtual void Close(void* handle) = 0;
    virtual void Log(const char* message) = 0;
};

class NetPacketLog {
public:
    explicit NetPacketLog(NetPacketLogHost* host=nullptr) : mHost(host) {}
    ~NetPacketLog() { Close(); }
    NetPacketLog(const NetPacketLog&) = delete;
    NetPacketLog& operator=(const NetPacketLog&) = delete;

    bool Enabled() const { return mHost!=nullptr; }
    void Close() {
        if (mHandle) {
            mHost->Close(mHandle);
            mHandle=nullptr;
        }
    }

    // 0x4b8510 (UDP), 0x4add70 (Steam, low 32 bits of ID with port 0).
    void Write(const INetConnector& connector,bool incoming,int64_t timestamp,
               uint32_t address,uint16_t port,const char* data,unsigned count) {
        if (!mHost) return;
        if (!mHandle) {
            const char* temp=mHost->Temp();
            if (!temp) {
                Disable("NET: Can't find a place for the packet log -- %TEMP% not set!");
                return;
            }
            char name[256]{};
            if (mHost->HostName(name,sizeof(name))==-1) {
                Disable("NET: Can't figure out a name for the packet log -- gethostname failed.");
                return;
            }
            name[sizeof(name)-1]=0;
            const auto path=gpg::STR_Printf("%s\\%s-%d.pktlog",temp,name,int(connector.LocalPort()));
            mHandle=mHost->Open(path.c_str(),"ab");
            if (!mHandle) {
                Disable(gpg::STR_Printf("NET: can't open packet log \"%s\" for writing.",path.c_str()).c_str());
                return;
            }
            mHost->Log(gpg::STR_Printf("NET: Packet log \"%s\" opened.",path.c_str()).c_str());
            const Record origin{timestamp,mHost->Seconds(),0,0};
            mHost->Write(mHandle,&origin,sizeof(origin),1);
        }
        const Record packet{timestamp,address,uint16_t(count|(incoming?0x8000:0)),port};
        mHost->Write(mHandle,&packet,sizeof(packet),1);
        mHost->Write(mHandle,data,1,count);
    }

private:
    struct Record {
        int64_t timestamp;
        uint32_t address;
        uint16_t length,port;
    };
    static_assert(sizeof(Record)==16);
    void Disable(const char* message) {
        auto* host=mHost;
        mHost=nullptr;
        host->Log(message);
    }
    NetPacketLogHost* mHost;
    void* mHandle=nullptr;
};

} // namespace Moho
