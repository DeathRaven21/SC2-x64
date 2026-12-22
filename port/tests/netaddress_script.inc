struct Probe : Host,Resolver {
    int startup=0,error=0,result=0;
    uint32_t address=0;
    uint16_t port=0;
    int Startup(uint16_t version) override {
        std::printf("start %x ",unsigned(version));
        return startup;
    }
    int LastError() override { return error; }
    void Log(const char* text) override { std::printf("[%s] ",text); }
    NetSocket Socket(int,int,int) override { std::abort(); }
    int Bind(NetSocket,uint32_t,uint16_t) override { std::abort(); }
    int Nonblocking(NetSocket,bool) override { std::abort(); }
    int Close(NetSocket) override { std::abort(); }
    int EventSelect(NetSocket,void*,int) override { std::abort(); }

    int Resolve(const char* node,const char* service,int family,int type,int protocol,
                uint32_t& a,uint16_t& p) override {
        std::printf("resolve <%s><%s> %d %d %d ",node,service,family,type,protocol);
        a=address;
        p=port;
        return result;
    }
    std::string FormatError(int code) override { return std::to_string(code)+" mock"; }

    void Prepare();
    bool InitProbe();
    const char* ErrorProbe();
    bool Lookup(const char* name,uint16_t fallback,bool tcp,uint32_t& out,uint16_t& port);
};

std::string Format(uint32_t address,bool shifted);
uint32_t Parse(const char* text);
std::string Replace(const char*,unsigned,unsigned,const char*);

void RunAddresses(unsigned n) {
    Probe errors;
    errors.Prepare();
    for (int error=-1;error<=11005;++error) {
        if (error>0 && error<9999) continue;
        errors.error=error;
        std::printf("%d %s\n",error,errors.ErrorProbe());
    }
    const char* names[]={"","a",":","a:",":9","a:b:c","item.test:service",
                         "long-name-of-a-synthetic-machine.invalid",
                         "another-long-synthetic-machine:another-long-service-name",
                         "1.2.3.4:00008","[local]:65535"," : 5 "};
    const char* samples[]={"","...","1","1..2","1.2.3","1.2.3.4","1.2.3.4.5",
                           " -1.65537","7.8.foo.9","0x13.1.2.3","-8.-1.3","..5..6.",
                           ".1234567890...987654321.6","255.255.255.255","  +3.4a.6  "};
    uint32_t seed=0x874569ab;
    for (unsigned i=0;i<n;++i) {
        Probe p;
        p.Prepare();
        seed=seed*1664525u+1013904223u;
        p.address=i<2?(i?~0u:0u):seed;
        p.port=uint16_t(seed>>7);
        p.startup=(i%7==0)?-1:0;
        p.error=(i%5==0)?10035:10092;
        p.result=(i%5<2)?11001:0;
        auto shifted=Format(p.address,true);
        std::printf("%08x %s %s %08x %08x ",p.address,Format(p.address,false).c_str(),
                    shifted.c_str(),Parse(shifted.c_str()),Parse(samples[i%15]));
        const auto& source=names[i%12];
        unsigned pos=(i&1)?unsigned((seed>>11)%(std::string(source).size()+1)):0;
        auto replaced=Replace(source,pos,i%3?i%40:~0u,names[(i/12)%12]);
        std::printf("%u %s ",unsigned(replaced.size()),replaced.c_str());
        uint32_t out=0xabcd1234;
        uint16_t port=0x1357;
        bool ok=p.Lookup(names[i%12],uint16_t(i*257),i%3!=1,out,port);
        std::printf("%d %08x %u ",ok,out,unsigned(port));
        p.startup=0;
        std::printf("retry %d ",p.InitProbe());
        p.startup=-1;
        std::printf("again %d\n",p.InitProbe());
    }
}
