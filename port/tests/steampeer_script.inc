namespace peers {
static void Pump() {
    Process();
    Expect(inbound.size()==position);
    inbound.clear();
    position=0;
}
static void TestNetwork(U i,Q id) {
    floats::Random rng{0x4ad6f0+i};
    ticks=origin;
    notifications=0;
    canSend=true;
    Begin(i%2,25,25);
    Basic();
    auto p=Connect(id,false);
    Register(p);
    Service(); // initiates connect, sequence 1
    Q alias=id^0x2000000000000000ULL;
    U compression=(i>>1)&1;
    auto response=Hello(true,epoch,compression,0x1234,rng.Next());
    // Test minimum length, truncated payload, unsupported types, wrong
    // protocol and nonce, and a failed read before a pending packet.
    AddPacket(id,std::string(i%15,'\0'));
    AddPacket(id,Wire(241,1));
    AddPacket(id,Wire(2,2));
    AddPacket(id,Wire(3,3));
    AddPacket(id,Wire(4,4)+"!");
    AddPacket(id,Wire(5,5));
    AddPacket(id,Wire(0,1));
    auto invalid=Hello(false,epoch,0,1,rng.Next());
    Put(invalid,15,U(3));
    AddPacket(id,invalid);
    AddPacket(id,Hello(true,epoch,2,5,rng.Next()));
    AddPacket(id,Hello(true,0,0,6,rng.Next()));
    invalid=response;
    invalid[60+i%32]=1;
    AddPacket(id,invalid);
    AddPacket(id,Wire(1,17));
    AddPacket(id,"",false);
    AddPacket(id+4,response);
    Process();
    Expect(inbound.size()==position+1);
    Window(p);
    ticks+=5000+rng.Next()%40000;
    if (i&4) Put(response,15,U(3));
    AddPacket(alias,response);
    AddPacket(alias,response);
    AddPacket(id,Hello(true,epoch+1,0,9,rng.Next()));
    Pump();
    Poll();
    Window(p);
    // Three payload fragments, reordering, duplicates, edge bits of the
    // selective ACK mask and a terminal empty packet.
    auto raw=Frame(0x74,Payload(1200+i%97,rng.Next()))+Frame(0x75,Payload(i%43,rng.Next()));
    auto data=compression ? DeflateStored(raw) : raw;
    auto split=1+rng.Next()%220;
    auto a=Wire(4,10,0,data.substr(0,split));
    auto b=Wire(4,11,1,data.substr(split,410));
    auto c=Wire(4,12,2,data.substr(split+410));
    AddPacket(id,Wire(4,20,65535,"-"));
    AddPacket(id,Wire(4,21,33,"+"));
    AddPacket(id,Wire(4,22,32,"edge"));
    AddPacket(id,Wire(4,23,1,"",0,1));
    AddPacket(id,b);
    AddPacket(id,b);
    if (i&8) AddPacket(id,c);
    Pump();
    Window(p);
    ticks+=50001;
    Service();
    AddPacket(id,a);
    AddPacket(id,a);
    AddPacket(id,c);
    Pump();
    Window(p);
    Poll();
    Inspect(p);
    Send(p,0x51,Payload(3000,rng.Next()));
    Dispatch();
    Service();
    Window(p);
    ticks+=12564;
    AddPacket(id,Wire(5,25,0,"",2,0,1));
    AddPacket(id,Wire(6,26,0,"",1,1,0));
    Pump();
    Window(p);
    for (U loop=0;loop<(i%31 ? 1u : 57u);++loop) {
        ticks+=rng.Next()%50000;
        AddPacket(id,Wire(5,27,0,"",loop%2 ? 1 : 2,1,(i&1) ? 0 : 1));
        Pump();
        if (loop==23 || loop==24 || loop==56) Window(p);
    }
    AddPacket(id,Wire(4,30,3,""));
    AddPacket(id,Wire(4,31,4,"extra"));
    AddPacket(id,Wire(7,32));
    Pump();
    Window(p);
    Poll();
    Inspect(p);
    // Full IDs separate incoming handshakes with identical low halves.
    AddPacket(alias,Hello(false,epoch,compression,42,rng.Next()));
    AddPacket(alias,Hello(false,epoch-1,0,43,rng.Next()));
    AddPacket(alias,Hello(false,epoch+1,3,44,rng.Next()));
    Pump();
    Pending();
    auto q=Connect(alias,true);
    Register(q);
    Window(q);
    Step(q);
    AddPacket(alias,Wire(6,46));
    AddPacket(alias,Wire(7,47));
    Pump();
    Window(q);
    Poll();
    Inspect(q);
    Clear(p);
    Stats(1600);
    End();
    Show('n',notifications,delivered);
}
static void TestWindows(U i,Q id) {
    ticks=origin;
    Begin(0,1,5);
    Basic();
    auto p=Incoming(id);
    Register(p);
    Control ctl{};
    ctl.state=(i%4==0) ? 4 : (i%4==1) ? 2 : 3;
    ctl.sequence=65535;
    ctl.dataSequence=ctl.remoteExpected=65533;
    ctl.expected=65535;
    ctl.receive=ctl.activity=epoch;
    Setup(p,ctl);
    AddPacket(id,Wire(6,11,0,"",0,65533));
    AddPacket(id,Wire(4,13,0,Frame(0x14,"after"),0,65533));
    AddPacket(id,Wire(4,14,31,"future",0,65533));
    AddPacket(id,Wire(4,15,32,"too early",0,65533));
    Pump();
    Window(p);
    AddPacket(id,Wire(4,12,65535,Frame(0x13,"before"),0,65533));
    Pump();
    Window(p);
    Poll();
    Send(p,0x35,Payload(4860,i));
    Dispatch();
    Service();
    Window(p);
    ticks+=1000001;
    Service();
    AddPacket(id,Wire(5,1,0,"",65535,65533,0x80000005));
    Pump();
    Window(p);
    AddPacket(id,Wire(5,2,0,"",0,2));
    Pump();
    Window(p);
    AddPacket(id,Wire(7,3,0,"",0,2));
    Pump();
    Poll();
    Inspect(p);
    // Timeouts retire on a fresh CONNECT, freeing the ID for a new peer.
    auto q=Incoming(id+1);
    ctl.state=4;
    Setup(q,ctl);
    AddPacket(id+1,Hello(false,epoch,0,1,i));
    Pump();
    Window(q);
    Pending();
    auto replacement=Connect(id+1,true);
    Expect(q!=replacement);
    Register(replacement);
    AddPacket(id+1,Wire(5,2));
    AddPacket(id+1,Wire(7,3));
    Pump();
    Window(replacement);
    Poll();
    Inspect(replacement);
    End();
}
static void Diagnostics(U mode,Q id) {
    ticks=origin;
    logMode=mode%5;
    logging=true;
    logWrites=0;
    canSend=true;
    Begin(0,1,5);
    auto p=Connect(id,false);
    Service();
    ticks+=10333;
    AddPacket(id,Hello(true,epoch,0,35,mode));
    AddPacket(id,Wire(4,33,2,Frame(0x13,"delayed")));
    AddPacket(id,Wire(4,34,0,Frame(0x14,"ready")));
    Pump();
    Send(p,0x14,"send log test");
    Dispatch();
    Service();
    if (mode&1) Close(p);
    auto other=Incoming(id+1);
    Control ctl{};
    ctl.state=mode%8;
    ctl.sequence=65535;
    ctl.receive=epoch-11500;
    Setup(other,ctl);
    Dump();
    Show('W',logWrites);
    Expect(logWrites==((logMode==0 || logMode==4) ? 11u : 0u));
    End();
    logging=false;
}
static void NearDeadline(U i,Q id) {
    ticks=origin;
    canSend=true;
    Begin(0,25,25);
    auto p=Incoming(id);
    Control ctl{};
    ctl.state=1+(i&1);
    ctl.sequence=123;
    ctl.send=epoch-1000000+((i*37)%1000);
    Setup(p,ctl);
    U before=packets;
    Service();
    Expect(packets==before+1);
    Inspect(p);
    End();
}
static int Run(int argc,char** argv) {
    _setmode(_fileno(stdout),_O_BINARY);
    floats::Random rng{0x4a9830};
    U count=argc>1 ? U(std::atoi(argv[1])) : 1024;
    ticks=origin;
    Begin(0,1,1);
    for (unsigned mode=0;mode<4;++mode) Error(mode);
    End();
    const U sizes[]{0,1,61,62,512,1021,1024,4093,4100,8192};
    for (U i=0;i<count;++i) {
        wakes=queries=delivered=0;
        ticks=origin;
        address=rng.Next();
        port=uint16_t(rng.Next());
        available=(i&1)==0;
        Q id=Q(rng.Next())<<32|rng.Next();
        Begin(i%3,int(rng.Next()%50),int(rng.Next()%50));
        Basic();
        auto a=Incoming(id);
        auto b=Incoming(id+1);
        Register(a);
        Register(b);
        Pending();
        auto first=Connect(id^0x4000000000000000ULL,true);
        Expect(a==first);
        Pending();
        Reject((id+1)^0x2000000000000000ULL);
        Pending();
        auto c=Connect(id+2,false);
        Register(c);
        if (i&1) Connect(id+2,false);
        Inspect(a);
        Inspect(b);
        Inspect(c);
        Endpoint(a);
        ticks+=rng.Next()%9999;
        Timing(a,epoch+int(rng.Next()%20000)-9999,float(rng.Next()%4096)/8.f,
               int(rng.Next()%9),uint16_t(rng.Next()),i&4);
        ticks=origin+(i&2 ? 12345 : 0);
        auto send=Payload(sizes[i%10],rng.Next());
        Send(a,0x26,send);
        Dispatch();
        Send(a,0x6f,Payload(i%97,rng.Next()));
        if (i%3==0) Dispatch();
        Inspect(a);
        Close(a);
        Close(a);
        Send(a,0x70,send);
        Dispatch();
        Inspect(a);
        Drain(a);
        std::string input=Frame(0x74,Payload(7+i%113,rng.Next()))+
                          Frame(0x6f,Payload(45,rng.Next()))+Frame(0x51,"");
        U cut=rng.Next()%U(input.size()+1);
        Input(c,input.data(),cut,false);
        Poll();
        Inspect(c);
        Input(c,input.data()+cut,U(input.size()-cut),i%3!=0);
        Poll();
        if (i%3==0) Disconnect(c);
        Inspect(c);
        // Run the scheduler against the recording SteamNetworking table.
        auto peer=Incoming(id+3);
        const U mode=i%16;
        Control control{};
        control.state=mode==0 ? 0 : mode<=2 ? mode : mode==13 ? 4 : mode==14 ? 5 : 3;
        control.sequence= i&16 ? 65535 : rng.Next()&65535;
        control.dataSequence=i&64 ? 65534 : rng.Next()&65535;
        control.expected=rng.Next()&65535;
        control.remoteExpected=uint16_t(control.dataSequence-(mode==7 ? 33 : mode==8 ? 32 : 0));
        control.mask=rng.Next();
        control.ack=mode==6 || (i&32) ? 34 : 0;
        control.receive=mode==12 ? epoch-10001000 : epoch;
        control.send=epoch-(i&128 ? 999999 : 1000001);
        control.activity=epoch-(mode==5 ? 2000001 : 6000);
        control.deadline=epoch+(mode==6 ? 0 : 50000);
        for (auto& byte:control.nonces) byte=char(rng.Next());
        Setup(peer,control);
        canSend=mode!=15 && i%47!=1;
        ticks=origin+20000;
        if (mode==3 || mode==4 || (mode>=7 && mode<=10) || mode==15) {
            Send(peer,0x12,Payload(mode==3 ? 1180 : mode==4 ? 1181 : 4100,rng.Next()));
            if (mode!=10) Dispatch();
        }
        if (mode==11) Disconnect(peer);
        if (mode==9) Close(peer);
        if (!(i%47)) FillPool();
        for (U interval:{0u,25000u,20000u,100000u,650000u,1250000u,2000000u}) {
            ticks+=interval;
            Step(peer);
        }
        Inspect(peer);
        Stats(i%37);
        End();
        Show('e',wakes,queries,delivered);
        TestNetwork(i,id);
        if (i%8<4) TestWindows(i,id);
        if (i%8==0) Diagnostics(i/8,id);
        NearDeadline(i,id);
        std::putchar('\n');
    }
    if (count>=256) {
        for (int kind:{0,1,4,5,6,7}) Expect(kinds[kind]>0);
        std::fprintf(stderr,"packets=%u connect=%u answer=%u data=%u ack=%u ping=%u close=%u\n",
                     packets,kinds[0],kinds[1],kinds[4],kinds[5],kinds[6],kinds[7]);
    }
    std::fprintf(stderr,"queued=%u received=%u\n",queued,received);
    return 0;
}
} // namespace peers
