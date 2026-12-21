namespace tcpfixture {
static std::string Frame(unsigned type,unsigned length,unsigned seed) {
    std::string bytes(length+3,0);
    bytes[0]=char(type);
    bytes[1]=char(bytes.size());
    bytes[2]=char(bytes.size()>>8);
    for (unsigned i=0;i<length;++i) bytes[3+i]=char((i+seed)*151u);
    return bytes;
}
static std::string Hello(uint16_t port) {
    auto bytes=Frame(0,2,0);
    bytes[3]=char(port);
    bytes[4]=char(port>>8);
    return bytes;
}
static bool Pending(Session& s,Host& h,uint16_t expected) {
    Word address=0xdeadbeef;
    uint16_t port=0x1234;
    bool pending=s.Pending(address,port);
    if (pending && (address!=h.ip || port!=expected)) std::abort();
    std::printf("pending%d,%08x,%u ",pending,address,port);
    return pending;
}
static void Failures(unsigned serial,Host& h,uint16_t local) {
    static const unsigned step[]={1,2,6,3,4,2,6,7};
    unsigned slot=serial%8;
    h.fail=slot<5 ? step[slot] : 0;
    Session s(h,local);
    if (slot<5) {
        if (s.instance) std::abort();
    } else {
        h.fail=step[slot];
        if (s.Connect(h.ip,h.remote)) std::abort();
        h.acceptError=10054;
        s.Poll();
    }
}

static void Outgoing(unsigned serial,Host& h,uint16_t local) {
    unsigned scenario=serial%12;
    Session s(h,local,scenario==4 || scenario==5);
    s.Basics();
    s.SetEvent(43);
    if (serial&1) { h.fail=7; h.error=10035; }
    Conn c=s.Connect(h.ip,h.remote);
    if (!c) std::abort();
    h.fail=0;
    c.Info();
    s.Arm(c);
    s.SetEvent(31);
    s.SetEvent(0);
    auto& p=h.channel[2];
    p.ready=0;
    s.Poll();
    Pending(s,h,0);
    s.Dispatch();
    if (scenario==0) {
        c.Disconnect();
        s.Dispatch();
        return;
    }
    if (scenario==1 || scenario==2) {
        p.ready=2;
        s.trigger=110;
        s.action=scenario==1 ? 1 : 2;
        s.Poll();
        if (s.received!=1 || !p.closed) std::abort();
        return;
    }
    p.ready=scenario==3 ? 3 : 1;
    s.Poll();
    c.Info();
    s.Dispatch();
    // The small hello is still a private inline pipe write at this point.
    if (s.received || !p.output.empty()) std::abort();

    const auto payload=Frame(33,scenario==6 ? 8115 : 100+serial%290,serial);
    c.Send(payload);
    if (scenario!=6) s.Dispatch();
    c.CloseSend();
    if (scenario==4 || scenario==5) p.sendError=10054;
    else p.sendError=10035;
    if (scenario==5) {
        p.end=0;
        s.Poll();
        c.Info();
    }
    s.Dispatch();
    s.Dispatch();
    if (scenario!=4 && scenario!=5) {
        if (!p.shutdown || p.output!=Hello(local)+payload) std::abort();
    }
    p.input=Frame(42,3,serial)+Frame(204,7,serial)+Frame(71,340+serial%170,serial);
    p.limit=120;
    p.end=scenario==7 ? 10054 : 0;
    if (scenario==8) { s.trigger=42; s.action=1; }
    if (scenario==9) { s.trigger=71; s.action=2; }
    if (scenario==10) { s.trigger=113; s.action=1; }
    if (scenario==11) {
        auto other=s.Accept(h.ip,uint16_t(h.remote+1));
        other.Info();
        s.trigger=113;
        s.action=2;
    }
    h.clock+=113;
    s.Poll();
    if (p.closed) return;
    c.Info();
    c.Disconnect();
    s.Poll();
    if (!p.closed) std::abort();
}

static void Incoming(unsigned serial,Host& h,uint16_t local) {
    unsigned scenario=serial%8;
    Session s(h,local);
    auto& p=h.channel[2];
    uint16_t listener=uint16_t(h.remote^0x52d1);
    auto mismatch=uint16_t(listener^0x2000);
    Conn incoming;
    if (scenario==3 || scenario==4) {
        incoming=s.Accept(h.ip,listener);
        incoming.Info();
        s.Arm(incoming);
        s.SetEvent(7);
    }
    h.accepting=true;
    p.input=Hello(listener);
    s.Poll();
    if (Pending(s,h,listener)) std::abort();
    if (scenario==0) {
        s.DropPartial(h);
        return;
    }
    if (scenario==1 || scenario==2) {
        p.end=scenario==1 ? 10054 : 0;
        s.Poll();
        if (!p.closed || Pending(s,h,listener)) std::abort();
        return;
    }
    p.input+=Frame(71,4450+serial%461,serial)+Frame(203,1,serial);
    p.limit=1140;
    p.end=0;
    s.Poll();
    bool pending=Pending(s,h,listener);
    if (scenario==3 || scenario==4) {
        if (pending || s.received!=3) std::abort();
        incoming.Info();
        return;
    }
    if (!pending) std::abort();
    s.Reject(h.ip^1,listener);
    s.Reject(h.ip,mismatch);
    if (scenario==5) {
        s.Reject(h.ip,listener);
        Pending(s,h,listener);
        s.Poll();
        if (!p.closed || Pending(s,h,listener)) std::abort();
        return;
    }
    if (scenario==6) {
        auto unmatched=s.Accept(h.ip,mismatch);
        unmatched.Info();
        unmatched.Disconnect();
    }
    incoming=s.Accept(h.ip,listener);
    incoming.Info();
    s.Arm(incoming);
    if (Pending(s,h,listener)) std::abort();
    s.Poll();
    if (s.received!=3) std::abort();
    incoming.Info();
    incoming.Disconnect();
    s.Dispatch();
}

static void Fragmented(unsigned serial,Host& h,uint16_t local) {
    Session s(h,local);
    auto c=s.Connect(h.ip,h.remote);
    auto& p=h.channel[2];
    s.Arm(c);
    auto first=Frame(16,4091,serial);
    auto second=Frame(32,3125,serial^1);
    auto split=1+serial%5;
    // First frame ends just past the capacity of the first pipe block.
    // End the poll during the next header or during its first payload bytes.
    p.input=first+second.substr(0,split);
    p.limit=2047;
    s.Poll();
    if (s.received!=2) std::abort();
    c.Info();
    p.input+=second.substr(split);
    p.end=0;
    s.Poll();
    if (s.received!=4) std::abort();
    c.Info();
}

static void Run(int count) {
    for (int i=0;i<count;++i) {
        Host h;
        h.serial=unsigned(i);
        h.ip=unsigned(i)*0x1934a0dfu+1;
        h.remote=uint16_t(i*3001+1);
        auto local=uint16_t(i*3803u+1);
        auto serial=unsigned(i)/4;
        std::printf("%d ",i);
        if (i%4==0) Failures(serial,h,local);
        else if (i%4==1) Outgoing(serial,h,local);
        else if (i%4==2) Incoming(serial,h,local);
        else Fragmented(serial,h,local);
        h.Checked();
        std::putchar('\n');
    }
}
} // namespace tcpfixture
