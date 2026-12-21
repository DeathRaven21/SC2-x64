namespace udp {
namespace worker {
inline void OnWait(U delay) {
    UDP_CHECK(++waits<30);
    Show('W',delay);
    ticks+=30000+(delay==~0u?0:Q(delay)*1000);
    if (stopping) return;
    if (waits==1 && test%2) {
        logEnabled=false;
        SetLogging();
    }
    if (waits==2 && test%2) {
        logEnabled=true;
        SetLogging();
    }
    ServiceApp();
    if (waits==2+test%4) {
        stopping=true;
        Stop();
    }
}
void Run(U n) {
    _setmode(_fileno(stdout),_O_BINARY);
    floats::Random r{0x4b6d60};
    for (test=0;test<n;++test) {
        Reset();
        bindPort=uint16_t(r.Next());
        waits=resets=sockets=registrations=0;
        stopping=false;
        logCase=0;
        logEnabled=(test&16)!=0;
        bool created=Create();
        UDP_CHECK(created==(Mode()>=4));
        if (created) {
            ++started;
            if (test%7) Contact(remoteAddress,remotePort);
            if (test%5==0) Contact(remoteAddress+1,remotePort+1);
            if (test%8==0) {
                stopping=true;
                Stop();
            } else {
                if (test&1) Add(remoteAddress,remotePort,"\x08nat");
                if (test%3==0) Add(remoteAddress+2,remotePort,Hello(false,epoch,0,19,test));
            }
            RunWorker();
            UDP_CHECK(stopping && waits==resets && pending.size()==position);
            UDP_CHECK(registrations==(ProviderPresent()?(ProviderDies()?1u:2u):0u));
            Dispose();
            AfterInbound();
        }
        UDP_CHECK(sockets==U(Mode()>=2) && opens==closes);
        Show('Z',U(created),waits,resets,sockets,registrations,opens);
        Done();
    }
    std::fprintf(stderr,"started=%u received=%u submitted=%u\n",started,receivedPackets,submitted);
}
} // namespace worker
} // namespace udp
