#include "world_view.h"
#include "../constructioncatalog_fixture.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "../constructstorage_fixture.h"

namespace production {
// These catch-all descriptors use zero flags and no type descriptor.
// Check every target, including a shared rethrow after the release call.
static void Cleanup(U operation,U handler,bool releases) {
    using vector32::Read;
    U thunk=Read(operation+6);
    Check((Read(thunk)&255)==0xb8);
    U info=Read(thunk+1);
    U count=operation==0xbdd8e0?2u:1u;
    Check(Read(info)==0x19930522 && Read(info+12)==count);
    for (U i=0;i<count;++i) {
        U block=Read(info+16)+i*20,entry=Read(block+16);
        Check(Read(block+12)==1 && !Read(entry) && !Read(entry+4) && !Read(entry+8));
        U pc=Read(entry+12);
        Check(pc==handler+i*12);
        if (releases && !i) {
            Check((Read(pc+4)&255)==0xe8 && pc+9+Read(pc+5)==0xbbc8a0);
            pc+=12;
        }
        Check(Read(pc)==0x006a006a && (Read(pc+4)&255)==0xe8 && pc+9+Read(pc+5)==0xf0dc2a);
    }
}
static U blueprints[8]{};
static U Index(U address) {
    for (U i=0;i<8;++i) if (blueprints[i]==address) return i;
    std::abort();
}
struct Original {
    U rows[4]{};
    explicit Original(U n) {
        for (U i=0;i<8;++i) {
            bvser32::Word(blueprints[i]+0x674)=Priority(n,i);
        }
    }
    ~Original() {
        Call(0xbdcd00,{0,0,0,0,P(rows)});
        Check(!rows[1] && !rows[2] && !rows[3]);
    }
    U Capacity() const { return (rows[3]-rows[1])/16; }
    void Push(Row row) {
        row.id=blueprints[row.id];
        Call(0xbdcd70,{0,P(&row),0,0,0,P(rows)});
    }
    void Insert(U pos,U source) {
        Call(0xbdd8e0,{0,rows[1]+16*source},{P(rows),rows[1]+16*pos});
    }
    void Dump() const {
        Row copy[66]{};
        const U n=(rows[2]-rows[1])/16;
        Check(n<=65);
        for (U count:{0u,n/2,n}) {
            Check(Call(0xbde900,{0,0,P(copy)},{rows[1],rows[1]+16*count})==P(copy+count));
            for (U j=0;j<count;++j) {
                const Row& row=copy[j];
                Print(Index(row.id),row.count,row.cmd,row.red&255);
            }
            Check(!copy[count].id);
        }
    }
    void Sort(const U* ordinals,U count,U budget) {
        U values[128]{};
        for (U i=0;i<count;++i) values[i]=blueprints[ordinals[i]];
        Call(0xbde750,{},{P(values),P(values+count),budget,0});
        for (U i=0;i<count;++i) Print(Index(values[i]));
    }
    void Builders(const U* ordinals,U first,U second) {
        U units[8]{},items[128]{},copy[104]{};
        for (U i=0;i<8;++i) units[i]=i;
        for (U i=0;i<128;++i) items[i]=P(units+ordinals[i]);
        U source[4]{P(items),P(items+first),P(items+128),P(items)};
        auto dump=[&] {
            Print((copy[2]-copy[0])/4);
            for (U p=copy[0];p!=copy[1];p+=4) Print(vector32::Read(vector32::Read(p)));
        };
        Check(Call(0xbdcec0,{0,0,P(source)},{P(copy)})==P(copy));
        dump();
        source[1]=P(items+second);
        Check(Call(0xbddc50,{},{P(copy),P(source)})==P(copy));
        Check(Call(0xbddc50,{},{P(copy),P(copy)})==P(copy));
        dump();
        Call(0xbdce50,{},{P(copy)});
    }
    static void Limits() {
        // A return-only entry between the rethrow and range copy preserves EAX.
        for (U marker:{0u,1u,0xa33acc55u,~0u}) Check(Call(0xbde8f0,{marker})==marker);
        // Verify MSVC exception metadata and rethrow targets separately
        // from the successful insert, range copy and fill trials above.
        Cleanup(0xbdd8e0,0xbdda0f,true);
        Cleanup(0xbde880,0xbde8e1,false);
        Cleanup(0xbdf190,0xbdf1f5,false);
        Cleanup(0xbdd740,0xbdd7b9,true);
        Cleanup(0xbde010,0xbde094,true);
        Check(vector32::Read(0xbdd926)==0xfffffff);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xbddaf0);
        Check(vector32::captured);
    }
};
} // namespace production

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x108b260);
    {
        bind32::EntitiesSession catalog(worldselect::trayRecords);
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        for (unsigned i=0;i<8;++i)
            production::blueprints[i]=Call(0x5b6f60,{0,catalog.rules},{i});
        production::Run<production::Original>(argc,argv);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
