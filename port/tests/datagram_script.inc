uint32_t Hash(const char* p,int n) {
    uint32_t hash=2166136261u;
    for (int i=0;i<n;++i) hash=(hash^uint8_t(p[i]))*16777619u;
    return hash;
}

struct Fixture : Transport {
    unsigned test=0;
    unsigned step=0;
    unsigned received=0;
    unsigned batch=0;
    unsigned errors=0;
    unsigned created=0;
    unsigned closed=0;
    unsigned destroyed=0;

    static NetSocket Key() { return NetSocket(sizeof(NetSocket)==8?0x1000c001b00bULL:0xc001b00b); }
    static void* Event() { return reinterpret_cast<void*>(Key()+1); }
    static void Check(NetSocket s) { if (s!=Key()) std::abort(); }

    int Startup(uint16_t version) override {
        std::printf("start %x ",unsigned(version));
        return step==0?1:0;
    }
    int LastError() override {
        ++errors;
        return (test&1)?10035:10054;
    }
    void Log(const char* text) override { std::printf("[%s] ",text); }
    NetSocket Socket(int family,int type,int protocol) override {
        std::printf("open %d %d %d ",family,type,protocol);
        return step==1?InvalidSocket:Key();
    }
    int Broadcast(NetSocket s,bool enabled) override {
        Check(s);
        std::printf("broadcast %d ",enabled);
        return step==2?-1:0;
    }
    int Nonblocking(NetSocket s,bool enabled) override {
        Check(s);
        std::printf("nonblocking %d ",enabled);
        return step==3?-1:0;
    }
    int Bind(NetSocket s,uint32_t a,uint16_t p) override {
        Check(s);
        std::printf("bind %08x %u ",a,unsigned(p));
        return step==4?-1:0;
    }
    int Close(NetSocket s) override {
        Check(s);
        ++closed;
        std::printf("close ");
        return -1;
    }
    void* CreateSocketEvent() override {
        ++created;
        std::printf("create ");
        return step==5 || (step==6 && created==1)?nullptr:Event();
    }
    int EventSelect(NetSocket s,void* event,int flags) override {
        Check(s);
        if (event && event!=Event()) std::abort();
        std::printf("select %d %d ",event!=nullptr,flags);
        return step==7?-1:0;
    }
    bool ResetSocketEvent(void* event) override {
        if (event!=Event()) std::abort();
        std::printf("reset ");
        return false;
    }
    bool CloseSocketEvent(void* event) override {
        if (event!=Event()) std::abort();
        ++destroyed;
        std::printf("destroy ");
        return false;
    }
    int SendTo(NetSocket s,const char* data,int n,uint32_t a,uint16_t p) override {
        Check(s);
        std::printf("send %08x %u %d %08x ",a,unsigned(p),n,Hash(data,n));
        switch (test%5) {
        case 0: return -1;
        case 1: return 0;
        case 2: return n/2;
        case 3: return n+1;
        default: return n;
        }
    }
    int ReceiveFrom(NetSocket s,char* data,int capacity,uint32_t& a,uint16_t& p) override {
        Check(s);
        if (capacity!=2048 || a || p) std::abort();
        if (received==batch) return -1;
        static const unsigned sizes[]={0,1,63,64,65,512,2047,2048};
        unsigned n=sizes[(test+received)%8];
        a=0xdead0102u+received;
        p=uint16_t(65535-received);
        for (unsigned i=0;i<n;++i) data[i]=char(i*7+received+test);
        ++received;
        return int(n);
    }
    void OnReceive(const char* data,unsigned size,unsigned capacity,uint32_t a,uint16_t p) {
        std::printf("in %08x %u %u %u %08x ",a,unsigned(p),size,capacity,Hash(data,int(size)));
    }
    void Run(uint16_t port,const char* bytes,unsigned n);
};

void RunTests(unsigned count) {
    const unsigned sizes[]={0,1,63,64,65,512,2047,2048};
    for (unsigned i=0;i<count;++i) {
        Fixture f;
        f.test=i;
        f.step=i%13;
        f.batch=(i/2)%9;
        char data[2048];
        unsigned n=sizes[i%8];
        for (unsigned j=0;j<n;++j) data[j]=char(i+3*j);
        std::printf("%u ",i);
        f.Run(uint16_t(i*877),data,n);
        std::printf("last=%u close=%u destroy=%u\n",f.errors,f.closed,f.destroyed);
    }
}
