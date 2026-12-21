#include <fcntl.h>
#include <io.h>

namespace udp {
void Run(unsigned n) {
    _setmode(_fileno(stdout),_O_BINARY);
    floats::Random rng{0x7923fcd1};
    for (U i=0;i<n;++i) {
        const U ip=rng.Next();
        const uint16_t port=uint16_t(rng.Next());
        Begin(2+(i%9==1),int(i%3),int(i%71)-10,int(i%43)-5);
        Basic();
        auto pending=Incoming(ip,port);
        auto other=Incoming(ip,uint16_t(port+1));
        Pending();
        Reject(ip,uint16_t(port+1));
        Inspect(other);
        Pending();
        Peer active=Connect(ip,port,i&1);
        UDP_CHECK(active==pending);
        Pending();
        Inspect(active);
        Register(active);
        ticks+=i*83145;
        Timing(active,i%9==0?0:epoch+rng.Next()%2300000,
               float(rng.Next()%900)/4.0f,int(i%6),uint16_t(rng.Next()));
        auto payload=Payload(rng.Next()%5000,i);
        Send(active,i&255,payload);
        Send(active,4,"extra");
        Dispatch();
        Inspect(active);
        Drain(active);
        auto input=Frame(0x6f,"header")+Frame(0x74,payload)+Frame(0x05,"");
        const U first=rng.Next()%U(input.size());
        Input(active,input.data(),first,false);
        Poll();
        Inspect(active);
        Peer second=Connect(ip,port);
        UDP_CHECK(second && second!=active);
        Register(second);
        Input(active,input.data()+first,U(input.size())-first,true);
        Input(second,input.data(),U(input.size()),true);
        Poll();
        Poll();
        Inspect(active);
        Inspect(second);
        Send(second,9,"content");
        Close(second);
        Close(second);
        Disconnect(active);
        Dispatch();
        Drain(second);
        Inspect(second);
        Nat(i&1);
        if (!(i%7)) Queue(Payload(i%3==0?1205:7,i+10),i%2==0?2:12);
        Stats(int(i%100)-2);
        Decoder();
        Finish();
    }
}
} // namespace udp
