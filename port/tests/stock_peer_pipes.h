#pragma once
#include "../src/moho/NetTCPConnector.h"
#include "../src/moho/ClientManager.h"
#include "gpg/Time.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace localpeer {
using namespace Moho;

inline void Check(bool ok,const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

// Only the runtime below the TCP connector is substituted. The two inherited
// streams each carry one direction of a single connection. No Winsock entry
// point is called. The endpoint numbers below belong to the fixture alone.
class Pipes final : public NetTCPConnectorHost {
    static constexpr NetSocket listener=1,link=2;
    HANDLE input,output;
    bool listening=false,connected=false;
    int error=0;
    int Block() { error=10035; return -1; }
    void CloseStreams() noexcept {
        if (input) CloseHandle(input);
        if (output) CloseHandle(output);
        input=output=nullptr;
    }
public:
    static constexpr uint32_t address=0x7f000001;
    static constexpr uint16_t port=15460;
    const unsigned seat;
    unsigned sent=0,received=0,fragments=0,shutdowns=0;
    bool Closed() const { return !listening && !connected && !input && !output; }
    Pipes(unsigned side,HANDLE rx,HANDLE tx):input(rx),output(tx),seat(side) {
        Check(seat<2 && input!=output && GetFileType(input)==FILE_TYPE_PIPE &&
              GetFileType(output)==FILE_TYPE_PIPE,"expected two inherited pipes");
    }
    Pipes(const Pipes&)=delete;
    ~Pipes() override { CloseStreams(); }
    int Startup(uint16_t) override { return 0; }
    int LastError() override { return error; }
    void Log(const char* line) override { std::printf("transport %s\n",line); }
    NetSocket Socket(int family,int type,int protocol) override {
        Check(family==2 && type==1 && protocol==6 && !connected,"unexpected transport request");
        if (!listening) { listening=true; return listener; }
        Check(seat==1,"only peer one initiates");
        connected=true;
        return link;
    }
    int Bind(NetSocket s,uint32_t a,uint16_t p) override {
        Check(s==listener && !a && p==port+seat,"wrong local endpoint");
        return 0;
    }
    int Nonblocking(NetSocket,bool on) override { Check(on,"expected nonblocking"); return 0; }
    int Close(NetSocket s) override {
        if (s==listener) listening=false;
        if (s==link) { connected=false; CloseStreams(); }
        return 0;
    }
    int EventSelect(NetSocket,void*,int) override { return 0; }
    int SocketName(NetSocket,uint32_t& a,uint16_t& p) override {
        a=address;
        p=uint16_t(port+seat);
        return 0;
    }
    int PeerName(NetSocket,uint32_t& a,uint16_t& p) override {
        a=address;
        p=uint16_t(port+1-seat);
        return 0;
    }
    NetSocket Accept(NetSocket s,uint32_t& a,uint16_t& p) override {
        if (seat || connected || !input || s!=listener) { Block(); return InvalidSocket; }
        connected=true;
        a=address;
        p=15200;            // The connector resolves the listener using the hello packet.
        return link;
    }
    int Listen(NetSocket s,int) override { Check(s==listener,"invalid listener"); return 0; }
    int Connect(NetSocket s,uint32_t a,uint16_t p) override {
        Check(s==link && seat==1 && a==address && p==port,"invalid peer");
        return Block();
    }
    int SelectConnect(NetSocket s,bool& writable,bool& except) override {
        writable=connected && s==link;
        except=false;
        return writable;
    }
    int SelectRead(NetSocket) override { return 0; }
    int Receive(NetSocket s,char* data,int length) override {
        Check(s==link && length>0,"invalid receive");
        DWORD pending=0,n=0;
        if (!PeekNamedPipe(input,nullptr,0,nullptr,&pending,nullptr)) {
            if (GetLastError()==ERROR_BROKEN_PIPE) return 0;
            throw std::runtime_error("pipe read status");
        }
        if (!pending) return Block();
        // Split frames and their headers at different boundaries on each
        // peer. The connector's actual incremental reader reassembles them.
        DWORD cap=std::min<DWORD>(DWORD(length),1+(received+seat*3u)%37u);
        if (cap<pending) ++fragments;
        Check(ReadFile(input,data,std::min(cap,pending),&n,nullptr) && n,"pipe read");
        received+=n;
        return int(n);
    }
    int Send(NetSocket s,const char* data,int length) override {
        Check(s==link && output && length>0,"invalid send");
        DWORD n=0;
        auto cap=std::min<DWORD>(DWORD(length),1+(sent+seat*7u)%41u);
        Check(WriteFile(output,data,cap,&n,nullptr) && n,"pipe write");
        sent+=n;
        return int(n);
    }
    int Shutdown(NetSocket s,int mode) override {
        Check(s==link && mode==1 && output,"invalid half-close");
        CloseHandle(output);
        output=nullptr;
        ++shutdowns;
        return 0;
    }
    void Signal(void*) override {}
    int64_t Ticks() override { return gpg::time::GetTicks(); }
};
} // namespace localpeer
