#include "dispatch_map.h"
#include "../dispatchtree_fixture.h"

namespace dispatchmap {
using namespace dispatch32;

struct Task {
    U vt=0x13649b0,words[8]{},id=0,last[2]{};
};
struct Command {
    U vt=0x137b770,words[95]{};
};
static_assert(sizeof(Task)==0x30 && sizeof(Command)==0x180);
static Task decoded[slots+1];
static U next;
static U* __cdecl NewTask(U* out) {
    Check(next<=slots);
    out[0]=P(decoded+next++);
    out[1]=taskType;
    return out;
}
static void __cdecl SaveTask(Writer* a,Task* t,int,void*) {
    Call(Slot(P(a),8),{0,P(a)},{t->id});
}
static void __cdecl LoadTask(Reader* a,Task* t,int,void*) {
    Call(Slot(P(a),9),{0,P(a)},{P(&t->id)});
}

struct Original {
    Task tasks[slots];
    Command commands[slots];
    U prefix[15]{};
    Tree tree;
    Original() { for (U i=0;i<slots;++i) tasks[i].id=i; }
    static void Init() {
        InitMap();
        Check(bptest::Describe(0x1541f48,12)==mapType);
        // The immediate list owns tasks. Use a tiny synthetic task payload
        // so the real archive can construct and transfer each entry.
        Check(!Word(taskType+0x48) && !Word(taskType+0x18));
        Word(taskType+0x48)=P(reinterpret_cast<void*>(NewTask));
        Word(taskType+0x14)=P(reinterpret_cast<void*>(SaveTask));
        Word(taskType+0x1c)=P(reinterpret_cast<void*>(LoadTask));
        Call(0x654570);
        Call(0x6555d0,{},{0});
    }
    static void Finish() {
        bptest::ReleaseType(mapType);
        EndMap();
    }
    U Key(U i) { return i==slots ? 0:P(tasks+i); }
    U Value(U i) { return i==slots ? 0:P(commands+i); }
    bool Add(U k,U v) { return tree.Add(Key(k),Value(v)); }
    void Set(U k,U v) { tree.Set(Key(k),Value(v)); }
    U Size() { return tree.count; }
    void Erase(U i,U j) { tree.Erase(i,j); }
    void Trace() {
        bptest::Lexical(mapType,P(&tree));
        U n=0;
        for (U p=tree.First();p!=tree.head;p=Tree::Next(p)) {
            U key=Word(p+12),val=Word(p+16);
            Check(++n<=tree.count);
            Show(key ? reinterpret_cast<Task*>(key)->id:slots,val ? (val-P(commands))/sizeof(Command):slots);
        }
        Check(n==tree.count);
        if (n) {
            auto root=Word(tree.head+4);
            Check(Call(0x654490,{root})==tree.First() && Call(0x654470,{root})==Word(tree.head+8));
        }
    }
    void Bind(U a,bool saving,U mode) {
        auto bind=[&](U obj,U type) {
            U ref[]{obj,type};
            if (saving) Call(0xb67050,{P(ref),0,0,0,0,a});
            else Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
        };
        for (auto& cmd:commands) bind(P(&cmd),commandType);
        if (mode<2) for (auto& t:tasks) bind(P(&t),taskType);
    }
    U Address() { Check(P(prefix)+0x3c==P(&tree)); return P(prefix); } // the original routine addresses only the map member
    void Save(FILE* f,U mode) {
        Writer w(f);
        Bind(P(&w),true,mode);
        if (!mode) w.Write(mapType,&tree);
        else if (mode==1) Call(0x654780,{},{P(&w),P(&tree),1,0});
        else Call(0x653260,{P(&w)},{Address()});
        U owner[2]{},cmd=Value(1);
        Check(Call(0x655c10,{P(owner),0},{P(&w)})==P(&w));
        Check(Call(0x655c40,{P(owner),cmd},{P(&w)})==P(&w));
        Check(Call(0x655c70,{P(owner),P(&w)})==P(&w));
        Check(Call(0x655df0,{P(&cmd),P(owner)},{P(&w)})==P(&w));
        Call(0x656110,{P(&cmd),P(owner),0,0,0,P(&w)});
    }
    void Load(FILE* f,U mode) {
        next=0;
        Erase(0,Size());
        if (mode<2) Add(4,2);
        Reader r(f);
        Bind(P(&r),false,mode);
        if (!mode) r.Read(mapType,&tree);
        else if (mode==1) Call(0x654680,{},{P(&r),P(&tree),1,0});
        else Call(0x653310,{},{Address(),P(&r)});
        U owner[2]{},p=~0u;
        Check(Call(0x655ca0,{P(owner),0,0,0,0,P(&r)},{P(&p)})==P(&r) && !p);
        Check(Call(0x655db0,{P(owner),P(&r),0,0,0,P(&p)})==P(&r) && p==Value(1));
        Check(Call(0x655da0,{P(owner),P(&r),0,0,0,P(&p)})==P(&r) && !p);
        for (U i=0;i<2;++i)
            Check(Call(0x655db0,{P(owner),P(&r),0,0,0,P(&p)})==P(&r) && p==Value(1));
    }
};
} // namespace dispatchmap

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return dispatchmap::Cases<dispatchmap::Original>(argc>1?std::atoi(argv[1]):256,"cmdtree32.tmp");
}
