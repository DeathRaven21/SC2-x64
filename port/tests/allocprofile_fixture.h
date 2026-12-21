#pragma once
#include "float_fixture.h"
#include <map>
#include <initializer_list>
using U = uint32_t;

static void Check(bool ok) { if (!ok) std::abort(); }
static U breaks;
static void Start();
static void Finish();
static void Bind(int);
static void Suspend();
static void Resume();
static void Rename(const char*);
static void Detail(bool);
static void Begin(U site, U key);
static void End(U key);
static void Alloc(U address,U bytes);
static void Free(U address,U bytes);
static void DumpState();
static void Snapshot(U capacity);

// Original node IDs are process-local pointers. Number both sets in order of
// first appearance, retaining the same mapping across successive snapshots.
static std::map<U,U> known;
static U Id(U address) {
    if (!address) return 0;
    return known.emplace(address,U(known.size())+1).first->second;
}
static char data[1<<19];
static unsigned capacity, fallbacks;
static U fallbackOrder;
static void Reset(U bytes) {
    capacity=bytes;
    fallbacks=fallbackOrder=0;
}
static bool Overflow(char*& pos,char*& limit,const char* bytes,U n) {
    Check(pos+n+capacity<=data+sizeof data);
    std::memcpy(pos,bytes,n);
    pos+=n;
    limit=pos+capacity;
    ++fallbacks;
    fallbackOrder=fallbackOrder*0x1000193u+n;
    return true;
}
static void PrintSnapshot(char* end) {
    Check(end>data && (end-data-1)%21==0 && !end[-1]);
    std::printf("S %u %08x ",fallbacks,fallbackOrder);
    for (const char* p=data; p!=end-1; p+=21) {
        Check(!std::memcmp(p,"BOAE",5));
        U fields[4];
        std::memcpy(fields,p+5,16);
        const U node=Id(fields[0]);
        const U parent=Id(fields[3]);
        Check(node && fields[2]);
        std::printf("%u.%u.%u.%u ",node,fields[1],fields[2],parent);
    }
    std::putchar('\n');
}

static void State(U depth,U pending,U live,U total,const char* name) {
    std::printf("(%s %u %u %u %u)",name ? name : "-",depth,pending,live,total);
}
static void Frame(U site,U key,U first,U bytes,bool cached) {
    std::printf("<%u %u %u %u %d>",site,key,first,bytes,int(cached));
}
static void Event(U addr,U bytes) { std::printf("%u:%u ",addr,bytes); }
static void Mark(int thread,U early,bool a,bool b) {
    std::printf(" # %d %u %d %d %u\n",thread,early,int(a),int(b),breaks);
}

static void Edges() {
    // Nothing is bound. Neither operation should create an unmatched free.
    Alloc(7,3);
    Free(19,4);
    Rename("ignored");
    Snapshot(0);
    Bind(0);
    Begin(10,100);
    Alloc(11,50);
    Suspend();
    Alloc(3,600);
    Free(11,50);
    Rename("ignored");
    DumpState();
    Resume();
    Rename("primary");
    Begin(20,200);
    Alloc(9,3);
    Free(11,50);
    Free(9,4); // mismatched size invokes the debug callback
    DumpState();
    End(200);
    DumpState();
    End(100);
    DumpState();
    Bind(1);
    Rename(nullptr);
    Free(19,90);
    Free(19,90);
    Bind(0);
    Begin(30,300);
    Alloc(19,70);
    Alloc(100,1);
    Alloc(100,2);
    Begin(40,400);
    Alloc(20,100);
    Alloc(21,110);
    Alloc(22,120);
    End(400);
    Begin(40,401);
    Alloc(23,130);
    Alloc(24,140);
    End(401); // a small child merges into its parent
    DumpState();
    End(300);
    DumpState();
    for (U n : {0u,1u,4u,5u,8u,9u,13u,17u,20u,21u,42u,1024u}) Snapshot(n);

    Bind(2);
    Rename("other");
    Free(20,100); // committed address owned by thread zero
    Free(21,110);
    Free(22,120);
    Begin(50,500);
    Alloc(71,0xffffffff);
    Alloc(72,1);
    End(500); // wrapped total zero
    Begin(51,501);
    Begin(52,502);
    Alloc(73,40);
    End(501); // pop unmatched frames before closing
    End(502); // no matching frame remains
    DumpState();
    Snapshot(4);

    // Exercise address lookup and rebalancing in both trees, with all three
    // profiles active in turn and a mix of free-before-commit operations.
    Bind(1);
    for (U i=0; i<96; ++i) Free(500+((i*31)%96),i);
    Bind(2);
    Begin(53,503);
    for (U i=0; i<300; ++i) Alloc(500+i,i+1);
    End(503);
    Bind(0);
    for (U i=0; i<204; ++i) Free(596+((i*53)%204),1);
    Snapshot(9);
    DumpState();
}

static void FullBuffer() {
    Bind(1);
    Detail(true);
    Begin(1,1);
    Alloc(90,10);
    Begin(2,2);
    Alloc(91,11);
    Begin(3,3);
    for (U i=2; i<200000; ++i) Alloc(i+10000,i==199999 ? 33 : 0);
    DumpState();
    Snapshot(3);
    Alloc(92,4);
    End(3);
    Alloc(93,7);
    End(2);
    End(1);
    DumpState();
    Snapshot(10);
    Detail(false);
}

static void DeepStack() {
    Bind(2);
    Detail(true);
    for (U i=1; i<=1000; ++i) Begin(i,i);
    Alloc(0x80000009,49);
    End(1000);
    for (U i=999; i; --i) End(i);
    Snapshot(7);
    Bind(1);
    Free(0x80000009,49);
    DumpState();
    Snapshot(5);
}

// Vary the nesting, site reuse, event cancellation, cross-thread frees and
// unknown keys. Each iteration closes all scopes before rebinding.
static void RandomScopes(int n) {
    floats::Random r{0x4082aad1};
    for (int i=0; i<n; ++i) {
        int thread=int(r.Next()%3);
        Bind(thread);
        Detail((r.Next()&7)==0);
        const unsigned depth=1+r.Next()%5;
        for (U j=1; j<=depth; ++j) {
            Begin(r.Next()%5,j);
            U events=r.Next()%5;
            for (U k=0; k<events; ++k) {
                const U address=r.Next()%256+1000;
                const U bytes=r.Next()%100+1;
                Alloc(address,bytes);
                if (r.Next()%4==0) Free(address,bytes);
            }
        }
        if (i%32==0) DumpState();
        for (U j=depth; j; --j) {
            if (r.Next()%3==0) Free(r.Next()%256+1000,5);
            End(j);
        }
        if (r.Next()&1) Bind((thread+1)%3);
        U removals=r.Next()%6;
        for (U j=0; j<removals; ++j) {
            const U addr=r.Next()%256+1000;
            Free(addr,1+r.Next()%100);
        }
        if (i%256==0) Snapshot(r.Next()%128);
    }
    DumpState();
    Snapshot(0);
}
static int Run(int n) {
    Start();
    Edges();
    FullBuffer();
    DeepStack();
    RandomScopes(n);
    Finish();
    return 0;
}
