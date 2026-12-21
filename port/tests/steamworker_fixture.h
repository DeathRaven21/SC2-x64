#pragma once
#include "float_fixture.h"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <string>
#include <vector>

namespace worker {
using U=uint32_t;
using Q=uint64_t;
static constexpr Q epoch=13370000000000000ULL;
static constexpr Q start=100023456789ULL;
static constexpr U signalId=0x34210,appEvent=0x38129;
static Q ticks,peer;
static U test,waits,pumps,posts,requests,registered,removed,wakes,notices;
static bool stopping;
static std::string response;
static uint64_t sent;
static void Verify(bool ok,int line) {
    if (ok) return;
    std::fprintf(stderr,"worker test %u line %d\n",test,line);
    std::abort();
}
#define VerifyWorker(x) ::worker::Verify(!!(x),__LINE__)
template<class... T> static void Out(char label,T... v) {
    std::putchar(label);
    (floats::Print(v),...);
}
static void Registered(U type,U bytes) {
    VerifyWorker(type==1202+registered && bytes==8+registered);
    ++registered;
    Out('R',type,bytes);
}
static void Removed(U type) {
    VerifyWorker(type==1203-removed);
    ++removed;
    Out('U',type);
}
static void Accepted(Q id) {
    ++requests;
    Out('A',id);
}
static void Posted() {
    ++posts;
    std::putchar('F');
}
static void Priority(const char* name,int priority) {
    VerifyWorker(std::strcmp(name,"CNetSteamConnector for port 0")==0 && priority==2);
    Out('T',priority);
}
static bool Transmit(Q id,const char* bytes,U n) {
    VerifyWorker(n>=15 && n<=1198);
    Out('S',id,n);
    std::fwrite(bytes,1,n,stdout);
    ++sent;
    if ((test&2) && bytes[0]==0 && id==peer) {
        response.assign(92,0);
        response[0]=1;
        response[5]=0x25;
        response[7]=bytes[5];
        response[8]=bytes[6];
        response[13]=77;
        response[15]=14;
        std::memcpy(response.data()+19,&epoch,8);
        std::memcpy(response.data()+60,bytes+28,32);
    }
    return true;
}
static bool Available(U& n) { n=U(response.size()); return n!=0; }
static bool GetPacket(Q& id,char* dest,U cap,U& size) {
    VerifyWorker(!response.empty() && cap==1198);
    size=U(response.size());
    id=peer;
    std::memcpy(dest,response.data(),size);
    response.clear();
    return true;
}
static void OnWait(unsigned);
static void OnCallbacks();
} // namespace worker
