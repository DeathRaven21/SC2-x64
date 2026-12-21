namespace tcpfixture {
struct StreamHost final : Probe {
    unsigned polls=0,reads=0,writes=0,offset=0;
    int SelectRead(NetSocket s) override {
        auto n=(serial+polls++)%5;
        int result=n==0 ? -1 : n==1 ? 0 : 1;
        std::printf("select%u,%d ",Id(s),result);
        return result;
    }
    int Receive(NetSocket s,char* dest,int length) override {
        static constexpr int sizes[]={512,1023,0,2047,2048,4096,-1,33,2048,6000};
        int n=std::min(length,sizes[(serial+reads++)%10]);
        std::printf("read%u,%d,%d ",Id(s),length,n);
        for (int i=0;i<n;++i) dest[i]=char((serial+offset++)*37);
        return n;
    }
    int Send(NetSocket s,const char* data,int length) override {
        auto code=(serial+writes++)%5;
        int n=code==0 ? -1 : code==1 ? length/2 : length;
        std::printf("write%u,%d,%d ",Id(s),length,n);
        Bytes(data,length);
        return n;
    }
};

template<class Stream>
void Exercise(Stream& stream,unsigned n) {
    static constexpr unsigned sizes[]={0,1,2047,2048,2049,4096,4211,17};
    auto local=stream.LocalPort();
    auto ip=stream.PeerAddress();
    auto remote=stream.PeerPort();
    std::printf("%u,%08x,%u ",local,ip,remote);
    auto read=[&](bool block,unsigned size) {
        std::vector<char> data(size+2,char(0xa5));
        unsigned count=block ? stream.VirtRead(data.data()+1,size)
                             : stream.VirtReadNonBlocking(data.data()+1,size);
        bool end=stream.AtEnd();
        std::printf("R%u,%d ",count,end);
        Bytes(data.data(),int(data.size()));
    };
    auto write=[&](unsigned size) {
        std::vector<char> data(size+1);
        for (unsigned i=0;i<size;++i) data[i]=char((i+n)*71);
        bool result=stream.VirtWrite(data.data(),size);
        std::printf("W%d ",result);
    };
    read(n&1,sizes[n%8]);
    read(!(n&2),sizes[(n+3)%8]);
    read(false,17);
    write(sizes[(n+1)%8]);
    write(sizes[(n+5)%8]);
    if (n%3==0) {
        bool flush=stream.VirtFlush();
        std::printf("F%d ",flush);
    }
    stream.VirtClose(n%4);
    write(37);
    read(false,7);
    if (n%5==1) {
        stream.VirtClose(3);
        stream.VirtClose(3);
        if (stream.VirtFlush() || stream.VirtWrite("x",1)) std::abort();
    }
}

template<class Session>
int Run(unsigned count) {
    for (unsigned i=0;i<count;++i) {
        StreamHost host;
        host.serial=i;
        host.fail=i%17;
        host.ip=0xf0010203u+i;
        host.remote=uint16_t(60000+i*31);
        {
            Session session(host,uint16_t(i*1139u),i*719u);
            if (host.fail>=1 && host.fail<=5) {
                host.fail=0;
                session.Retry();
            }
            if (i%2) session.Close();
            host.fail=i%8;
            session.Connect();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace tcpfixture
