#pragma once
#include "../src/moho/NetPacketLog.h"
#include "udplog_fixture.h"

namespace udp {
inline struct LogHostFixture final : Moho::NetPacketLogHost {
    const char* Temp() override { return LogTemp(); }
    int HostName(char* name,int capacity) override { return LogHost(name,capacity); }
    void* Open(const char* path,const char* mode) override { return LogOpen(path,mode); }
    uint32_t Seconds() override { return LogSeconds(); }
    void Write(void* handle,const void* data,unsigned size,unsigned count) override {
        LogWrite(handle,data,size,count);
    }
    void Close(void* handle) override { LogClose(handle); }
    void Log(const char* text) override { Logging(text); }
} logHost;
} // namespace udp
