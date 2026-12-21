#pragma once
#include "tcp_fixture.h"
#include <array>

namespace tcpfixture {
using Word=uint32_t;

inline Word Digest(const char* p,unsigned n) {
    Word hash=2166136261;
    while (n--) hash=(hash^uint8_t(*p++))*16777619u;
    return hash;
}

struct Channel {
    std::string input,output;
    unsigned cursor=0,limit=2048;
    int end=10035;
    unsigned sends=0;
    int ready=1,sendError=0;
    bool closed=false,shutdown=false,quietClose=false;
};

struct Host : Probe {
    std::array<Channel,12> channel{};
    bool accepting=false;
    int acceptError=10035;
    int64_t clock=INT64_C(0x400002000);
    int64_t Ticks() override { return clock+=128; }

    NetSocket Accept(NetSocket s,Word& a,uint16_t& p) override {
        if (accepting) {
            accepting=false;
            return Probe::Accept(s,a,p);
        }
        std::printf("accept%u!%d ",Id(s),acceptError);
        error=acceptError;
        return InvalidSocket;
    }
    int SelectConnect(NetSocket s,bool& writable,bool& except) override {
        int test=channel.at(Id(s)).ready;
        writable=test&1;
        except=test&2;
        std::printf("select%u,%d ",Id(s),test);
        return test;
    }
    int Receive(NetSocket s,char* p,int len) override {
        if (len!=2048) std::abort();
        auto& c=channel.at(Id(s));
        if (c.closed) std::abort();
        unsigned n=std::min(c.limit,unsigned(c.input.size()-c.cursor));
        if (n) {
            std::memcpy(p,c.input.data()+c.cursor,n);
            c.cursor+=n;
            std::printf("read%u,%u ",Id(s),n);
            return int(n);
        }
        std::printf("end%u,%d ",Id(s),c.end);
        error=c.end;
        return c.end ? -1 : 0;
    }
    int Send(NetSocket s,const char* p,int len) override {
        auto& c=channel.at(Id(s));
        if (c.shutdown || c.closed || len<=0 || len>2048 || ++c.sends>128) std::abort();
        std::printf("send%u,%d,%08x ",Id(s),len,Digest(p,unsigned(len)));
        if (c.sendError) {
            error=c.sendError;
            c.sendError=0;
#if defined(_WIN64)
            // Also exercise zero progress on the native runner. It must
            // preserve the same bytes as a temporary would-block result.
            if (error==10035 && (serial&4)) return 0;
#endif
            return -1;
        }
        int accepted=std::min(len,193+int((c.sends*637)%1559));
        c.output.append(p,accepted);
        return accepted;
    }
    int Shutdown(NetSocket s,int how) override {
        auto& c=channel.at(Id(s));
        if (how!=1 || c.closed || c.shutdown) std::abort();
        c.shutdown=true;
        return Probe::Shutdown(s,how);
    }
    int Close(NetSocket s) override {
        auto& c=channel.at(Id(s));
        if (c.closed) std::abort();
        c.closed=true;
        return c.quietClose ? 0 : Probe::Close(s);
    }
    void Checked() {
        for (unsigned i=1;i<next;++i) if (!channel.at(i).closed) std::abort();
    }
};

struct Observer {
    unsigned trigger=256,action=0,received=0;
    unsigned Note(const char* bytes,unsigned size) {
        if (size<3 || size!=(unsigned(uint8_t(bytes[1]))+256u*uint8_t(bytes[2]))) std::abort();
        auto type=unsigned(uint8_t(*bytes));
        std::printf("message%u,%u,%08x ",type,size,Digest(bytes,size));
        ++received;
        return type==trigger ? action : 0;
    }
};

inline void Report(unsigned socket,unsigned state,Word ip,uint16_t port,const char* endpoint,
                   float latency,float age,uint64_t id) {
    std::printf("c%u,%u,%08x,%u,%s,%.7g,%.7g,%llu ",socket,state,ip,port,endpoint,
                double(latency),double(age),static_cast<unsigned long long>(id));
}
} // namespace tcpfixture
