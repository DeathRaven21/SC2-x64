#include "sim_fields.h"
#include "../driversave_fixture.h"
#include <cstring>

namespace driversave {
using namespace bvser32;
struct Driver : Counts {
    U words[0x170/4]{};
    U methods[2]{P(reinterpret_cast<void*>(Open)),P(reinterpret_cast<void*>(Complete))};
    U table=P(methods);
    Writer archive;
    std::int64_t time;
    static inline Driver* current=nullptr;
    static int __stdcall Signal(U event) {
        Check(event==901 && current->WordAt(0x30));
        ++current->signals;
        return 1;
    }
    static int __stdcall Clock(std::int64_t* now) { *now=current->time; return 1; }
    static U __thiscall Open(U self) {
        Check(self==P(&current->table) && !current->WordAt(0x30));
        ++current->writes;
        return P(&current->archive);
    }
    static void __thiscall Complete(U self,U result) {
        Check(self==P(&current->table) && !current->WordAt(0x30));
        Check(!current->WordAt(0x148) && !current->WordAt(0x14c));
        current->result=*reinterpret_cast<unsigned char*>(result)!=0;
        auto len=Word(result+4+20);
        if (current->result) Check(!len);
        else Check(len==7 && !std::memcmp(reinterpret_cast<void*>(result+8),"failure",7));
        U copy[8]{};
        Check(Call(0x86a320,{result,0,0,0,P(copy)})==P(copy));
        Check(copy[6]==len && !std::memcmp(copy+2,reinterpret_cast<void*>(result+8),len));
        Check(*reinterpret_cast<unsigned char*>(copy)==current->result);
        Call(0x4034a0,{0,P(copy+1)});
        ++current->deliveries;
    }
    // The separate beat fixture covers dispatch. Here its callback only
    // checks that a pending save is serviced before a ready synchronous beat.
    static void __thiscall Step(U self,U lock) {
        Check(self==P(current->words) && current->WordAt(0x30) && Word(lock)==self+0x30);
        Check(current->WordAt(0x14c)==1 && current->writes==1);
        ++current->steps;
    }
    static U __thiscall Available(U self,U result) {
        Word(result)=Word(self+4);
        return result;
    }
    bool Ready(U next,U available) {
        U methods[22]{},client[2]{P(methods),available};
        methods[21]=P(reinterpret_cast<void*>(Available));
        WordAt(8)=P(client);
        WordAt(0x20)=next;
        Phase(1);
        Call(0x86a440,{P(words)});
        WordAt(8)=0;
        return WordAt(0x98)==2;
    }
    static void Setup() {
        SetImport(0x10c55b4,reinterpret_cast<void*>(Signal));
        SetImport(0x10c5464,reinterpret_cast<void*>(Clock));
        HookJump(0x86c110,reinterpret_cast<void*>(Step));
    }
    U& WordAt(U offset) { return words[offset/4]; }
    Driver(FILE* f,U sim,Case d) : archive(f),time(d.Time()) {
        current=this;
        WordAt(0)=0x13808a4;
        WordAt(4)=sim;
        WordAt(0x48)=901;
        WordAt(0x154+24)=15;
        auto epoch=d.Epoch();
        std::memcpy(&WordAt(0x40),&epoch,8);
    }
    ~Driver() {
        Call(0x4034a0,{0,P(words)+0x154});
        current=nullptr;
    }
    std::int64_t Last() {
        std::int64_t elapsed;
        std::memcpy(&elapsed,&WordAt(0x50),8);
        return elapsed;
    }
    void Hold() { Call(0x86a350,{0,P(words)}); }
    void Release() { Call(0x86a3c0,{0,P(words)}); }
    void Acquire() { Check(Call(0x86c700,{0,P(words)})==WordAt(4)); }
    void Drop() { Call(0x86c820,{0,P(words)}); }
    void Request() { Call(0x86c830,{0,P(words)},{P(&table)}); }
    void Phase(U mode) { Call(0x86c6e0,{P(words),mode}); }
    void Frame(bool pending) {
        WordAt(0xb8)=pending;
        Check(bool(Call(0x86a480,{0,P(words)})&0xff)==pending);
    }
    void Worker() {
        U lock[]{P(words)+0x30,0};
        Check(!WordAt(0xc0) && WordAt(0x98)==1);
        Call(0x40ee70,{0,P(lock)});
        Call(0x86c600,{},{P(words),P(lock)});
        Check(WordAt(0x30) && lock[1]==1);
        Call(0x40f090,{0,P(lock)});
        Check(!WordAt(0x30));
    }
    void Poll(bool synchronous) {
        auto* flag=reinterpret_cast<unsigned char*>(0x1526a1e);
        *flag=synchronous;
        Call(0x86a120,{0,P(words)});
        *flag=0;
        Check(!WordAt(0x30));
    }
};

// The original executable cannot unwind into a MinGW frame. Check the
// Microsoft exception catch body and its std::exception descriptor directly.
static __attribute__((naked)) U Catch(U frame) {
    asm volatile("pushl %ebp\n\tpushl %esi\n\tmovl 12(%esp), %ebp\n\t"
                 "movl $0x86c666, %eax\n\tcall *%eax\n\tpopl %esi\n\tpopl %ebp\n\tret");
}
void Handler(Driver& d) {
    U info=0x14c0398,block=Word(info+16),entry=Word(block+16);
    Check(Word(info)==0x19930522 && Word(info+12)==1 && Word(block+12)==1);
    Check(Word(entry)==8 && Word(entry+4)==0x151cc4c && Word(entry+8)==U(-20));
    Check(Word(entry+12)==0x86c666);
    U error[10]{0x131f1cc},frame[9]{P(error)};
    std::strcpy(reinterpret_cast<char*>(error+4),"failure");
    error[9]=15;
    frame[7]=P(d.words);
    d.WordAt(0x150)=1;
    Check(Catch(P(frame+5))==0x86c693);
    Check(!d.WordAt(0x150));
    d.WordAt(0x148)=P(&d.table);
    d.WordAt(0x14c)=1;
    d.Poll(false);
    Check(d.deliveries==1 && !d.result);
}

struct Original {
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Case d(i);
            simfields::World w(d,false);
            w.Populate(d);
            Check(!w.state.Run(d.Gate().c_str()));
            Driver driver(f,w.sim,d);
            Exercise(driver,d);
            Check(!w.state.Run(d.Verify().c_str()));
        }
        Driver failure(f,0,Case(n));
        Handler(failure);
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Case d(i);
            simfields::World w(d,true);
            Reader a(f);
            a.Read(Lookup(0x153feb4),w.data);
            w.Validate(d);
        }
    }
};
} // namespace driversave

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    simfields::Register();
    driversave::Driver::Setup();
    int rc=anires::Run<driversave::Original>(argc>1?std::atoi(argv[1]):128,"driversave32.tmp");
    simfields::Finish();
    return rc;
}
