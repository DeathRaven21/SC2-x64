#include <array>
#include <memory>
#include <vector>

namespace messages {
static unsigned seed=0xf39e7a20;
static unsigned Next() { seed=1664525u*seed+1013904223u; return seed; }
static std::string Bytes(unsigned n) {
    std::string data(n,0);
    for (auto& c:data) c=char(Next()>>24);
    return data;
}
static unsigned Hash(const char* data,unsigned length) {
    unsigned hash=2166136261u;
    for (unsigned i=0;i<length;++i) hash=(hash^uint8_t(data[i]))*16777619u;
    return hash;
}
static void Print(const Message& message) {
    std::printf(" [%u:%u:%u:%u:%x]",unsigned(message.Type()),message.PayloadSize(),
        message.Size(),message.Capacity(),Hash(message.Data(),message.Size()));
}
static void Streams(unsigned i) {
    static constexpr unsigned sizes[]={0,1,2,3,7,15,60,61,62,63,64,65,126,127,128,253,256,511,997};
    unsigned length=sizes[i%19];
    Message msg(uint8_t(Next()>>24),length);
    auto initial=Bytes(length);
    if (length) std::memcpy(msg.Payload(),initial.data(),length);
    if (i%8==3) msg.SetType(uint8_t(i));
    if (i%7==2) msg.Resize(Next()%130);
    if (i%5==1) msg.Reset(uint8_t(Next()>>24),i%90);
    if (i%3==1) {
        auto add=Bytes(i%68);
        msg.Append(add.data(),unsigned(add.size()));
    }
    Print(msg);
    View view(msg,false);
    char buffer[96]{};
    auto got=view.Read(buffer,i%96);
    std::printf(" R%u:%x",got,Hash(buffer,got));
    auto write=Bytes((Next()>>8)%175);
    if (!view.Write(write.data(),unsigned(write.size()))) std::abort();
    auto extra=Bytes((Next()>>8)%330);
    if (!view.Write(extra.data(),unsigned(extra.size()))) std::abort();
    std::printf(":%u:%u:%d",view.ReadAt(),view.Written(),int(view.End()));
    view.Rewind();
    if (view.Written() || view.ReadAt()) std::abort();
    unsigned total=0;
    while (!view.End()) {
        auto n=view.Read(buffer,sizeof(buffer));
        if (!n || std::memcmp(msg.Payload()+total,buffer,n)) std::abort();
        total+=n;
    }
    if (total!=msg.PayloadSize() || view.Read(buffer,1)) std::abort();
    Print(msg);
    View readOnly(msg,true);
    if (readOnly.Write("test",4) || readOnly.Write("",0)) std::abort();
    auto n=readOnly.Read(buffer,sizeof(buffer));
    if (n!=std::min(total,unsigned(sizeof(buffer))) || std::memcmp(buffer,msg.Payload(),n)) std::abort();
    Message copy(99,i%2 ? 0 : msg.Size()+2);
    View target(copy,false);
    target.WriteMessage(msg);
    if (target.Written()!=msg.Size() || std::memcmp(copy.Payload(),msg.Data(),msg.Size())) std::abort();
    Print(copy);
}
static void Read(unsigned i) {
    const unsigned size=i%71==0 ? 65532 : i%7==0 ? 0 : (Next()>>16)%765;
    Message initial(uint8_t(i),size);
    auto data=Bytes(size);
    if (size) std::memcpy(initial.Payload(),data.data(),size);
    std::string wire(initial.Data(),initial.Size());
    bool invalid=i%11==4;
    if (invalid) { wire[1]=char(i%3); wire[2]=0; }
    unsigned limit=i%13==3 ? i%3 : i%13==6 ? unsigned(wire.size()-1) : unsigned(wire.size());
    Input source(wire);
    source.Offer(limit);
    Message parsed(251,27);
    bool ok=parsed.Read(source);
    if (ok!=(limit==wire.size() && !invalid)) std::abort();
    std::printf(" B%d:%u:%u",int(ok),source.Offset(),source.Blocking());
    Print(parsed);
    Input chunks(wire);
    Reader reader;
    bool done=false;
    unsigned steps=0,trace=0;
    while (chunks.Offset()<limit && !done && !(invalid && reader.Received()>=3)) {
        unsigned count=std::min(limit-chunks.Offset(),steps<3 ? (steps+i)%3+1 : (Next()>>24)+1);
        chunks.Offer(count);
        done=reader.ReadNonBlocking(chunks);
        trace=trace*31+reader.Received()+unsigned(done);
        ++steps;
    }
    if (done!=ok || reader.Received()!=chunks.Offset()) std::abort();
    if (done && (!reader.ReadNonBlocking(chunks) || reader.Size()!=wire.size() ||
                 std::memcmp(reader.Data(),wire.data(),wire.size()))) std::abort();
    std::printf(" N%d:%u:%u:%u:%x:%u",int(done),steps,chunks.NonBlocking(),reader.Received(),trace,reader.Capacity());
    reader.Clear();
    if (reader.Received() || reader.Size() || reader.Capacity()!=64) std::abort();
    Input full(wire);
    full.Offer(unsigned(wire.size()));
    if (reader.ReadNonBlocking(full)==invalid) std::abort();
}
static void Routing(unsigned i) {
    std::array<std::unique_ptr<Receiver>,3> receivers;
    for (unsigned id=0;id<3;++id) receivers[id]=std::make_unique<Receiver>(id+1);
    Dispatcher first;
    first.Add(0,256,*receivers[0]);
    first.Add(49,195,*receivers[1]);
    first.Add(100,205,*receivers[2]);
    first.Add(140,156,*receivers[1]);
    unsigned trace=0;
    auto check=[&](Dispatcher& dispatch) {
        for (unsigned tag=0;tag<256;tag+=5) {
            Message message(uint8_t(tag),1);
            bool sent=dispatch.Dispatch(message);
            trace=trace*131+uint8_t(message.Payload()[0])+unsigned(sent)*11;
        }
    };
    check(first);
    {
        Connection second;
        second.Add(3,85,*receivers[1]);
        second.Add(43,183,*receivers[0]);
        second.Add(113,159,*receivers[2]);
        second.Add(52,52,*receivers[1]);
        first.Remove(49,195,*receivers[1]);
        check(first);
        receivers[i%3].reset();
        check(first);
        check(second);
    }
    check(first);
    for (auto& receiver:receivers) receiver.reset();
    check(first);
    std::printf(" D%x",trace);
}
static int Run(int count) {
    for (int i=0;i<count;++i) {
        Streams(i);
        Read(i);
        if (i<12 || i%127==0) Routing(i);
        std::puts("");
    }
    return 0;
}
} // namespace messages
