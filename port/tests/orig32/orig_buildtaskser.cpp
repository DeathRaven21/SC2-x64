#include "build_helpers.h"
#include "../buildhelperser_fixture.h"

namespace buildhelperser {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Reader;
using bvser32::Writer;
using bvser32::Lookup;
using cmdlist32::Bind;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static U types[4],channelType,entityType,bpType[25];
constexpr U construction[]{0x6c5fd0,0x6c60e0,0x6c61f0,0x6c6300};
constexpr U reads[]{0x6c90a0,0x6c9570,0x6c9730,0x6c9a00};
constexpr U writes[]{0x6c92e0,0x6c9640,0x6c9880,0x6c9b30};
constexpr U reads2[]{0x6c76e0,0x6c7980,0x6c7a60,0x6c7ae0};
constexpr U helpers[]{0x3c,0x34,0x3c,0x38};
constexpr U descriptors[]{0x15478c0,0x15478e8,0x154790c,0x1547930};
constexpr U sizes[]{0xe4,0x7c,0x78,0x90};
struct Original {
    unit32::Unit builder,target;
    unit32::Entity wreck;
    cmdlist32::Command command;
    U raw[0xb70/4]{0x1381b24},sim=P(raw),u=builder.Obj(),t=target.Obj(),e=wreck.Obj();
    U blueprint[0x900/4]{0x135aef0},parent=cmdbuild32::NewChild(),result=0;
    Original() { Word(u+0x1ac)=Word(t+0x1ac)=sim; }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        buildhelper32::Register();
        for (U f:{0xb5d550,0xb6fe20,0xb703a0,0xb700d0,0xb70300,
                  0x1067060,0x10670c0,0x1067330,0x10671e0,
                  0x1070ea0,0x1070ec0,0x1070f00,0x1070f20,0x1070f60,0x1070f80,0x1070fc0,0x1070fe0,0xb661b0}) Call(f);
        channelType=Lookup(0x15576c8);
        entityType=Lookup(0x1543018);
        Check(channelType && Lookup(0x1547480) && Lookup(0x15430ac));
        // Bind the external blueprint by identity. No blueprint data is in this stream.
        Call(0xb5cb00,{0,P(bpType)});
        bpType[1]=0x101;bpType[2]=0x900;
        Call(0xb5c470,{},{0x1539c60,P(bpType)});
        Check(Lookup(0x1539c60)==P(bpType));
        for (unsigned i=0;i<4;++i) {
            U type=types[i]=bptest::Describe(descriptors[i],sizes[i]);
            Check(Word(type+0x48)==construction[i]);
            Check(Call(0x6c5f50+0x20*i)==type);
            U slots[26]{};
            for (U f:{0x6c5e90u+0x20*i,0x6c5ea0u+0x20*i}) Call(f,{P(slots)});
            for (U j=0;j<6;++j) Check(slots[18+j]==Word(type+0x48+4*j));
            Call(Word(type+0x50),{},{0});
        }
    }
    static void Finish() {
        for (U type:types) bptest::ReleaseType(type);
        for (U f:{0x10a87b0,0x10a8750,0x10a8720,0x10a86c0,0x10a8690,0x10a8630,0x10a8600,0x10a85a0,
                  0x109c910,0x109c6d0,0x109c640}) Call(f);
        buildhelper32::Finish();
    }
    struct Record {
        U storage[0xe4/4],type,p;
        cmdqueue32::Ring channel;
        explicit Record(U n,U kind) : type(types[kind]) {
            U ref[2]{};
            if (n&1) Call(Word(type+0x48),{},{P(ref)});
            else {
                std::memset(storage,n&2?0x55:0xaa,sizeof(storage));
                Call(Word(type+0x54),{},{P(ref),P(storage)});
                Check(ref[0]==P(storage));
            }
            p=ref[0];
            Check(p && ref[1]==type && !Word(p+0x1c));
            switch (kind) {
            case 0:
                Check(Word(p+0x90)==floats::Bits(1) && !Word(p+0xac) && !Word(p+0xb4));
                Check(!Word(p+0xe0) && !Word(p+0x84));break;
            case 1: Check(!Word(p+0x30) && !Word(p+0x74));break;
            case 2: Check(!Word(p+0x68) && !Word(p+0x70));break;
            case 3: Check(!Byte(p+0x84) && !Word(p+0x30) && !Word(p+0x88));break;
            }
        }
        cmdqueue32::Ring& Link() { return *reinterpret_cast<cmdqueue32::Ring*>(p+0x34); }
        ~Record() {
            Call(Word(type+(p==P(storage)?0x5c:0x50)),{},{p});
            Check(channel.next==&channel && channel.prev==&channel);
        }
    };
    template<class A> void Roots(A& a,Record& record,bool read) {
        Bind(a,read,u,cmdqueue32::unitType);Bind(a,read,sim,cmdbuild32::simType);
        Bind(a,read,command.Addr(),cmdlist32::command);Bind(a,read,t,cmdqueue32::unitType);
        Bind(a,read,e,entityType);Bind(a,read,P(blueprint),P(bpType));
        Bind(a,read,parent,cmdbuild32::built);Bind(a,read,P(&result),cmdbuild32::resultType);
        Bind(a,read,record.p,record.type);
    }
    void Fields(Record& record,U n,U kind,bool save) {
        U p=record.p;
        auto assign=[&](U& field,U v) { if (save) field=v;else Check(field==v); };
        auto flag=[&](U pos,bool v) { if (save) Byte(p+pos)=v;else Check(Byte(p+pos)==v); };
        auto weak=[&](U pos,U obj) {
            if (save) { if (obj) Call(0x630860,{p+pos,0,0,0,obj}); }
            else Check(Word(p+pos)==(obj?obj+4:0));
        };
        assign(Word(p+0x1c),u);assign(Word(p+0x20),sim);
        assign(Word(p+0x24),n%9);assign(Word(p+0x28),P(&result));assign(Word(p+0x2c),n%4);
        if (!(kind&1)) {
            assign(Word(p+(kind?0x54:0x7c)),n&4?command.Addr():0);
            if (save && (n&16)) record.Link().Add(record.channel);
            else if (!save) Check(record.channel.next==(n&16?&record.Link():&record.channel));
        }
        U h=p+helpers[kind];
        assign(Word(h),u);assign(Word(h+4),sim);
        if (kind!=2) {
            assign(Word(h+20),floats::Bits(X(n)));
            auto mode=Mode(n);
            if (save) Call(0x405770,{0,h+32},{P(mode.c_str()),U(mode.size())});
            else {
                auto& text=*reinterpret_cast<reftest::Text*>(h+32);
                Check(std::string(reftest::Data(text),text.size)==mode);
            }
            assign(Word(p+(kind==0?0x80:kind==1?0x30:0x34)),n&8?P(blueprint):0);
        }
        switch (kind) {
        case 0: {
            float pose[]{X(n),-0.f,Y(n),1,Y(n),-0.f,X(n),3.75f,X(n),-1.5f};
            int area[]{-31,int(n),int(n+16),281};
            float skirt[]{X(n),-1.25f,Y(n),4.5f};
            auto data=[&](U pos,void* value,U size) {
                if (save) std::memcpy(reinterpret_cast<void*>(p+pos),value,size);
                else Check(!std::memcmp(reinterpret_cast<void*>(p+pos),value,size));
            };
            data(0x84,pose,sizeof pose);data(0xc4,area,sizeof area);data(0xd4,skirt,sizeof skirt);
            assign(Word(p+0xac),n-71);assign(Word(p+0xb0),n*7);
            weak(0xb4,n&2?t:0);weak(0xbc,n&32?e:0);break;
        }
        case 1: weak(0x74,n&2?t:0);break;
        case 2:
            assign(Word(h+16),floats::Bits(Y(n)));assign(Word(p+0x70),n*81473959u);
            weak(0x58,n&1?t:0);weak(0x60,n&2?u:0);weak(0x68,n&8?t:0);
            flag(0x74,n&32);flag(0x75,n&64);break;
        case 3:
            assign(Word(p+0x30),n&2?parent:0);assign(Word(p+0x80),n-35);
            weak(0x78,n&32?t:0);flag(0x84,n&16);weak(0x88,n&4?command.Addr():0);
            if (!save) {
                U copy[2]{};
                Call(0x6c7b00,{0,0,p+0x88,0,p+0x90},{P(copy)});
                Check(copy[0]==Word(p+0x88) && (!copy[0] || command.head==P(copy)));
                Call(0x630af0,{P(copy),0});
            }
            break;
        }
    }
    void PrepareDestruction(Record& r,U kind) {
        Word(r.p+0x24)=kind==1?3:6;
        if (kind==1 && !Word(r.p+0x74)) Call(0x630860,{r.p+0x74,0,0,0,t});
    }
    void Save(FILE* f,U trial) {
        Check(!Word(u+4) && !Word(t+4) && !Word(e+4) && !command.head);
        U n=trial>>2,kind=trial&3;
        Record record(n,kind);
        Fields(record,n,kind,true);
        Writer w(f);Roots(w,record,false);
        U p=record.p;
        switch (n%4) {
        case 0: w.Write(record.type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(record.type+0x14),{},{P(&w),p,~0u,0});break;
        case 2: Call(reads2[kind]+16,{p},{P(&w)});break;
        case 3: Call(writes[kind],{P(&w)},{p});break;
        }
        if (!(kind&1)) w.Write(channelType,&record.channel);
        PrepareDestruction(record,kind);
    }
    void Load(FILE* f,U trial) {
        Check(!Word(u+4) && !Word(t+4) && !Word(e+4) && !command.head);
        U n=trial>>2,kind=trial&3;
        Record record(n^1,kind);
        Reader r(f);Roots(r,record,true);
        U p=record.p;
        switch (n%4) {
        case 0: r.Read(record.type,reinterpret_cast<void*>(p));break;
        case 1: Call(Word(record.type+0x1c),{},{P(&r),p,~0u,0});break;
        case 2: Call(reads2[kind],{p},{P(&r)});break;
        case 3: Call(reads[kind],{P(&r)},{p});break;
        }
        if (!(kind&1)) r.Read(channelType,&record.channel);
        Fields(record,n,kind,false);
        PrepareDestruction(record,kind);
    }
};
} // namespace buildhelperser

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return cmdmoveser::Cases<buildhelperser::Original>(argc,argv,"buildtaskser32.tmp");
}
