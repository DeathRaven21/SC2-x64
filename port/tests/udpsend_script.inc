#include <fcntl.h>
#include <io.h>

namespace udp {
void Run(U n) {
    _setmode(_fileno(stdout),_O_BINARY);
    floats::Random r{0x4b5c00};
    for (U i=0;i<n;++i) {
        const U mode=i%24;
        const bool framed=(i/24)%2!=0 && mode!=16;
        logCase=i/24;
        Begin(framed?3:2,(i/48)%2,int(r.Next()%51),int(r.Next()%51),i&8,i%4==2);
        const U ip=r.Next();
        auto p=Incoming(ip,uint16_t(r.Next()));
        Register(p);
        Control c{};
        c.state=mode<=2?mode:mode==12?4:mode==13?5:mode==14?6:3;
        c.send=epoch-(i&32?1000001:999999);
        c.receive=epoch-(mode==11?10000001:0);
        c.activity=epoch-(mode==5?2000000:14000);
        c.deadline=epoch+(mode==6?0:50000);
        c.ack=mode==6 || i%7==0?34:0;
        c.sequence=i&64?65535:r.Next()&65535;
        c.dataSequence=i&128?65534:r.Next()&65535;
        c.expected=r.Next()&65535;
        c.remoteExpected=uint16_t(c.dataSequence-(mode==7?33:mode==8?32:0));
        c.mask=r.Next();
        for (char& b:c.nonces) b=char(r.Next());
        Setup(p,c);
        if ((i/24)%3==1) FillPool();
        if (mode==3 || mode==4 || mode==7 || mode==8 || mode>=15) {
            U size=mode==3?1181:mode==4?1182:mode==15?1183:mode==18?2367:4901;
            Send(p,0x74,Payload(size,r.Next()));
            if (mode!=15 && mode!=19) Dispatch();
        }
        if (mode==16) sendResult=-1;
        if (mode==17) sendResult=1;
        if (mode==9 || mode==20) Close(p);
        if (mode==10 || mode==21 || (mode<3 && i%5==0)) Disconnect(p);
        ticks=origin+((i&16)?1:0);
        for (U interval:{0u,1u,24999u,25001u,50000u,100000u,800000u,1000001u,2100000u}) {
            ticks+=interval;
            Step(p);
        }
        Inspect(p);
        Stats(9950);
        End();
        UDP_CHECK(opens==closes);

        Begin(framed?3:2,0,25,25,false,i%8==0);
        Service();
        Queue(Payload(i%4?4:19,i),i%8?2:25);
        sendResult=i%3?-1:0;
        Service();
        sendResult=0;
        p=Incoming(ip,4501);
        Control active{};
        Setup(p,active);
        Send(p,0x51,Payload(4101,i));
        Dispatch();
        Service();
        ticks+=670000;
        Service();
        Step(p);
        Stats(800);
        End();
        UDP_CHECK(opens==closes);
    }
    if (n>=256) for (U kind:{0u,1u,4u,5u,6u,7u}) UDP_CHECK(counts[kind]);
    std::fprintf(stderr,"submissions=%u connect=%u answer=%u data=%u ack=%u ping=%u disconnect=%u\n",
                 submitted,counts[0],counts[1],counts[4],counts[5],counts[6],counts[7]);
}
} // namespace udp
