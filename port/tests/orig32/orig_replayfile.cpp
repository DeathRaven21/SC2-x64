#include "bvser.h"
#include "../replayfile_fixture.h"

namespace replayfile {
using bvser32::Slot;
using bvser32::Word;
using bvser32::Lookup;
static U armies,strings,stream[7]{};
static char bytes[32768];
static const Case* active;

static void SetText(U address,const std::string& value) {
    Call(0x405770,{0,address},{P(value.data()),U(value.size())});
}
static std::string Text(U address) {
    U data=Word(address+24)>=16?Word(address+4):address+4;
    return {reinterpret_cast<const char*>(data),Word(address+20)};
}
static void CheckSet(U set,const std::vector<U>& ids) {
    U first=Word(set)*32,last=first+(Word(set+12)-Word(set+8))*8;
    unsigned i=0;
    for (U v=first;v<last;++v) if (Word(Word(set+8)+4*((v-first)/32))&(1u<<(v&31))) {
        Check(i<ids.size() && ids[i]==v);
        ++i;
    }
    Check(i==ids.size());
}
// Neither side opens a game or profile file. Supply an in-memory gpg::Stream
// immediately after the writer checks AsNew, then exercise its entire header.
extern "C" U InputBuffer() { return P(stream); }
static void __attribute__((naked)) WriterBuffer() {
    asm("call _InputBuffer; movl %eax,%ebp; movl $16,%ebx; movl $0,0x88(%esp);"
        "pushl $0xa74008; ret");
}
static void __cdecl Log(const char*,...) {}
static U* __cdecl ReaderBuffer(U* result,U) {
    *result=P(stream);
    return result;
}
extern "C" void Inspect(U address,U set) {
    Check(Text(address)==active->name);
    std::vector<U> allowed;
    for (U i=0;i<active->names.size();++i) allowed.push_back(i);
    CheckSet(set,allowed);
}
// Return the loaded launch before creating a live client manager. Keep the
// original string and temporary BVIntSet cleanup on this path.
static void __attribute__((naked)) FinishHeader() {
    asm("addl $4,%esp; leal 0x84(%esp),%edx; leal 0xc8(%esp),%eax; pushl %edx; pushl %eax;"
        "call _Inspect; addl $8,%esp; xorl %ebx,%ebx; movl $16,%ebp;"
        "movl 0x100(%esp),%ecx; movl %edi,(%ecx);"
        "movl %ebx,0x54(%esp); movl %ebx,0x24(%esp); pushl $0xa74d2f; ret");
}
static void Init() {
    bvser32::Redirect();
    for (U a:{0xb5ea60,0x1068a30,0x106a780,0x106a7a0,0x106a7e0,0x106a800,
              0x106a840,0x106a860,0x106a8a0,0xb661b0}) Call(a);
    U t=Lookup(0x153bc08);
    armies=Call(Slot(t,6),{0,t});
    t=Lookup(0x1535450);
    strings=Call(Slot(t,6),{0,t});
    HookJump(0xa73b70,reinterpret_cast<void*>(&WriterBuffer));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&Log));
    HookJump(0xa737b0,reinterpret_cast<void*>(&ReaderBuffer));
    HookJump(0xa74be6,reinterpret_cast<void*>(&FinishHeader));
}
void Run(unsigned i) {
    Case t(i);
    active=&t;
    U launch=Call(0x5e52f0,{},{Call(0xefe00e,{},{0xb4})});
    SetText(launch+12,t.mods);
    SetText(launch+0x28,t.scenario);
    Word(launch+0x88)=t.cheats;
    Word(launch+0xb0)=t.seed;
    U n=U(t.names.size()),count=U(t.teams.size());
    Call(0xa74f90,{0,0,launch+0x54},{n});
    for (U j=0;j<n;++j) {
        U source=Word(launch+0x58)+j*36;
        Word(source)=j+99;
        SetText(source+4,t.names[j]);
        Word(source+32)=t.players[j];
    }
    Call(Slot(armies,2),{0,armies},{launch+0x44,count});
    Call(Slot(strings,2),{0,strings},{launch+0xa0,count});
    for (U j=0;j<count;++j) {
        SetText(Word(launch+0xa4)+28*j,t.teams[j]);
        for (U id:t.controls[j]) {
            U inserted[3]{};
            Call(0x404650,{0,0,0,0,id,P(inserted)},{Word(launch+0x48)+32*j});
        }
    }
    U session[9]{},result=0;
    SetText(P(session),t.name);
    session[7]=launch;
    stream[4]=stream[5]=P(bytes);
    stream[6]=P(bytes)+sizeof(bytes);
    Call(0xa73b10,{},{P(&result),P(session),P("test")});
    Check(result==P(stream));
    Call(0x4034a0,{0,P(session)});
    Call(Slot(launch,0),{0,launch},{1});
    stream[1]=stream[2]=P(bytes);
    stream[3]=stream[5]+1;
    U read=0;
    Call(0xa74540,{},{P(&read),P("test")});
    Check(read && stream[2]==stream[5]);
    Check(Text(read+12)==t.mods && Text(read+0x28)==t.scenario);
    Check(Word(read+0xb0)==t.seed && (Word(read+0x88)&255)==t.cheats && Word(read+0x68)==~0u);
    Check(Word(read+0x5c)-Word(read+0x58)==n*36 && Word(read+0xa8)-Word(read+0xa4)==count*28);
    for (U j=0;j<n;++j) {
        auto p=Word(read+0x58)+j*36;
        Check(Word(p)==j && Text(p+4)==t.names[j] && Word(p+32)==t.players[j]);
    }
    for (U j=0;j<count;++j) {
        Check(Text(Word(read+0xa4)+28*j)==t.teams[j]);
        CheckSet(Word(read+0x48)+32*j,t.controls[j]);
    }
    Call(Slot(read,0),{0,read},{1});
    Show(i,bytes,stream[5]-P(bytes));
}
} // namespace replayfile
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    replayfile::Init();
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) replayfile::Run(i);
}
